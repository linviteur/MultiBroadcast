// SPDX-License-Identifier: GPL-2.0-or-later
#include "Chat.hpp"
#include "AppSettings.hpp"
#include "Lang.hpp"
#include "SceneModel.hpp"
#include "StreamManager.hpp"
#include "WebSocketClient.hpp"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>

#include <algorithm>
#include <cstring>

namespace {

constexpr int kHistory = 300;
constexpr int kAlertMs = 6000;
const char *kOverlayKey = "mb_overlay";
const char *kBrowserUa =
	"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0 Safari/537.36";

qint64 nowMs()
{
	return QDateTime::currentMSecsSinceEpoch();
}

// YouTube text: either {"simpleText": "..."} or {"runs": [{"text"}|{"emoji"}]}.
QString ytText(const QJsonValue &v)
{
	const QJsonObject o = v.toObject();
	if (o.contains(QStringLiteral("simpleText")))
		return o.value(QStringLiteral("simpleText")).toString();
	QString out;
	for (const QJsonValue &r : o.value(QStringLiteral("runs")).toArray()) {
		const QJsonObject run = r.toObject();
		if (run.contains(QStringLiteral("text"))) {
			out += run.value(QStringLiteral("text")).toString();
		} else if (run.contains(QStringLiteral("emoji"))) {
			const QJsonObject e = run.value(QStringLiteral("emoji")).toObject();
			const QJsonArray sc = e.value(QStringLiteral("shortcuts")).toArray();
			if (e.value(QStringLiteral("isCustomEmoji")).toBool() && !sc.isEmpty())
				out += sc.first().toString();
			else
				out += e.value(QStringLiteral("emojiId")).toString();
		}
	}
	return out;
}

QJsonValue path(const QJsonValue &root, const QStringList &keys)
{
	QJsonValue v = root;
	for (const QString &k : keys) {
		bool isIndex = false;
		const int i = k.toInt(&isIndex);
		v = isIndex ? v.toArray().at(i) : v.toObject().value(k);
		if (v.isUndefined() || v.isNull())
			return QJsonValue();
	}
	return v;
}

// Euler sends 64-bit numbers as strings: read either.
qint64 num(const QJsonValue &v)
{
	if (v.isString())
		return v.toString().toLongLong();
	return qint64(v.toDouble());
}

QString tiktokName(const QJsonObject &user)
{
	for (const char *k : {"nickname", "uniqueId", "displayId"}) {
		const QString s = user.value(QLatin1String(k)).toString();
		if (!s.isEmpty())
			return s;
	}
	return QStringLiteral("TikTok");
}

} // namespace

/* ------------------------------------------------------------------------- */
/* YouTube                                                                   */

YouTubeChat::YouTubeChat(QObject *parent) : QObject(parent), net(new QNetworkAccessManager(this))
{
	timer.setSingleShot(true);
}

void YouTubeChat::setStatus(ChatStatus s, const QString &text)
{
	st = s;
	stText = text;
	emit statusChanged();
}

QNetworkReply *YouTubeChat::get(const QString &url)
{
	QNetworkRequest req{QUrl(url)};
	req.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kBrowserUa));
	req.setRawHeader("Accept-Language", "en-US,en;q=0.8");
	// Skips the cookie-consent page YouTube shows in Europe.
	req.setRawHeader("Cookie", "CONSENT=YES+cb; SOCS=CAI");
	return net->get(req);
}

