// SPDX-License-Identifier: GPL-2.0-or-later
#include "Health.hpp"
#include "AppSettings.hpp"
#include "Engine.hpp"
#include "Lang.hpp"
#include "StreamManager.hpp"

#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int kWindow = 11;  // samples kept: 10 one-second steps
constexpr int kHistory = 60; // seconds of bitrate shown in the chart

double pct(uint64_t part, uint64_t whole)
{
	return whole ? 100.0 * double(part) / double(whole) : 0.0;
}

// Counters restart from 0 after a video reset: never go negative.
uint64_t delta(uint32_t now, uint32_t before)
{
	return now >= before ? uint64_t(now - before) : 0;
}

HealthLevel worst(HealthLevel a, HealthLevel b)
{
	return int(a) > int(b) ? a : b;
}

} // namespace

/* ------------------------------------------------------------------------- */
/* Monitor                                                                   */

HealthMonitor &HealthMonitor::get()
{
	static HealthMonitor m;
	return m;
}

HealthMonitor::~HealthMonitor()
{
	stop();
}

void HealthMonitor::start()
{
	if (!cpuInfo)
		cpuInfo = os_cpu_usage_info_start();
	timer.setInterval(1000);
	connect(&timer, &QTimer::timeout, this, &HealthMonitor::sample, Qt::UniqueConnection);
	StreamManager &sm = StreamManager::get();
	connect(&sm, &StreamManager::liveChanged, this,
		[this](bool on) {
			if (on && !StreamManager::get().isTesting())
				resetSession();
		},
		Qt::UniqueConnection);
	connect(&sm, &StreamManager::testChanged, this,
		[this](bool on) {
			if (on)
				resetSession();
		},
		Qt::UniqueConnection);
	resetSession();
	timer.start();
}

void HealthMonitor::stop()
{
	timer.stop();
	if (cpuInfo) {
		os_cpu_usage_info_destroy(cpuInfo);
		cpuInfo = nullptr;
	}
}

HealthMonitor::Counters HealthMonitor::read() const
{
	Counters c;
	if (!obs_initialized())
		return c;
	c.rendered = obs_get_total_frames();
	c.lagged = obs_get_lagged_frames();
	for (int i = 0; i < kLayoutCount; ++i) {
		obs_canvas_t *canvas = Engine::get().canvas(Layout(i));
		video_t *video = canvas ? obs_canvas_get_video(canvas) : nullptr;
		if (video) {
			c.encTotal[i] = video_output_get_total_frames(video);
			c.encSkipped[i] = video_output_get_skipped_frames(video);
		}
	}
	for (const auto &d : StreamManager::get().destinations()) {
		if (d->output && obs_output_active(d->output))
			c.frames.insert(d->id, {obs_output_get_frames_dropped(d->output),
						obs_output_get_total_frames(d->output)});
	}
	return c;
}

void HealthMonitor::resetSession()
{
	sessionStart = read();
	sessionStartMs = QDateTime::currentMSecsSinceEpoch();
	cpuSum = cpuPeak = 0.0;
	cpuSamples = 0;
	encodedInSession[0] = encodedInSession[1] = false;
}

SessionStats HealthMonitor::session() const
{
	SessionStats s;
	const Counters now = read();
	s.seconds = (QDateTime::currentMSecsSinceEpoch() - sessionStartMs) / 1000;
	s.renderLagPct = pct(delta(now.lagged, sessionStart.lagged), delta(now.rendered, sessionStart.rendered));
	for (int i = 0; i < kLayoutCount; ++i) {
		s.encoded[i] = encodedInSession[i];
		s.encodeSkipPct[i] = pct(delta(now.encSkipped[i], sessionStart.encSkipped[i]),
					 delta(now.encTotal[i], sessionStart.encTotal[i]));
	}
	s.cpuAvg = cpuSamples ? cpuSum / cpuSamples : cpuNow;
	s.cpuMax = cpuPeak;
	return s;
}

