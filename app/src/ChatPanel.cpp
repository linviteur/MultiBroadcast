// SPDX-License-Identifier: GPL-2.0-or-later
#include "ChatPanel.hpp"
#include "AppSettings.hpp"
#include "Dialogs.hpp"
#include "Lang.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFrame>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QString dotFor(ChatStatus s)
{
	switch (s) {
	case ChatStatus::Connected:
		return QStringLiteral("<span style='color:#3ddc84'>●</span>");
	case ChatStatus::Connecting:
	case ChatStatus::Waiting:
		return QStringLiteral("<span style='color:#f5b942'>●</span>");
	case ChatStatus::Error:
		return QStringLiteral("<span style='color:#ff5c5c'>●</span>");
	default:
		return QStringLiteral("<span style='color:#777'>●</span>");
	}
}

QColor colorFor(const ChatMessage &m)
{
	if (m.kind != ChatKind::Message)
		return QColor(0xF5, 0xC5, 0x42); // events stand out in gold
	return QColor(0xE8, 0xE8, 0xEE);
}

QString tagFor(ChatSource s)
{
	switch (s) {
	case ChatSource::YouTube:
		return QStringLiteral("▶ ");
	case ChatSource::TikTok:
		return QStringLiteral("♪ ");
	default:
		return QStringLiteral("• ");
	}
}

QPointer<QDialog> chatWindow;

} // namespace

/* ------------------------------------------------------------------------- */