QString YouTubeChat::liveUrlFor(const QString &channelIn, QString *video)
{
	QString c = channelIn.trimmed();
	static const QRegularExpression videoRe(
		QStringLiteral("(?:v=|youtu\\.be/|/live/|/shorts/)([A-Za-z0-9_-]{11})"));
	const auto m = videoRe.match(c);
	if (m.hasMatch()) {
		if (video)
			*video = m.captured(1);
		return QString();
	}
	c.remove(QRegularExpression(QStringLiteral("^https?://(www\\.|m\\.)?youtube\\.com/")));
	while (c.endsWith(QLatin1Char('/')))
		c.chop(1);
	if (c.endsWith(QStringLiteral("/live")))
		c.chop(5);
	if (c.startsWith(QStringLiteral("channel/")) || c.startsWith(QStringLiteral("c/")) ||
	    c.startsWith(QStringLiteral("user/")) || c.startsWith(QLatin1Char('@')))
		return QStringLiteral("https://www.youtube.com/%1/live").arg(c);
	if (c.startsWith(QStringLiteral("UC")) && c.size() == 24)
		return QStringLiteral("https://www.youtube.com/channel/%1/live").arg(c);
	return QStringLiteral("https://www.youtube.com/@%1/live").arg(c);
}

QString YouTubeChat::findCanonicalVideo(const QString &html)
{
	static const QRegularExpression re(QStringLiteral(
		"<link rel=\"canonical\" href=\"https://www\\.youtube\\.com/watch\\?v=([A-Za-z0-9_-]{11})\""));
	const auto m = re.match(html);
	return m.hasMatch() ? m.captured(1) : QString();
}

QString YouTubeChat::extractJsonObject(const QString &html, const QString &marker)
{
	int start = int(html.indexOf(marker));
	if (start < 0)
		return QString();
	start = int(html.indexOf(QLatin1Char('{'), start + marker.size()));
	if (start < 0)
		return QString();
	int depth = 0;
	bool inString = false, escape = false;
	for (int i = start; i < html.size(); ++i) {
		const QChar ch = html[i];
		if (inString) {
			if (escape)
				escape = false;
			else if (ch == QLatin1Char('\\'))
				escape = true;
			else if (ch == QLatin1Char('"'))
				inString = false;
			continue;
		}
		if (ch == QLatin1Char('"'))
			inString = true;
		else if (ch == QLatin1Char('{'))
			depth++;
		else if (ch == QLatin1Char('}') && --depth == 0)
			return html.mid(start, i - start + 1);
	}
	return QString();
}

QString YouTubeChat::pickLiveChatContinuation(const QJsonObject &initialData)
{
	const QJsonValue renderer = path(initialData, {QStringLiteral("contents"), QStringLiteral("liveChatRenderer")});
	// "Live chat" (everything) is the second choice of the menu; "Top chat" is the first.
	const QJsonArray items = path(renderer, {QStringLiteral("header"), QStringLiteral("liveChatHeaderRenderer"),
						 QStringLiteral("viewSelector"), QStringLiteral("sortFilterSubMenuRenderer"),
						 QStringLiteral("subMenuItems")})
					 .toArray();
	for (int i = int(items.size()) - 1; i >= 0; --i) {
		const QString c = path(items.at(i), {QStringLiteral("continuation"), QStringLiteral("reloadContinuationData"),
						     QStringLiteral("continuation")})
					  .toString();
		if (!c.isEmpty())
			return c;
	}
	const QJsonObject first =
		path(renderer, {QStringLiteral("continuations"), QStringLiteral("0")}).toObject();
	for (auto it = first.begin(); it != first.end(); ++it) {
		const QString c = it.value().toObject().value(QStringLiteral("continuation")).toString();
		if (!c.isEmpty())
			return c;
	}
	return QString();
}