void HealthMonitor::sample()
{
	StreamManager &sm = StreamManager::get();
	const Counters c = read();
	window.append(c);
	while (window.size() > kWindow)
		window.removeFirst();
	const Counters &old = window.first();

	cpuNow = cpuInfo ? os_cpu_usage_info_query(cpuInfo) : 0.0;
	cpuWindow.append(cpuNow);
	while (cpuWindow.size() > kWindow - 1)
		cpuWindow.removeFirst();
	double cpuAvg = 0.0;
	for (double v : cpuWindow)
		cpuAvg += v;
	cpuAvg /= double(std::max<qsizetype>(1, cpuWindow.size()));

	renderLag = pct(delta(c.lagged, old.lagged), delta(c.rendered, old.rendered));
	for (int i = 0; i < kLayoutCount; ++i) {
		encodingNow[i] = sm.layoutEncoding(Layout(i));
		encodeSkip[i] = encodingNow[i] ? pct(delta(c.encSkipped[i], old.encSkipped[i]), delta(c.encTotal[i], old.encTotal[i]))
					       : 0.0;
	}

	const bool active = sm.isLive() || sm.isTesting() || sm.isRecording();
	if (active) {
		cpuSum += cpuNow;
		cpuPeak = std::max(cpuPeak, cpuNow);
		cpuSamples++;
		for (int i = 0; i < kLayoutCount; ++i)
			encodedInSession[i] = encodedInSession[i] || encodingNow[i];
	}

	issues.clear();
	overall = active ? HealthLevel::Good : HealthLevel::Idle;
	auto problem = [this](HealthLevel l, const QString &text) {
		overall = worst(overall, l);
		issues << text;
	};

	// Each platform
	QHash<QString, DestHealth> next;
	for (const auto &d : sm.destinations()) {
		if (sm.isLive() && d->enabled && d->state == DestState::Error) {
			problem(HealthLevel::Bad, T("mb.health.p.error").arg(d->name));
			continue;
		}
		if (!d->output || !obs_output_active(d->output))
			continue;
		DestHealth h = dests.value(d->id);
		h.kbpsHistory.append(d->kbps);
		while (h.kbpsHistory.size() > kHistory)
			h.kbpsHistory.removeFirst();
		h.targetKbps = (d->layout == Layout::Vertical ? AppSettings::vBitrate() : AppSettings::hBitrate()) +
			       AppSettings::audioBitrate();
		h.congestion = obs_output_get_congestion(d->output);
		const auto nowF = c.frames.value(d->id);
		const auto oldF = old.frames.value(d->id, nowF);
		h.droppedPct = pct(uint64_t(std::max(0, nowF.first - oldF.first)),
				   uint64_t(std::max(0, nowF.second - oldF.second)));

		h.level = HealthLevel::Good;
		if (d->state == DestState::Reconnecting) {
			h.level = HealthLevel::Bad;
			problem(HealthLevel::Bad, T("mb.health.p.reconnect").arg(d->name));
		} else if (h.congestion > 0.8f || h.droppedPct > 5.0) {
			h.level = HealthLevel::Bad;
			problem(HealthLevel::Bad, T("mb.health.p.net").arg(d->name).arg(h.droppedPct, 0, 'f', 1));
		} else if (h.congestion > 0.4f || h.droppedPct > 1.0) {
			h.level = HealthLevel::Warning;
			problem(HealthLevel::Warning, T("mb.health.p.netwarn").arg(d->name));
		} else if (d->state == DestState::Live && h.kbpsHistory.size() >= 10) {
			// Sending much less than asked for 5 seconds in a row.
			bool low = true;
			for (qsizetype i = h.kbpsHistory.size() - 5; i < h.kbpsHistory.size(); ++i)
				low = low && h.kbpsHistory[i] < h.targetKbps / 2;
			if (low) {
				h.level = HealthLevel::Warning;
				problem(HealthLevel::Warning, T("mb.health.p.lowrate").arg(d->name));
			}
		}
		next.insert(d->id, h);
	}
	dests = next;

	// The PC
	if (active) {
		for (int i = 0; i < kLayoutCount; ++i) {
			const QString name = i == 0 ? QStringLiteral("16:9") : QStringLiteral("9:16");
			if (encodeSkip[i] > 5.0)
				problem(HealthLevel::Bad, T("mb.health.p.encode").arg(name).arg(encodeSkip[i], 0, 'f', 1));
			else if (encodeSkip[i] > 1.0)
				problem(HealthLevel::Warning, T("mb.health.p.encode").arg(name).arg(encodeSkip[i], 0, 'f', 1));
		}
		if (renderLag > 5.0)
			problem(HealthLevel::Bad, T("mb.health.p.render").arg(renderLag, 0, 'f', 1));
		else if (renderLag > 1.0)
			problem(HealthLevel::Warning, T("mb.health.p.render").arg(renderLag, 0, 'f', 1));
		if (cpuWindow.size() >= 5) {
			if (cpuAvg > 90.0)
				problem(HealthLevel::Bad, T("mb.health.p.cpu").arg(cpuAvg, 0, 'f', 0));
			else if (cpuAvg > 80.0)
				problem(HealthLevel::Warning, T("mb.health.p.cpu").arg(cpuAvg, 0, 'f', 0));
		}
	}
	emit updated();
}