ChatPanel::ChatPanel(bool popout, QWidget *parent) : QWidget(parent)
{
	auto *v = new QVBoxLayout(this);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(6);

	ytStatus = new QLabel(this);
	ttStatus = new QLabel(this);
	for (QLabel *l : {ytStatus, ttStatus}) {
		l->setTextFormat(Qt::RichText);
		l->setWordWrap(true);
		v->addWidget(l);
	}

	auto *ig = new QPushButton(T("mb.chat.instagram"), this);
	ig->setObjectName(QStringLiteral("linkButton"));
	ig->setToolTip(T("mb.chat.instagram.tip"));
	connect(ig, &QPushButton::clicked, this,
		[]() { QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.instagram.com/"))); });
	v->addWidget(ig);

	auto *buttons = new QHBoxLayout();
	connectBtn = new QPushButton(this);
	connect(connectBtn, &QPushButton::clicked, this, []() {
		ChatHub &h = ChatHub::get();
		if (h.isRunning())
			h.disconnectAll();
		else
			h.connectAll();
	});
	buttons->addWidget(connectBtn, 1);
	auto *settings = new QPushButton(QStringLiteral("⚙"), this);
	settings->setToolTip(T("mb.chat.settings"));
	settings->setFixedWidth(36);
	auto *menu = new QMenu(settings);
	menu->addAction(T("mb.chat.settings") + QStringLiteral("…"), this, [this]() {
		ChatSettingsDialog d(this);
		d.exec();
	});
	menu->addAction(T("mb.chat.testmsgs"), this, []() { ChatHub::get().addTestMessages(); });
	menu->addAction(T("mb.chat.clear"), this, [this]() {
		list->clear();
		shown.clear();
	});
	connect(settings, &QPushButton::clicked, this,
		[settings, menu]() { menu->exec(settings->mapToGlobal(QPoint(0, settings->height()))); });
	buttons->addWidget(settings);
	if (!popout) {
		auto *pop = new QPushButton(QStringLiteral("⧉"), this);
		pop->setToolTip(T("mb.chat.popout"));
		pop->setFixedWidth(36);
		connect(pop, &QPushButton::clicked, this, [this]() { showChatWindow(window()); });
		buttons->addWidget(pop);
	}
	v->addLayout(buttons);

	pinnedBar = new QFrame(this);
	pinnedBar->setObjectName(QStringLiteral("pinnedBar"));
	auto *ph = new QHBoxLayout(pinnedBar);
	ph->setContentsMargins(8, 6, 8, 6);
	pinnedLabel = new QLabel(pinnedBar);
	pinnedLabel->setWordWrap(true);
	ph->addWidget(pinnedLabel, 1);
	auto *unpin = new QPushButton(T("mb.chat.unpin"), pinnedBar);
	connect(unpin, &QPushButton::clicked, this, []() { ChatHub::get().unpin(); });
	ph->addWidget(unpin);
	v->addWidget(pinnedBar);

	list = new QListWidget(this);
	list->setObjectName(QStringLiteral("chatList"));
	list->setWordWrap(true);
	list->setTextElideMode(Qt::ElideNone);
	list->setUniformItemSizes(false);
	list->setContextMenuPolicy(Qt::CustomContextMenu);
	list->setToolTip(T("mb.chat.pin.tip"));
	connect(list, &QListWidget::customContextMenuRequested, this, &ChatPanel::showMenu);
	connect(list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *it) {
		const int row = list->row(it);
		if (row >= 0 && row < shown.size())
			ChatHub::get().pin(shown[row]);
	});
	v->addWidget(list, 1);

	auto *hint = new QLabel(T("mb.chat.hint"), this);
	hint->setObjectName(QStringLiteral("hint"));
	hint->setWordWrap(true);
	v->addWidget(hint);

	ChatHub &h = ChatHub::get();
	for (const ChatMessage &m : h.messages())
		addLine(m);
	connect(&h, &ChatHub::messageAdded, this, &ChatPanel::addLine);
	connect(&h, &ChatHub::statusChanged, this, &ChatPanel::refreshStatus);
	connect(&h, &ChatHub::runningChanged, this, &ChatPanel::refreshStatus);
	connect(&h, &ChatHub::pinnedChanged, this, &ChatPanel::refreshPinned);
	refreshStatus();
	refreshPinned();
}

void ChatPanel::addLine(const ChatMessage &m)
{
	QScrollBar *sb = list->verticalScrollBar();
	const bool atBottom = sb->value() >= sb->maximum() - 4;
	auto *it = new QListWidgetItem(tagFor(m.source) + ChatHub::lineFor(m, false), list);
	it->setForeground(colorFor(m));
	it->setToolTip(ChatHub::sourceName(m.source) + QStringLiteral(" · ") +
		       QDateTime::fromMSecsSinceEpoch(m.time).toString(QStringLiteral("HH:mm:ss")));
	shown.append(m);
	while (list->count() > 300) {
		delete list->takeItem(0);
		shown.removeFirst();
	}
	if (atBottom)
		list->scrollToBottom();
}

void ChatPanel::refreshStatus()
{
	ChatHub &h = ChatHub::get();
	auto line = [&h](ChatSource s) {
		QString text = h.statusText(s);
		if (text.isEmpty())
			text = T("mb.chat.st.off");
		return dotFor(h.status(s)) + QStringLiteral(" <b>%1</b> — %2").arg(ChatHub::sourceName(s), text.toHtmlEscaped());
	};
	ytStatus->setText(line(ChatSource::YouTube));
	ttStatus->setText(line(ChatSource::TikTok));
	connectBtn->setText(h.isRunning() ? T("mb.chat.disconnect") : T("mb.chat.connect"));
}

void ChatPanel::refreshPinned()
{
	ChatHub &h = ChatHub::get();
	pinnedBar->setVisible(h.hasPinned());
	if (h.hasPinned())
		pinnedLabel->setText(QStringLiteral("📌 ") + ChatHub::lineFor(h.pinned(), false));
}

void ChatPanel::showMenu(const QPoint &pos)
{
	QListWidgetItem *it = list->itemAt(pos);
	if (!it)
		return;
	const int row = list->row(it);
	if (row < 0 || row >= shown.size())
		return;
	const ChatMessage m = shown[row];
	QMenu menu(this);
	menu.addAction(T("mb.chat.pin"), this, [m]() { ChatHub::get().pin(m); });
	if (ChatHub::get().hasPinned())
		menu.addAction(T("mb.chat.unpin"), this, []() { ChatHub::get().unpin(); });
	menu.addAction(T("mb.chat.copy"), this,
		       [m]() { QApplication::clipboard()->setText(ChatHub::lineFor(m, false)); });
	menu.exec(list->viewport()->mapToGlobal(pos));
}

/* ------------------------------------------------------------------------- */

ChatSettingsDialog::ChatSettingsDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.chat.settings"));
	resize(560, 0);
	auto *v = new QVBoxLayout(this);
	QSettings &ini = AppSettings::ini();

	auto *yt = new QGroupBox(QStringLiteral("YouTube"), this);
	auto *yf = new QFormLayout(yt);
	youtube = new QLineEdit(ini.value("chat/youtube").toString(), yt);
	youtube->setPlaceholderText(QStringLiteral("@yourchannel"));
	yf->addRow(T("mb.chat.yt.channel"), youtube);
	auto *ytHelp = new QLabel(T("mb.chat.yt.help"), yt);
	ytHelp->setWordWrap(true);
	ytHelp->setObjectName(QStringLiteral("hint"));
	yf->addRow(ytHelp);
	v->addWidget(yt);

	auto *tt = new QGroupBox(QStringLiteral("TikTok"), this);
	auto *tf = new QFormLayout(tt);
	tiktok = new QLineEdit(ini.value("chat/tiktok").toString(), tt);
	tiktok->setPlaceholderText(QStringLiteral("@yourname"));
	tf->addRow(T("mb.chat.tt.user"), tiktok);
	eulerKey = new QLineEdit(ChatHub::eulerKey(), tt);
	tf->addRow(T("mb.chat.tt.key"), makeSecretField(eulerKey, tt));
	auto *ttHelp = new QLabel(T("mb.chat.tt.help"), tt);
	ttHelp->setWordWrap(true);
	ttHelp->setTextFormat(Qt::RichText);
	ttHelp->setOpenExternalLinks(true);
	ttHelp->setObjectName(QStringLiteral("hint"));
	tf->addRow(ttHelp);
	v->addWidget(tt);

	auto *ov = new QGroupBox(T("mb.chat.onstream"), this);
	auto *of = new QFormLayout(ov);
	lines = new QSpinBox(ov);
	lines->setRange(1, 20);
	lines->setValue(ChatHub::overlayLines());
	of->addRow(T("mb.chat.lines"), lines);
	alertFollow = new QCheckBox(T("mb.chat.alert.follow"), ov);
	alertGift = new QCheckBox(T("mb.chat.alert.gift"), ov);
	alertMember = new QCheckBox(T("mb.chat.alert.member"), ov);
	alertShare = new QCheckBox(T("mb.chat.alert.share"), ov);
	alertFollow->setChecked(ChatHub::alertOn(ChatKind::Follow));
	alertGift->setChecked(ChatHub::alertOn(ChatKind::Gift));
	alertMember->setChecked(ChatHub::alertOn(ChatKind::Member));
	alertShare->setChecked(ChatHub::alertOn(ChatKind::Share));
	of->addRow(T("mb.chat.alerts"), alertFollow);
	of->addRow(QString(), alertGift);
	of->addRow(QString(), alertMember);
	of->addRow(QString(), alertShare);
	auto *ovHelp = new QLabel(T("mb.chat.onstream.help"), ov);
	ovHelp->setWordWrap(true);
	ovHelp->setObjectName(QStringLiteral("hint"));
	of->addRow(ovHelp);
	v->addWidget(ov);

	autoConnect = new QCheckBox(T("mb.chat.auto"), this);
	autoConnect->setChecked(ChatHub::autoConnect());
	v->addWidget(autoConnect);

	auto *bb = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(bb, &QDialogButtonBox::accepted, this, [this]() {
		save();
		accept();
	});
	connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(bb);
}