QVector<ChatMessage> YouTubeChat::parseActions(const QJsonObject &lcc, QString *next, int *timeoutMs)
{
	QVector<ChatMessage> out;
	if (next)
		next->clear();
	const QJsonObject cont = lcc.value(QStringLiteral("continuations")).toArray().at(0).toObject();
	for (auto it = cont.begin(); it != cont.end(); ++it) {
		const QJsonObject d = it.value().toObject();
		if (d.contains(QStringLiteral("continuation"))) {
			if (next)
				*next = d.value(QStringLiteral("continuation")).toString();
			if (timeoutMs)
				*timeoutMs = d.value(QStringLiteral("timeoutMs")).toInt(5000);
			break;
		}
	}

	for (const QJsonValue &a : lcc.value(QStringLiteral("actions")).toArray()) {
		const QJsonObject item =
			path(a, {QStringLiteral("addChatItemAction"), QStringLiteral("item")}).toObject();
		if (item.isEmpty())
			continue;
		ChatMessage m;
		m.source = ChatSource::YouTube;
		m.time = nowMs();
		const QString type = item.keys().value(0);
		const QJsonObject r = item.value(type).toObject();
		m.id = r.value(QStringLiteral("id")).toString();
		m.author = ytText(r.value(QStringLiteral("authorName")));
		if (type == QStringLiteral("liveChatTextMessageRenderer")) {
			m.text = ytText(r.value(QStringLiteral("message")));
		} else if (type == QStringLiteral("liveChatPaidMessageRenderer") ||
			   type == QStringLiteral("liveChatPaidStickerRenderer")) {
			m.kind = ChatKind::Paid;
			m.extra = ytText(r.value(QStringLiteral("purchaseAmountText")));
			m.text = ytText(r.value(QStringLiteral("message")));
		} else if (type == QStringLiteral("liveChatMembershipItemRenderer")) {
			m.kind = ChatKind::Member;
			m.text = ytText(r.value(QStringLiteral("message")));
			if (m.text.isEmpty())
				m.text = ytText(r.value(QStringLiteral("headerSubtext")));
		} else if (type == QStringLiteral("liveChatSponsorshipsGiftPurchaseAnnouncementRenderer")) {
			m.kind = ChatKind::Member;
			const QJsonValue h = path(r, {QStringLiteral("header"), QStringLiteral("liveChatSponsorshipsHeaderRenderer")});
			m.author = ytText(h.toObject().value(QStringLiteral("authorName")));
			m.text = ytText(h.toObject().value(QStringLiteral("primaryText")));
		} else {
			continue; // banners, placeholders...
		}
		if (m.author.isEmpty() && m.text.isEmpty())
			continue;
		out.append(m);
	}
	return out;
}

void YouTubeChat::start()
{
	stop();
	running = true;
	generation++;
	if (ChatHub::youtubeChannel().isEmpty()) {
		setStatus(ChatStatus::NotSetUp, T("mb.chat.st.notsetup"));
		return;
	}
	resolve();
}

void YouTubeChat::stop()
{
	running = false;
	generation++;
	timer.stop();
	timer.disconnect(this);
	seen.clear();
	continuation.clear();
	if (st != ChatStatus::NotSetUp)
		setStatus(ChatStatus::Off, T("mb.chat.st.off"));
}

void YouTubeChat::retryLater(int ms)
{
	timer.disconnect(this);
	connect(&timer, &QTimer::timeout, this, &YouTubeChat::resolve);
	timer.start(ms);
}

void YouTubeChat::resolve()
{
	if (!running)
		return;
	setStatus(ChatStatus::Connecting, T("mb.chat.st.connecting"));
	QString vid;
	const QString url = liveUrlFor(ChatHub::youtubeChannel(), &vid);
	if (!vid.isEmpty()) {
		openChat(vid);
		return;
	}
	const int gen = generation;
	QNetworkReply *r = get(url);
	connect(r, &QNetworkReply::finished, this, [this, r, gen]() {
		r->deleteLater();
		if (gen != generation)
			return;
		if (r->error() != QNetworkReply::NoError) {
			setStatus(ChatStatus::Error, T("mb.chat.st.neterror").arg(r->errorString()));
			retryLater(30000);
			return;
		}
		const QString id = findCanonicalVideo(QString::fromUtf8(r->readAll()));
		if (id.isEmpty()) {
			setStatus(ChatStatus::Waiting, T("mb.chat.st.notlive"));
			retryLater(30000);
			return;
		}
		openChat(id);
	});
}