QString HealthMonitor::levelText(HealthLevel l)
{
	switch (l) {
	case HealthLevel::Idle:
		return T("mb.health.idle");
	case HealthLevel::Good:
		return T("mb.health.good");
	case HealthLevel::Warning:
		return T("mb.health.warning");
	case HealthLevel::Bad:
		return T("mb.health.bad");
	}
	return QString();
}

QString HealthMonitor::levelColor(HealthLevel l)
{
	switch (l) {
	case HealthLevel::Good:
		return QStringLiteral("#4ade80");
	case HealthLevel::Warning:
		return QStringLiteral("#fbbf24");
	case HealthLevel::Bad:
		return QStringLiteral("#f87171");
	default:
		return QStringLiteral("#6b7280");
	}
}

/* ------------------------------------------------------------------------- */
/* Sparkline                                                                 */

Sparkline::Sparkline(QWidget *parent) : QWidget(parent)
{
	setMinimumSize(160, 40);
}

void Sparkline::setData(const QVector<int> &v, int t, const QString &c)
{
	values = v;
	target = t;
	color = c;
	update();
}

void Sparkline::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QRectF r = QRectF(rect()).adjusted(1, 3, -1, -3);
	p.fillRect(rect(), QColor(0x1b, 0x1e, 0x2b));

	int top = int(target * 1.3);
	for (int v : values)
		top = std::max(top, v);
	if (top <= 0)
		return;
	auto yFor = [&](double v) { return r.bottom() - (v / top) * r.height(); };

	if (target > 0) {
		QPen dash(QColor(0x9a, 0xa0, 0xb4));
		dash.setStyle(Qt::DashLine);
		p.setPen(dash);
		p.drawLine(QPointF(r.left(), yFor(target)), QPointF(r.right(), yFor(target)));
	}
	if (values.size() < 2)
		return;
	QPainterPath path;
	const double step = r.width() / double(kHistory - 1);
	const double x0 = r.right() - step * double(values.size() - 1);
	for (int i = 0; i < values.size(); ++i) {
		const QPointF pt(x0 + step * i, yFor(values[i]));
		if (i == 0)
			path.moveTo(pt);
		else
			path.lineTo(pt);
	}
	p.setPen(QPen(QColor(color), 2));
	p.drawPath(path);
}

/* ------------------------------------------------------------------------- */
/* Status-bar button                                                         */

HealthButton::HealthButton(QWidget *parent) : QPushButton(parent)
{
	setObjectName(QStringLiteral("healthButton"));
	setFlat(true);
	setCursor(Qt::PointingHandCursor);
	setToolTip(T("mb.health.open"));
	connect(&HealthMonitor::get(), &HealthMonitor::updated, this, &HealthButton::refresh);
	connect(this, &QPushButton::clicked, this, [this]() {
		if (!dialog)
			dialog = new HealthDialog(window());
		dialog->show();
		dialog->raise();
		dialog->activateWindow();
	});
	refresh();
}

void HealthButton::refresh()
{
	const HealthLevel l = HealthMonitor::get().level();
	setText(QStringLiteral("●  ") + T("mb.health.short").arg(HealthMonitor::levelText(l)));
	setStyleSheet(QStringLiteral("color:%1; border:none; padding:0 8px;").arg(HealthMonitor::levelColor(l)));
}

/* ------------------------------------------------------------------------- */
/* Health window                                                             */

HealthDialog::HealthDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.health.title"));
	setAttribute(Qt::WA_DeleteOnClose);
	setMinimumWidth(520);

	auto *v = new QVBoxLayout(this);
	banner = new QLabel(this);
	banner->setObjectName(QStringLiteral("healthBanner"));
	banner->setTextFormat(Qt::RichText);
	v->addWidget(banner);

	problems = new QLabel(this);
	problems->setWordWrap(true);
	problems->setTextFormat(Qt::RichText);
	v->addWidget(problems);

	auto *pt = new QLabel(T("mb.platforms").toUpper(), this);
	pt->setObjectName(QStringLiteral("sectionTitle"));
	v->addWidget(pt);
	destRows = new QVBoxLayout();
	v->addLayout(destRows);
	noDest = new QLabel(T("mb.health.nodest"), this);
	noDest->setObjectName(QStringLiteral("hint"));
	noDest->setWordWrap(true);
	v->addWidget(noDest);

	auto *pcTitle = new QLabel(T("mb.health.pc").toUpper(), this);
	pcTitle->setObjectName(QStringLiteral("sectionTitle"));
	v->addWidget(pcTitle);
	pc = new QLabel(this);
	pc->setTextFormat(Qt::RichText);
	v->addWidget(pc);

	auto *legend = new QLabel(T("mb.health.legend"), this);
	legend->setObjectName(QStringLiteral("hint"));
	legend->setWordWrap(true);
	v->addWidget(legend);
	v->addStretch();

	connect(&HealthMonitor::get(), &HealthMonitor::updated, this, &HealthDialog::refresh);
	refresh();
}