void ChatSettingsDialog::save()
{
	QSettings &ini = AppSettings::ini();
	const bool changed = ini.value("chat/youtube").toString() != youtube->text().trimmed() ||
			     ini.value("chat/tiktok").toString() != tiktok->text().trimmed() ||
			     ChatHub::eulerKey() != eulerKey->text().trimmed();
	ini.setValue("chat/youtube", youtube->text().trimmed());
	ini.setValue("chat/tiktok", tiktok->text().trimmed());
	if (eulerKey->text().trimmed().isEmpty())
		SecureStore::removeSecret(QStringLiteral("euler_api_key"));
	else
		SecureStore::setSecret(QStringLiteral("euler_api_key"), eulerKey->text().trimmed());
	ini.setValue("chat/overlay_lines", lines->value());
	ini.setValue("chat/alert_follow", alertFollow->isChecked());
	ini.setValue("chat/alert_gift", alertGift->isChecked());
	ini.setValue("chat/alert_member", alertMember->isChecked());
	ini.setValue("chat/alert_share", alertShare->isChecked());
	ini.setValue("chat/autoconnect", autoConnect->isChecked());
	ini.sync();

	ChatHub &h = ChatHub::get();
	if (changed && h.isRunning()) {
		h.disconnectAll();
		h.connectAll();
	} else {
		emit h.statusChanged();
	}
}

void showChatWindow(QWidget *parent)
{
	if (!chatWindow) {
		auto *d = new QDialog(parent, Qt::Window);
		d->setAttribute(Qt::WA_DeleteOnClose);
		d->setWindowTitle(T("mb.chat.window"));
		d->resize(420, 640);
		auto *v = new QVBoxLayout(d);
		v->addWidget(new ChatPanel(true, d));
		chatWindow = d;
	}
	chatWindow->show();
	chatWindow->raise();
	chatWindow->activateWindow();
}