void YouTubeChat::openChat(const QString &id)
{
	videoId = id;
	const int gen = generation;
	QNetworkReply *r = get(QStringLiteral("https://www.youtube.com/live_chat?is_popout=1&v=%1").arg(id));
	connect(r, &QNetworkReply::finished, this, [this, r, gen]() {
		r->deleteLater();
		if (gen != generation)
			return;
		const QString html = QString::fromUtf8(r->readAll());
		static const QRegularExpression keyRe(QStringLiteral("\"INNERTUBE_API_KEY\":\"([^\"]+)\""));
		static const QRegularExpression verRe(QStringLiteral("\"INNERTUBE_CLIENT_VERSION\":\"([^\"]+)\""));
		apiKey = keyRe.match(html).captured(1);
		clientVersion = verRe.match(html).captured(1);
		if (clientVersion.isEmpty())
			clientVersion = QStringLiteral("2.20241201.00.00");
		const QJsonObject data =
			QJsonDocument::fromJson(extractJsonObject(html, QStringLiteral("ytInitialData")).toUtf8()).object();
		continuation = pickLiveChatContinuation(data);
		if (r->error() != QNetworkReply::NoError || continuation.isEmpty()) {
			// Chat turned off, or the live has not really started yet.
			setStatus(ChatStatus::Waiting, T("mb.chat.st.nochat"));
			retryLater(30000);
			return;
		}
		blog(LOG_INFO, "[MultiBroadcast] YouTube chat found for video %s", videoId.toUtf8().constData());
		setStatus(ChatStatus::Connected, T("mb.chat.st.connected"));
		poll();
	});
}

void YouTubeChat::poll()
{
	if (!running || continuation.isEmpty())
		return;
	QUrl url(QStringLiteral("https://www.youtube.com/youtubei/v1/live_chat/get_live_chat"));
	QUrlQuery q;
	if (!apiKey.isEmpty())
		q.addQueryItem(QStringLiteral("key"), apiKey);
	q.addQueryItem(QStringLiteral("prettyPrint"), QStringLiteral("false"));
	url.setQuery(q);
	QNetworkRequest req(url);
	req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
	req.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kBrowserUa));
	req.setRawHeader("Cookie", "CONSENT=YES+cb; SOCS=CAI");
	const QJsonObject body{
		{QStringLiteral("context"),
		 QJsonObject{{QStringLiteral("client"),
			      QJsonObject{{QStringLiteral("clientName"), QStringLiteral("WEB")},
					  {QStringLiteral("clientVersion"), clientVersion},
					  {QStringLiteral("hl"), QStringLiteral("en")}}}}},
		{QStringLiteral("continuation"), continuation}};
	const int gen = generation;
	QNetworkReply *r = net->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
	connect(r, &QNetworkReply::finished, this, [this, r, gen]() {
		r->deleteLater();
		if (gen != generation)
			return;
		if (r->error() != QNetworkReply::NoError) {
			setStatus(ChatStatus::Error, T("mb.chat.st.neterror").arg(r->errorString()));
			retryLater(15000);
			return;
		}
		const QJsonObject lcc = path(QJsonDocument::fromJson(r->readAll()).object(),
					     {QStringLiteral("continuationContents"), QStringLiteral("liveChatContinuation")})
						.toObject();
		QString next;
		int timeout = 5000;
		const QVector<ChatMessage> msgs = parseActions(lcc, &next, &timeout);
		for (const ChatMessage &m : msgs) {
			if (!m.id.isEmpty()) {
				if (seen.contains(m.id))
					continue;
				seen.insert(m.id);
			}
			emit message(m);
		}
		if (seen.size() > 5000)
			seen.clear();
		if (next.isEmpty()) {
			// The live ended (or YouTube changed something): look again later.
			setStatus(ChatStatus::Waiting, T("mb.chat.st.ended"));
			retryLater(30000);
			return;
		}
		if (st != ChatStatus::Connected)
			setStatus(ChatStatus::Connected, T("mb.chat.st.connected"));
		continuation = next;
		timer.disconnect(this);
		connect(&timer, &QTimer::timeout, this, &YouTubeChat::poll);
		timer.start(std::clamp(timeout, 1500, 10000));
	});
}

/* ------------------------------------------------------------------------- */
/* TikTok (Euler Stream)                                                     */