void HealthDialog::refresh()
{
	HealthMonitor &hm = HealthMonitor::get();
	StreamManager &sm = StreamManager::get();
	const HealthLevel l = hm.level();

	QString title = HealthMonitor::levelText(l);
	if (sm.isTesting())
		title += QStringLiteral("  ·  ") + T("mb.test.label");
	banner->setText(QStringLiteral("<span style='font-size:18px; color:%1'>●</span>&nbsp;&nbsp;"
				       "<span style='font-size:16px; font-weight:bold'>%2</span>")
				.arg(HealthMonitor::levelColor(l), title.toHtmlEscaped()));

	QString p;
	if (l == HealthLevel::Idle)
		p = T("mb.health.idle.hint").toHtmlEscaped();
	else if (hm.problems().isEmpty())
		p = T("mb.health.allgood").toHtmlEscaped();
	for (const QString &line : hm.problems())
		p += QStringLiteral("• ") + line.toHtmlEscaped() + QStringLiteral("<br>");
	problems->setText(p);

	// Platform rows: rebuilt only when the list of live platforms changes.
	QStringList ids = hm.destinations().keys();
	ids.sort();
	if (ids != shownIds) {
		while (QLayoutItem *it = destRows->takeAt(0)) {
			if (QWidget *w = it->widget())
				w->deleteLater();
			delete it;
		}
		rows.clear();
		for (const QString &id : ids) {
			Destination *d = sm.find(id);
			if (!d)
				continue;
			auto *frame = new QFrame(this);
			auto *g = new QGridLayout(frame);
			g->setContentsMargins(0, 4, 0, 4);
			auto *name = new QLabel(QStringLiteral("<b>%1</b>").arg(d->name.toHtmlEscaped()), frame);
			auto *info = new QLabel(frame);
			auto *chart = new Sparkline(frame);
			g->addWidget(name, 0, 0);
			g->addWidget(info, 1, 0);
			g->addWidget(chart, 0, 1, 2, 1);
			g->setColumnStretch(1, 1);
			destRows->addWidget(frame);
			rows.insert(id, {info, chart});
		}
		shownIds = ids;
	}
	noDest->setVisible(ids.isEmpty());
	for (auto it = rows.begin(); it != rows.end(); ++it) {
		const DestHealth h = hm.destinations().value(it.key());
		const int kbps = h.kbpsHistory.isEmpty() ? 0 : h.kbpsHistory.last();
		it.value().first->setText(T("mb.health.dest.line")
						  .arg(kbps)
						  .arg(h.targetKbps)
						  .arg(h.droppedPct, 0, 'f', 1)
						  .arg(int(h.congestion * 100.0f)));
		it.value().second->setData(h.kbpsHistory, h.targetKbps, HealthMonitor::levelColor(h.level));
	}

	auto line = [](const QString &what, const QString &value, bool ok) {
		return QStringLiteral("<tr><td style='padding:2px 16px 2px 0'>%1</td><td style='color:%3'>%2</td></tr>")
			.arg(what, value, ok ? QStringLiteral("#e5e7eb") : QStringLiteral("#fbbf24"));
	};
	QString html = QStringLiteral("<table>");
	html += line(T("mb.health.cpu"), QStringLiteral("%1 %").arg(hm.cpuPercent(), 0, 'f', 0), hm.cpuPercent() <= 80.0);
	html += line(T("mb.health.render"), QStringLiteral("%1 %").arg(hm.renderLagPct(), 0, 'f', 1),
		     hm.renderLagPct() <= 1.0);
	for (int i = 0; i < kLayoutCount; ++i) {
		const QString what = T("mb.health.encode").arg(i == 0 ? QStringLiteral("16:9") : QStringLiteral("9:16"));
		html += hm.encoding(i) ? line(what, QStringLiteral("%1 %").arg(hm.encodeSkipPct(i), 0, 'f', 1),
					      hm.encodeSkipPct(i) <= 1.0)
				       : line(what, T("mb.health.notencoding"), true);
	}
	html += line(T("mb.set.encoder"), sm.encodersBusy() ? sm.activeEncoderName() : QStringLiteral("—"), true);
	html += QStringLiteral("</table>");
	pc->setText(html);
}