TikTokChat::TikTokChat(QObject *parent) : QObject(parent), ws(new WebSocketClient(this))
{
	retry.setSingleShot(true);
	connect(&retry, &QTimer::timeout, this, &TikTokChat::start);
	connect(ws, &WebSocketClient::connected, this,
		[this]() { setStatus(ChatStatus::Connected, T("mb.chat.st.connected")); });
	connect(ws, &WebSocketClient::textMessage, this, &TikTokChat::onText);
	connect(ws, &WebSocketClient::closed, this, &TikTokChat::onClosed);
}

void TikTokChat::setStatus(ChatStatus s, const QString &text)
{
	st = s;
	stText = text;
	emit statusChanged();
}

void TikTokChat::start()
{
	retry.stop();
	running = true;
	const QString user = ChatHub::tiktokUser();
	const QString key = ChatHub::eulerKey();
	if (user.isEmpty() || key.isEmpty()) {
		setStatus(ChatStatus::NotSetUp, T("mb.chat.st.notsetup"));
		return;
	}
	QUrl url(QStringLiteral("wss://ws.eulerstream.com/"));
	QUrlQuery q;
	q.addQueryItem(QStringLiteral("uniqueId"), user);
	q.addQueryItem(QStringLiteral("apiKey"), key);
	url.setQuery(q);
	setStatus(ChatStatus::Connecting, T("mb.chat.st.connecting"));
	ws->open(url);
}

void TikTokChat::stop()
{
	running = false;
	retry.stop();
	ws->close();
	if (st != ChatStatus::NotSetUp)
		setStatus(ChatStatus::Off, T("mb.chat.st.off"));
}

bool TikTokChat::parseEvent(const QString &type, const QJsonObject &d, ChatMessage *m)
{
	m->source = ChatSource::TikTok;
	m->time = nowMs();
	const QJsonObject user = d.value(QStringLiteral("user")).toObject();
	m->author = tiktokName(user);
	m->id = path(d, {QStringLiteral("common"), QStringLiteral("msgId")}).toVariant().toString();

	if (type == QStringLiteral("WebcastChatMessage")) {
		m->kind = ChatKind::Message;
		m->text = d.value(QStringLiteral("content")).toString();
		if (m->text.isEmpty())
			m->text = d.value(QStringLiteral("comment")).toString();
		return !m->text.isEmpty();
	}
	if (type == QStringLiteral("WebcastGiftMessage")) {
		const QJsonObject gift = d.value(QStringLiteral("gift")).toObject();
		const QJsonObject details = d.value(QStringLiteral("giftDetails")).toObject();
		const int giftType = int(num(gift.contains(QStringLiteral("type")) ? gift.value(QStringLiteral("type"))
										  : details.value(QStringLiteral("giftType"))));
		// Gifts sent in a streak arrive once per tap: wait for the last one.
		if (giftType == 1 && num(d.value(QStringLiteral("repeatEnd"))) != 1)
			return false;
		m->kind = ChatKind::Gift;
		m->extra = gift.value(QStringLiteral("name")).toString();
		if (m->extra.isEmpty())
			m->extra = details.value(QStringLiteral("giftName")).toString();
		m->count = int(std::max<qint64>(1, num(d.value(QStringLiteral("repeatCount")))));
		m->text = T("mb.chat.gift").arg(m->extra).arg(m->count);
		return true;
	}
	if (type == QStringLiteral("WebcastSocialMessage")) {
		const QString key = path(d, {QStringLiteral("common"), QStringLiteral("displayText"), QStringLiteral("key")})
					    .toString();
		if (num(d.value(QStringLiteral("followType"))) > 0 || key.contains(QStringLiteral("follow"))) {
			m->kind = ChatKind::Follow;
			m->text = T("mb.chat.follow");
			return true;
		}
		if (key.contains(QStringLiteral("share"))) {
			m->kind = ChatKind::Share;
			m->text = T("mb.chat.share");
			return true;
		}
		return false;
	}
	if (type == QStringLiteral("WebcastSubNotifyMessage")) {
		m->kind = ChatKind::Member;
		m->text = T("mb.chat.subscribed");
		return true;
	}
	return false; // likes, joins, viewer counts...: too many to show one by one
}

void TikTokChat::onText(const QString &text)
{
	const QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8());
	if (!doc.isObject())
		return;
	const QJsonObject frame = doc.object();
	QJsonArray list;
	if (frame.contains(QStringLiteral("messages")))
		list = frame.value(QStringLiteral("messages")).toArray();
	else
		list.append(frame);
	for (const QJsonValue &v : list) {
		const QJsonObject o = v.toObject();
		const QString type = o.value(QStringLiteral("type")).toString();
		const QJsonObject data = o.value(QStringLiteral("data")).toObject();
		if (type == QStringLiteral("room.status")) {
			const QString state = data.value(QStringLiteral("state")).toString();
			if (state == QStringLiteral("offline") || state == QStringLiteral("ended"))
				setStatus(ChatStatus::Waiting, T("mb.chat.st.notlive"));
			else if (state == QStringLiteral("connected"))
				setStatus(ChatStatus::Connected, T("mb.chat.st.connected"));
			continue;
		}
		ChatMessage m;
		if (parseEvent(type, data, &m))
			emit message(m);
	}
}

void TikTokChat::onClosed(int code, const QString &reason)
{
	blog(LOG_INFO, "[MultiBroadcast] TikTok chat closed: %d %s", code, reason.toUtf8().constData());
	if (!running)
		return;
	switch (code) {
	case 4400:
	case 4401:
	case 4403:
		setStatus(ChatStatus::Error, T("mb.chat.st.badkey"));
		return; // retrying would not help
	case 4404:
	case 4005:
		setStatus(ChatStatus::Waiting, T("mb.chat.st.notlive"));
		retry.start(30000);
		return;
	case 4429:
		setStatus(ChatStatus::Error, T("mb.chat.st.toomany"));
		retry.start(60000);
		return;
	default:
		setStatus(ChatStatus::Error, T("mb.chat.st.lost").arg(reason.isEmpty() ? QString::number(code) : reason));
		retry.start(15000);
	}
}

/* ------------------------------------------------------------------------- */
/* Hub                                                                       */

ChatHub &ChatHub::get()
{
	static ChatHub h;
	return h;
}

QString ChatHub::youtubeChannel()
{
	return AppSettings::ini().value("chat/youtube", QString()).toString().trimmed();
}

QString ChatHub::tiktokUser()
{
	QString u = AppSettings::ini().value("chat/tiktok", QString()).toString().trimmed();
	u.remove(QRegularExpression(QStringLiteral("^https?://(www\\.)?tiktok\\.com/")));
	if (u.startsWith(QLatin1Char('@')))
		u.remove(0, 1);
	const int slash = int(u.indexOf(QLatin1Char('/')));
	if (slash >= 0)
		u.truncate(slash);
	return u;
}

QString ChatHub::eulerKey()
{
	return SecureStore::secret(QStringLiteral("euler_api_key"));
}

bool ChatHub::autoConnect()
{
	return AppSettings::ini().value("chat/autoconnect", true).toBool();
}

int ChatHub::overlayLines()
{
	return std::clamp(AppSettings::ini().value("chat/overlay_lines", 6).toInt(), 1, 20);
}

bool ChatHub::alertOn(ChatKind k)
{
	switch (k) {
	case ChatKind::Follow:
		return AppSettings::ini().value("chat/alert_follow", true).toBool();
	case ChatKind::Gift:
		return AppSettings::ini().value("chat/alert_gift", true).toBool();
	case ChatKind::Member:
	case ChatKind::Paid:
		return AppSettings::ini().value("chat/alert_member", true).toBool();
	case ChatKind::Share:
		return AppSettings::ini().value("chat/alert_share", false).toBool();
	default:
		return false;
	}
}

QString ChatHub::sourceName(ChatSource s)
{
	switch (s) {
	case ChatSource::YouTube:
		return QStringLiteral("YouTube");
	case ChatSource::TikTok:
		return QStringLiteral("TikTok");
	case ChatSource::Instagram:
		return QStringLiteral("Instagram");
	default:
		return QStringLiteral("MultiBroadcast");
	}
}

QString ChatHub::lineFor(const ChatMessage &m, bool withPlatform)
{
	QString s;
	if (withPlatform)
		s += QStringLiteral("[%1] ").arg(m.source == ChatSource::YouTube  ? QStringLiteral("YT")
						 : m.source == ChatSource::TikTok ? QStringLiteral("TT")
										  : QStringLiteral("•"));
	s += m.author;
	if (m.kind == ChatKind::Paid && !m.extra.isEmpty())
		s += QStringLiteral(" (%1)").arg(m.extra);
	if (!m.text.isEmpty())
		s += QStringLiteral(": ") + m.text;
	return s;
}

QString ChatHub::alertTextFor(const ChatMessage &m)
{
	switch (m.kind) {
	case ChatKind::Follow:
		return T("mb.alert.follow").arg(m.author);
	case ChatKind::Gift:
		return T("mb.alert.gift").arg(m.author, m.extra).arg(m.count);
	case ChatKind::Member:
		return T("mb.alert.member").arg(m.author);
	case ChatKind::Paid:
		return T("mb.alert.paid").arg(m.author, m.extra);
	case ChatKind::Share:
		return T("mb.alert.share").arg(m.author);
	default:
		return QString();
	}
}

void ChatHub::makeOverlay(obs_source_t *source, const char *role)
{
	OBSDataAutoRelease s = obs_data_create();
	obs_data_set_string(s, kOverlayKey, role);
	obs_source_update(source, s);
}

QString ChatHub::overlayRole(obs_source_t *source)
{
	if (!source)
		return QString();
	OBSDataAutoRelease s = obs_source_get_settings(source);
	return QString::fromUtf8(obs_data_get_string(s, kOverlayKey));
}

void ChatHub::start()
{
	if (youtube)
		return;
	youtube = new YouTubeChat(this);
	tiktok = new TikTokChat(this);
	connect(youtube, &YouTubeChat::message, this, &ChatHub::add);
	connect(tiktok, &TikTokChat::message, this, &ChatHub::add);
	connect(youtube, &YouTubeChat::statusChanged, this, &ChatHub::statusChanged);
	connect(tiktok, &TikTokChat::statusChanged, this, &ChatHub::statusChanged);

	alertTimer.setSingleShot(true);
	connect(&alertTimer, &QTimer::timeout, this, &ChatHub::showNextAlert);
	stopLater.setSingleShot(true);
	stopLater.setInterval(120000);
	connect(&stopLater, &QTimer::timeout, this, &ChatHub::disconnectAll);

	connect(&StreamManager::get(), &StreamManager::liveChanged, this, [this](bool live) {
		if (live) {
			stopLater.stop();
			if (autoConnect() && !running)
				connectAll();
		} else if (running) {
			stopLater.start(); // keep reading the last messages for a moment
		}
	});
	setOverlayText("chat", QString());
	setOverlayText("pinned", QString());
	setOverlayText("alerts", QString());
}

void ChatHub::stop()
{
	disconnectAll();
	alertTimer.stop();
	stopLater.stop();
	// Free the network objects while Qt is still running.
	delete youtube;
	delete tiktok;
	youtube = nullptr;
	tiktok = nullptr;
}

void ChatHub::refreshAll()
{
	refreshOverlays();
	setOverlayText("pinned", pinnedSet ? lineFor(pinnedMsg, false) : QString());
	if (!alertShowing)
		setOverlayText("alerts", QString());
}

void ChatHub::connectAll()
{
	if (!youtube)
		return;
	running = true;
	youtube->start();
	tiktok->start();
	emit runningChanged(true);
	emit statusChanged();
}

void ChatHub::disconnectAll()
{
	if (!youtube)
		return;
	stopLater.stop();
	youtube->stop();
	tiktok->stop();
	if (running) {
		running = false;
		emit runningChanged(false);
	}
	emit statusChanged();
}

ChatStatus ChatHub::status(ChatSource s) const
{
	if (s == ChatSource::YouTube && youtube)
		return youtube->status();
	if (s == ChatSource::TikTok && tiktok)
		return tiktok->status();
	return ChatStatus::Off;
}

QString ChatHub::statusText(ChatSource s) const
{
	if (s == ChatSource::YouTube && youtube)
		return youtube->statusText();
	if (s == ChatSource::TikTok && tiktok)
		return tiktok->statusText();
	return QString();
}

void ChatHub::add(const ChatMessage &m)
{
	history.append(m);
	while (history.size() > kHistory)
		history.removeFirst();
	emit messageAdded(m);
	if (m.kind != ChatKind::Message && alertOn(m.kind)) {
		alerts.enqueue(m);
		if (!alertShowing && !alertTimer.isActive())
			showNextAlert();
	}
	refreshOverlays();
}

void ChatHub::showNextAlert()
{
	if (alertShowing) {
		// Hide the alert for a short moment between two alerts.
		alertShowing = false;
		setOverlayText("alerts", QString());
		if (!alerts.isEmpty())
			alertTimer.start(800);
		return;
	}
	if (alerts.isEmpty())
		return;
	setOverlayText("alerts", alertTextFor(alerts.dequeue()));
	alertShowing = true;
	alertTimer.start(kAlertMs);
}

void ChatHub::pin(const ChatMessage &m)
{
	pinnedMsg = m;
	pinnedSet = true;
	setOverlayText("pinned", lineFor(m, false));
	emit pinnedChanged();
}

void ChatHub::unpin()
{
	pinnedSet = false;
	setOverlayText("pinned", QString());
	emit pinnedChanged();
}

void ChatHub::refreshOverlays()
{
	QStringList lines;
	const int n = overlayLines();
	for (qsizetype i = std::max<qsizetype>(0, history.size() - 60); i < history.size(); ++i) {
		const ChatMessage &m = history[i];
		if (m.kind == ChatKind::Message || m.kind == ChatKind::Paid)
			lines << lineFor(m, false);
	}
	while (lines.size() > n)
		lines.removeFirst();
	setOverlayText("chat", lines.join(QLatin1Char('\n')));
}

void ChatHub::setOverlayText(const char *role, const QString &text)
{
	if (!obs_initialized())
		return;
	for (const OBSSource &src : SceneModel::get().allSources()) {
		OBSDataAutoRelease s = obs_source_get_settings(src);
		if (strcmp(obs_data_get_string(s, kOverlayKey), role) != 0)
			continue;
		OBSDataAutoRelease upd = obs_data_create();
		// A single space keeps an empty box invisible but valid.
		obs_data_set_string(upd, "text", text.isEmpty() ? " " : text.toUtf8().constData());
		obs_source_update(src, upd);
	}
}

void ChatHub::addTestMessages()
{
	auto mk = [](ChatSource s, ChatKind k, const QString &a, const QString &t, const QString &x = QString()) {
		ChatMessage m;
		m.source = s;
		m.kind = k;
		m.author = a;
		m.text = t;
		m.extra = x;
		m.time = QDateTime::currentMSecsSinceEpoch();
		return m;
	};
	add(mk(ChatSource::YouTube, ChatKind::Message, QStringLiteral("Sam"), T("mb.chat.test.1")));
	add(mk(ChatSource::TikTok, ChatKind::Message, QStringLiteral("Lina"), T("mb.chat.test.2")));
	add(mk(ChatSource::TikTok, ChatKind::Follow, QStringLiteral("Lina"), T("mb.chat.follow")));
	ChatMessage g = mk(ChatSource::TikTok, ChatKind::Gift, QStringLiteral("Max"), QString(), QStringLiteral("Rose"));
	g.count = 5;
	g.text = T("mb.chat.gift").arg(g.extra).arg(g.count);
	add(g);
	add(mk(ChatSource::YouTube, ChatKind::Paid, QStringLiteral("Alex"), T("mb.chat.test.3"), QStringLiteral("€5.00")));
}
