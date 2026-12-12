// SPDX-License-Identifier: GPL-2.0-or-later
#include "MainWindow.hpp"
#include "AppSettings.hpp"
#include "Chat.hpp"
#include "ChatPanel.hpp"
#include "CheckDialog.hpp"
#include "Dialogs.hpp"
#include "Health.hpp"
#include "Hotkeys.hpp"
#include "LiveDetails.hpp"
#include "Lang.hpp"
#include "Panels.hpp"
#include "PreviewWidget.hpp"
#include "RemoteServer.hpp"
#include "SceneModel.hpp"
#include "SettingsDialog.hpp"
#include "Soundboard.hpp"
#include "SourceFactory.hpp"
#include "StreamManager.hpp"
#include "Templates.hpp"
#include "Timers.hpp"
#include "Updates.hpp"

#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QSplitter>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cstring>

#ifndef MB_VERSION
#define MB_VERSION "dev"
#endif

namespace {

QLabel *sectionTitle(const QString &text, QWidget *parent)
{
	auto *l = new QLabel(text.toUpper(), parent);
	l->setObjectName(QStringLiteral("sectionTitle"));
	return l;
}

QPushButton *smallButton(const QString &text, const QString &tip, QWidget *parent)
{
	auto *b = new QPushButton(text, parent);
	b->setObjectName(QStringLiteral("iconButton"));
	b->setToolTip(tip);
	return b;
}

QString formatTime(qint64 secs)
{
	return QStringLiteral("%1:%2:%3")
		.arg(secs / 3600, 2, 10, QLatin1Char('0'))
		.arg((secs / 60) % 60, 2, 10, QLatin1Char('0'))
		.arg(secs % 60, 2, 10, QLatin1Char('0'));
}

} // namespace

MainWindow::MainWindow()
{
	setWindowTitle(QStringLiteral("MultiBroadcast"));
	resize(1500, 900);
	setMinimumSize(1100, 680);

	auto *central = new QWidget(this);
	auto *v = new QVBoxLayout(central);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(0);
	v->addWidget(buildTopBar());

	auto *split = new QSplitter(Qt::Horizontal, central);
	split->setChildrenCollapsible(false);
	split->addWidget(buildLeftColumn());
	split->addWidget(buildCenter());
	split->addWidget(buildRightColumn());
	split->setStretchFactor(0, 0);
	split->setStretchFactor(1, 1);
	split->setStretchFactor(2, 0);
	split->setSizes({270, 900, 320});
	v->addWidget(split, 1);
	setCentralWidget(central);

	buildStatusBar();
	buildShortcuts();

	saveTimer = new QTimer(this);
	saveTimer->setSingleShot(true);
	saveTimer->setInterval(1500);
	connect(saveTimer, &QTimer::timeout, this, []() { SceneModel::get().save(); });

	SceneModel &model = SceneModel::get();
	connect(&model, &SceneModel::scenesChanged, this, [this]() {
		refreshScenes();
		markDirty();
	});
	connect(&model, &SceneModel::currentChanged, this, [this]() {
		refreshScenes();
		for (auto *p : previews)
			p->clearSelection();
		refreshSources();
		markDirty();
	});
	connect(&model, &SceneModel::itemsChanged, this, [this]() {
		refreshSources();
		markDirty();
	});

	StreamManager &sm = StreamManager::get();
	connect(&sm, &StreamManager::liveChanged, this, &MainWindow::updateLiveUi);
	connect(&sm, &StreamManager::recordingChanged, this, &MainWindow::updateLiveUi);
	connect(&sm, &StreamManager::testChanged, this, &MainWindow::updateLiveUi);
	// Video settings changed during a live are applied once everything has stopped.
	auto applyLater = [this](bool on) {
		if (!on)
			QTimer::singleShot(2500, this, [this]() { applyVideoSettings(this, true); });
	};
	connect(&sm, &StreamManager::liveChanged, this, applyLater);
	connect(&sm, &StreamManager::recordingChanged, this, applyLater);
	connect(&sm, &StreamManager::testChanged, this, applyLater);

	connect(&sm, &StreamManager::liveChanged, this, [](bool live) {
		if (live)
			YouTubeAccount::get().applyOnLive();
	});
	connect(&YouTubeAccount::get(), &YouTubeAccount::notice, this,
		[this](const QString &text) { statusBar()->showMessage(text, 15000); });
	connect(&Hotkeys::get(), &Hotkeys::triggered, this, &MainWindow::onHotkey);

	setActiveLayout(Layout::Horizontal);
	refreshScenes();
	refreshSources();
	updateLiveUi();
	QTimer::singleShot(1200, this, &MainWindow::offerFirstCheck);
}

MainWindow::~MainWindow()
{
	if (cpuInfo)
		os_cpu_usage_info_destroy(cpuInfo);
}

/* ------------------------------------------------------------------------- */
/* Layout of the window                                                      */

QWidget *MainWindow::buildTopBar()
{
	auto *bar = new QFrame(this);
	bar->setObjectName(QStringLiteral("topBar"));
	auto *h = new QHBoxLayout(bar);
	h->setContentsMargins(16, 10, 16, 10);
	h->setSpacing(10);

	auto *logo = new QLabel(QStringLiteral("<span style='color:#ff3b5c'>●</span> MultiBroadcast"), bar);
	logo->setObjectName(QStringLiteral("logo"));
	h->addWidget(logo);
	h->addStretch();

	liveTime = new QLabel(bar);
	liveTime->setObjectName(QStringLiteral("liveTime"));
	h->addWidget(liveTime);

	testBtn = new QPushButton(bar);
	testBtn->setObjectName(QStringLiteral("topButton"));
	testBtn->setCursor(Qt::PointingHandCursor);
	testBtn->setToolTip(T("mb.test.tip"));
	connect(testBtn, &QPushButton::clicked, this, &MainWindow::onTest);
	h->addWidget(testBtn);

	recBtn = new QPushButton(bar);
	recBtn->setObjectName(QStringLiteral("recButton"));
	recBtn->setCursor(Qt::PointingHandCursor);
	connect(recBtn, &QPushButton::clicked, this, &MainWindow::onRecord);
	h->addWidget(recBtn);

	liveBtn = new QPushButton(bar);
	liveBtn->setObjectName(QStringLiteral("liveButton"));
	liveBtn->setCursor(Qt::PointingHandCursor);
	liveBtn->setMinimumWidth(240);
	connect(liveBtn, &QPushButton::clicked, this, &MainWindow::onGoLive);
	h->addWidget(liveBtn);

	auto *detailsBtn = new QPushButton(QStringLiteral("📝  ") + T("mb.live.short"), bar);
	detailsBtn->setObjectName(QStringLiteral("topButton"));
	detailsBtn->setToolTip(T("mb.live.title"));
	connect(detailsBtn, &QPushButton::clicked, this, [this]() {
		LiveDetailsDialog d(this);
		d.exec();
	});
	h->addWidget(detailsBtn);

	auto *settingsBtn = new QPushButton(QStringLiteral("⚙  ") + T("mb.settings"), bar);
	settingsBtn->setObjectName(QStringLiteral("topButton"));
	connect(settingsBtn, &QPushButton::clicked, this, &MainWindow::openSettings);
	h->addWidget(settingsBtn);

	auto *helpBtn = new QToolButton(bar);
	helpBtn->setObjectName(QStringLiteral("topButton"));
	helpBtn->setText(QStringLiteral("☰"));
	helpBtn->setPopupMode(QToolButton::InstantPopup);
	auto *menu = new QMenu(helpBtn);
	menu->addAction(T("mb.check.open"), this, [this]() {
		CheckDialog d(this);
		d.exec();
	});
	menu->addAction(T("mb.remote.title") + QStringLiteral("…"), this, [this]() {
		RemoteDialog d(this);
		d.exec();
	});
	menu->addAction(T("mb.sb.title") + QStringLiteral("…"), this, [this]() {
		SoundboardDialog d(this);
		d.exec();
	});
	menu->addAction(T("mb.chat.window") + QStringLiteral("…"), this, [this]() { showChatWindow(this); });
	menu->addAction(T("mb.live.title") + QStringLiteral("…"), this, [this]() {
		LiveDetailsDialog d(this);
		d.exec();
	});
	menu->addAction(T("mb.health.open"), this, [this]() {
		auto *d = new HealthDialog(this);
		d->show();
	});
	menu->addSeparator();
	menu->addAction(T("mb.help.guide"), this, [this]() {
		KeyGuideDialog d(Platform::YouTube, this);
		d.exec();
	});
	menu->addSeparator();
	menu->addAction(Lang::language() == QStringLiteral("fr") ? QStringLiteral("Exporter ma configuration…")
								  : QStringLiteral("Export my setup…"),
			this, &MainWindow::exportSetup);
	menu->addAction(Lang::language() == QStringLiteral("fr") ? QStringLiteral("Importer une configuration…")
								  : QStringLiteral("Import a setup…"),
			this, &MainWindow::importSetup);
	menu->addSeparator();
	menu->addAction(Lang::language() == QStringLiteral("fr") ? QStringLiteral("Ouvrir le dossier des enregistrements")
								  : QStringLiteral("Open recordings folder"),
			this, []() {
				QDesktopServices::openUrl(
					QUrl::fromLocalFile(StreamManager::get().lastRecordingFolder()));
			});
	menu->addAction(T("mb.help.logs"), this,
			[]() { QDesktopServices::openUrl(QUrl::fromLocalFile(AppSettings::logsDir())); });
	menu->addSeparator();
	menu->addAction(T("mb.update.checknow"), this, []() { UpdateChecker::get().checkNow(); });
	menu->addAction(T("mb.help.about"), this, [this]() {
		QMessageBox box(this);
		box.setWindowTitle(T("mb.help.about"));
		box.setTextFormat(Qt::RichText);
		box.setTextInteractionFlags(Qt::TextBrowserInteraction);
		box.setText(T("mb.help.about.text").arg(QStringLiteral(MB_VERSION)));
		box.exec();
	});
	helpBtn->setMenu(menu);
	h->addWidget(helpBtn);
	return bar;
}

QWidget *MainWindow::buildLeftColumn()
{
	auto *col = new QFrame(this);
	col->setObjectName(QStringLiteral("sidePanel"));
	col->setMinimumWidth(240);
	auto *v = new QVBoxLayout(col);
	v->setContentsMargins(12, 12, 12, 12);
	v->setSpacing(8);

	// Scenes
	v->addWidget(sectionTitle(T("mb.scenes"), col));
	sceneList = new QListWidget(col);
	sceneList->setObjectName(QStringLiteral("sceneList"));
	sceneList->setEditTriggers(QAbstractItemView::NoEditTriggers);
	connect(sceneList, &QListWidget::itemClicked, this,
		[this](QListWidgetItem *it) { SceneModel::get().setCurrent(sceneList->row(it)); });
	connect(sceneList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *it) {
		const int row = sceneList->row(it);
		bool ok = false;
		QString n = QInputDialog::getText(this, T("mb.rename"), T("mb.scene.name"), QLineEdit::Normal,
						  SceneModel::get().name(row), &ok);
		if (ok)
			SceneModel::get().renameScene(row, n);
	});
	v->addWidget(sceneList, 2);

	auto *sceneButtons = new QHBoxLayout();
	auto *addScene = smallButton(QStringLiteral("+"), T("mb.scene.add"), col);
	auto *delScene = smallButton(QStringLiteral("−"), T("mb.remove"), col);
	auto *renScene = smallButton(QStringLiteral("✎"), T("mb.rename"), col);
	auto *upScene = smallButton(QStringLiteral("▲"), T("mb.moveup"), col);
	auto *downScene = smallButton(QStringLiteral("▼"), T("mb.movedown"), col);
	auto *sceneMenu = new QMenu(addScene);
	sceneMenu->addAction(T("mb.scene.empty"), this, [this]() {
		bool ok = false;
		QString n = QInputDialog::getText(this, T("mb.scene.add"), T("mb.scene.name"), QLineEdit::Normal,
						  QString(), &ok);
		if (!ok || n.trimmed().isEmpty())
			return;
		int idx = SceneModel::get().addScene(n.trimmed());
		SceneModel::get().setCurrent(idx);
	});
	QMenu *tplMenu = sceneMenu->addMenu(T("mb.tpl.menu"));
	for (const QString &id : Templates::ids()) {
		tplMenu->addAction(Templates::label(id), this, [this, id]() {
			if (Templates::add(id) < 0)
				return;
			ChatHub::get().refreshAll();
			// A new webcam needs to be chosen once.
			for (const OBSSource &src : SceneModel::get().allSources()) {
				const char *sid = obs_source_get_unversioned_id(src);
				if (!sid || (strcmp(sid, "dshow_input") != 0 && strcmp(sid, "v4l2_input") != 0))
					continue;
				OBSDataAutoRelease st = obs_source_get_settings(src);
				const char *dev = obs_data_get_string(st, "video_device_id");
				const char *dev2 = obs_data_get_string(st, "device_id");
				if ((!dev || !*dev) && (!dev2 || !*dev2)) {
					QMessageBox::information(this, T("mb.tpl.menu"), T("mb.tpl.choosecam"));
					openProperties(src);
				}
				break;
			}
		});
	}
	connect(addScene, &QPushButton::clicked, this, [addScene, sceneMenu]() {
		sceneMenu->exec(addScene->mapToGlobal(QPoint(0, addScene->height())));
	});
	connect(delScene, &QPushButton::clicked, this, [this]() {
		SceneModel &m = SceneModel::get();
		const int row = m.current();
		if (m.count() <= 1) {
			QMessageBox::information(this, T("mb.scenes"), T("mb.scene.last"));
			return;
		}
		if (QMessageBox::question(this, T("mb.confirm.title"), T("mb.scene.remove.confirm").arg(m.name(row))) ==
		    QMessageBox::Yes)
			m.removeScene(row);
	});
	connect(renScene, &QPushButton::clicked, this, [this]() {
		const int row = SceneModel::get().current();
		bool ok = false;
		QString n = QInputDialog::getText(this, T("mb.rename"), T("mb.scene.name"), QLineEdit::Normal,
						  SceneModel::get().name(row), &ok);
		if (ok)
			SceneModel::get().renameScene(row, n);
	});
	connect(upScene, &QPushButton::clicked, this,
		[]() { SceneModel::get().moveScene(SceneModel::get().current(), -1); });
	connect(downScene, &QPushButton::clicked, this,
		[]() { SceneModel::get().moveScene(SceneModel::get().current(), 1); });
	for (auto *b : {addScene, delScene, renScene, upScene, downScene})
		sceneButtons->addWidget(b);
	sceneButtons->addStretch();
	v->addLayout(sceneButtons);

	// Sources
	v->addSpacing(8);
	sourcesTitle = sectionTitle(T("mb.sources"), col);
	v->addWidget(sourcesTitle);
	sourceList = new QListWidget(col);
	sourceList->setObjectName(QStringLiteral("sourceList"));
	sourceList->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(sourceList, &QListWidget::currentRowChanged, this, [this]() {
		if (refreshingSources)
			return;
		obs_source_t *src = selectedSource();
		for (auto *p : previews)
			p->selectSource(src);
	});
	connect(sourceList, &QListWidget::itemChanged, this, [this](QListWidgetItem *it) {
		if (refreshingSources)
			return;
		OBSSourceAutoRelease src = obs_get_source_by_uuid(it->data(Qt::UserRole).toString().toUtf8().constData());
		obs_sceneitem_t *item = SceneModel::get().findItem(activeLayout, src);
		if (item)
			obs_sceneitem_set_visible(item, it->checkState() == Qt::Checked);
		markDirty();
	});
	connect(sourceList, &QListWidget::itemDoubleClicked, this, [this]() { openProperties(selectedSource()); });
	connect(sourceList, &QListWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
		showSourceMenu(selectedSource(), sourceList->viewport()->mapToGlobal(pos));
	});
	v->addWidget(sourceList, 3);

	auto *srcButtons = new QHBoxLayout();
	auto *addSrc = smallButton(QStringLiteral("+"), T("mb.source.add"), col);
	auto *delSrc = smallButton(QStringLiteral("−"), T("mb.remove"), col);
	auto *propSrc = smallButton(QStringLiteral("⚙"), T("mb.properties"), col);
	auto *trSrc = smallButton(QStringLiteral("⤢"), T("mb.transform"), col);
	auto *upSrc = smallButton(QStringLiteral("▲"), T("mb.moveup"), col);
	auto *downSrc = smallButton(QStringLiteral("▼"), T("mb.movedown"), col);

	auto *addMenu = new QMenu(addSrc);
	const std::pair<SourceKind, const char *> kinds[] = {
		{SourceKind::Screen, "🖥  "},     {SourceKind::Window, "🗔  "}, {SourceKind::Camera, "📷  "},
		{SourceKind::Image, "🖼  "},      {SourceKind::Background, "🌄  "}, {SourceKind::Text, "🔤  "},
		{SourceKind::Banner, "📢  "},     {SourceKind::Color, "🎨  "},  {SourceKind::Media, "🎞  "},
		{SourceKind::Timer, "⏱  "},       {SourceKind::Chat, "💬  "},   {SourceKind::Pinned, "📌  "},
		{SourceKind::Alerts, "🔔  "},
	};
	for (const auto &k : kinds) {
		const int kind = int(k.first);
		addMenu->addAction(QString::fromUtf8(k.second) + SourceFactory::defaultName(k.first), this,
				   [this, kind]() { addSource(kind); });
	}
	auto *existing = addMenu->addMenu(T("mb.source.existing"));
	connect(existing, &QMenu::aboutToShow, this, [this, existing]() {
		existing->clear();
		for (const OBSSource &src : SceneModel::get().allSources()) {
			if (SceneModel::get().findItem(Layout::Horizontal, src) ||
			    SceneModel::get().findItem(Layout::Vertical, src))
				continue;
			OBSSource keep = src;
			existing->addAction(QString::fromUtf8(obs_source_get_name(src)), this,
					    [this, keep]() { addExistingSource(keep); });
		}
		if (existing->isEmpty())
			existing->addAction(QStringLiteral("—"))->setEnabled(false);
	});
	connect(addSrc, &QPushButton::clicked, this,
		[addSrc, addMenu]() { addMenu->exec(addSrc->mapToGlobal(QPoint(0, addSrc->height()))); });

	connect(delSrc, &QPushButton::clicked, this, [this]() { removeSource(selectedSource()); });
	connect(propSrc, &QPushButton::clicked, this, [this]() { openProperties(selectedSource()); });
	connect(trSrc, &QPushButton::clicked, this, [this]() { openTransform(selectedSource()); });
	connect(upSrc, &QPushButton::clicked, this, [this]() {
		if (obs_source_t *s = selectedSource())
			SceneModel::get().moveItem(s, 1);
	});
	connect(downSrc, &QPushButton::clicked, this, [this]() {
		if (obs_source_t *s = selectedSource())
			SceneModel::get().moveItem(s, -1);
	});
	for (auto *b : {addSrc, delSrc, propSrc, trSrc, upSrc, downSrc})
		srcButtons->addWidget(b);
	srcButtons->addStretch();
	v->addLayout(srcButtons);
	return col;
}

QWidget *MainWindow::buildCenter()
{
	auto *center = new QWidget(this);
	auto *v = new QVBoxLayout(center);
	v->setContentsMargins(12, 12, 12, 12);
	v->setSpacing(10);

	auto *row = new QSplitter(Qt::Horizontal, center);
	row->setChildrenCollapsible(false);
	for (int i = 0; i < kLayoutCount; ++i) {
		const Layout l = Layout(i);
		auto *frame = new QFrame(row);
		frame->setObjectName(QStringLiteral("previewFrame"));
		auto *fv = new QVBoxLayout(frame);
		fv->setContentsMargins(8, 8, 8, 8);
		fv->setSpacing(6);
		auto *caption = new QLabel(l == Layout::Horizontal ? T("mb.layout.h.caption") : T("mb.layout.v.caption"),
					   frame);
		caption->setObjectName(QStringLiteral("previewCaption"));
		fv->addWidget(caption);
		previews[i] = new PreviewWidget(l, frame);
		fv->addWidget(previews[i], 1);
		row->addWidget(frame);

		PreviewWidget *p = previews[i];
		connect(p, &PreviewWidget::activated, this, &MainWindow::setActiveLayout);
		connect(p, &PreviewWidget::selectionChanged, this, [this](obs_source_t *src) {
			for (auto *other : previews)
				other->selectSource(src);
			syncSourceSelection(src);
		});
		connect(p, &PreviewWidget::itemEdited, this, &MainWindow::markDirty);
		connect(p, &PreviewWidget::contextMenuRequested, this, &MainWindow::showSourceMenu);
		connect(p, &PreviewWidget::removeRequested, this, &MainWindow::removeSource);
	}
	row->setStretchFactor(0, 16);
	row->setStretchFactor(1, 7);
	v->addWidget(row, 1);

	auto *hint = new QLabel(T("mb.source.hint"), center);
	hint->setObjectName(QStringLiteral("hint"));
	hint->setWordWrap(true);
	v->addWidget(hint);

	auto *audioFrame = new QFrame(center);
	audioFrame->setObjectName(QStringLiteral("audioFrame"));
	auto *av = new QVBoxLayout(audioFrame);
	av->setContentsMargins(10, 8, 10, 8);
	av->addWidget(sectionTitle(T("mb.audio"), audioFrame));
	mixer = new AudioMixer(audioFrame);
	av->addWidget(mixer);
	v->addWidget(audioFrame);
	return center;
}

QWidget *MainWindow::buildRightColumn()
{
	auto *side = new QFrame(this);
	side->setObjectName(QStringLiteral("sidePanel"));
	side->setMinimumWidth(300);
	auto *sv = new QVBoxLayout(side);
	sv->setContentsMargins(12, 12, 12, 12);
	sv->setSpacing(8);

	auto *tabs = new QTabWidget(side);
	tabs->setObjectName(QStringLiteral("sideTabs"));
	tabs->setDocumentMode(true);
	auto *platforms = new QWidget(tabs);
	auto *pv = new QVBoxLayout(platforms);
	pv->setContentsMargins(0, 8, 0, 0);
	pv->setSpacing(8);
	tabs->addTab(platforms, T("mb.platforms"));
	auto *chatTab = new QWidget(tabs);
	auto *cv = new QVBoxLayout(chatTab);
	cv->setContentsMargins(0, 8, 0, 0);
	cv->addWidget(new ChatPanel(false, chatTab));
	tabs->addTab(chatTab, T("mb.chat"));
	sv->addWidget(tabs, 1);
	QWidget *col = platforms; // the platform widgets below go in the first tab
	QVBoxLayout *v = pv;

	auto *scroll = new QScrollArea(col);
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	destPanel = new DestinationsPanel(scroll);
	scroll->setWidget(destPanel);
	v->addWidget(scroll, 1);

	auto *guide = new QPushButton(T("mb.dest.guide"), col);
	guide->setObjectName(QStringLiteral("linkButton"));
	connect(guide, &QPushButton::clicked, this, [this]() {
		KeyGuideDialog d(Platform::YouTube, this);
		d.exec();
	});
	v->addWidget(guide);
	return side;
}

void MainWindow::buildStatusBar()
{
	cpuLabel = new QLabel(this);
	fpsLabel = new QLabel(this);
	droppedLabel = new QLabel(this);
	encoderLabel = new QLabel(this);
	statusBar()->addWidget(new HealthButton(this));
	auto *updateBtn = new QPushButton(this);
	updateBtn->setObjectName(QStringLiteral("updateButton"));
	updateBtn->setCursor(Qt::PointingHandCursor);
	updateBtn->hide();
	auto showUpdate = [updateBtn](const QString &version, const QString &) {
		updateBtn->setText(QStringLiteral("⬆ ") + T("mb.update.available").arg(version));
		updateBtn->show();
	};
	connect(&UpdateChecker::get(), &UpdateChecker::updateAvailable, updateBtn, showUpdate);
	connect(updateBtn, &QPushButton::clicked, this, [this]() {
		UpdateChecker &u = UpdateChecker::get();
		if (QMessageBox::question(this, T("mb.update.title"), T("mb.update.text").arg(u.version())) ==
		    QMessageBox::Yes)
			QDesktopServices::openUrl(QUrl(u.pageUrl()));
	});
	if (UpdateChecker::get().hasUpdate())
		showUpdate(UpdateChecker::get().version(), QString());
	statusBar()->addWidget(updateBtn);
	statusBar()->addPermanentWidget(encoderLabel);
	statusBar()->addPermanentWidget(droppedLabel);
	statusBar()->addPermanentWidget(fpsLabel);
	statusBar()->addPermanentWidget(cpuLabel);

	cpuInfo = os_cpu_usage_info_start();
	statusTimer = new QTimer(this);
	connect(statusTimer, &QTimer::timeout, this, &MainWindow::updateStatus);
	statusTimer->start(1000);
	updateStatus();
}

void MainWindow::onHotkey(const QString &action)
{
	SceneModel &m = SceneModel::get();
	if (action == QStringLiteral("golive")) {
		onGoLive();
	} else if (action == QStringLiteral("record")) {
		onRecord();
	} else if (action == QStringLiteral("mute")) {
		if (obs_source_t *mic = Engine::get().micAudio()) {
			obs_source_set_muted(mic, !obs_source_muted(mic));
			statusBar()->showMessage(obs_source_muted(mic) ? T("mb.hotkey.muted") : T("mb.hotkey.unmuted"), 3000);
		}
	} else if (action == QStringLiteral("nextscene") && m.count() > 0) {
		m.setCurrent((m.current() + 1) % m.count());
	} else if (action == QStringLiteral("prevscene") && m.count() > 0) {
		m.setCurrent((m.current() + m.count() - 1) % m.count());
	} else if (action == QStringLiteral("unpin")) {
		ChatHub::get().unpin();
	}
}

void MainWindow::buildShortcuts()
{
	// Ctrl+1 … Ctrl+9: switch scene. Ctrl+M: mute/unmute the microphone.
	for (int i = 0; i < 9; ++i) {
		auto *sc = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key(Qt::Key_1 + i)), this);
		connect(sc, &QShortcut::activated, this, [i]() { SceneModel::get().setCurrent(i); });
	}
	auto *mute = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_M), this);
	connect(mute, &QShortcut::activated, this, []() {
		if (obs_source_t *mic = Engine::get().micAudio())
			obs_source_set_muted(mic, !obs_source_muted(mic));
	});
}

/* ------------------------------------------------------------------------- */
/* Scenes and sources                                                        */

void MainWindow::setActiveLayout(Layout l)
{
	activeLayout = l;
	for (auto *p : previews)
		if (p) {
			p->setActive(p->layout() == l);
			if (auto *frame = qobject_cast<QFrame *>(p->parentWidget())) {
				frame->setProperty("active", p->layout() == l);
				frame->style()->unpolish(frame);
				frame->style()->polish(frame);
			}
		}
	if (sourcesTitle)
		sourcesTitle->setText((T("mb.sources") + QStringLiteral(" · ") +
				       (l == Layout::Horizontal ? QStringLiteral("16:9") : QStringLiteral("9:16")))
					      .toUpper());
	refreshSources();
}

void MainWindow::refreshScenes()
{
	SceneModel &m = SceneModel::get();
	const QSignalBlocker block(sceneList);
	sceneList->clear();
	for (int i = 0; i < m.count(); ++i) {
		QString label = m.name(i);
		if (i < 9)
			label += QStringLiteral("   ·  Ctrl+%1").arg(i + 1);
		sceneList->addItem(label);
	}
	sceneList->setCurrentRow(m.current());
}

void MainWindow::refreshSources()
{
	if (!sourceList)
		return;
	refreshingSources = true;
	obs_source_t *keep = activePreview() ? activePreview()->selectedSource() : nullptr;
	sourceList->clear();
	int selectRow = -1;
	for (const OBSSceneItem &item : SceneModel::get().items(activeLayout)) {
		obs_source_t *src = obs_sceneitem_get_source(item);
		auto *it = new QListWidgetItem(QString::fromUtf8(obs_source_get_name(src)));
		it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
		it->setCheckState(obs_sceneitem_visible(item) ? Qt::Checked : Qt::Unchecked);
		it->setToolTip(T("mb.source.visible"));
		it->setData(Qt::UserRole, QString::fromUtf8(obs_source_get_uuid(src)));
		sourceList->addItem(it);
		if (src == keep)
			selectRow = sourceList->count() - 1;
	}
	sourceList->setCurrentRow(selectRow);
	refreshingSources = false;
}

void MainWindow::syncSourceSelection(obs_source_t *source)
{
	refreshingSources = true;
	int row = -1;
	if (source) {
		const QString uuid = QString::fromUtf8(obs_source_get_uuid(source));
		for (int i = 0; i < sourceList->count(); ++i)
			if (sourceList->item(i)->data(Qt::UserRole).toString() == uuid)
				row = i;
	}
	sourceList->setCurrentRow(row);
	refreshingSources = false;
}

obs_source_t *MainWindow::selectedSource() const
{
	QListWidgetItem *it = sourceList ? sourceList->currentItem() : nullptr;
	if (!it)
		return nullptr;
	OBSSourceAutoRelease src = obs_get_source_by_uuid(it->data(Qt::UserRole).toString().toUtf8().constData());
	// The scene keeps the source alive, so returning the raw pointer is safe.
	return src.Get();
}

void MainWindow::addSource(int kindInt)
{
	const SourceKind kind = SourceKind(kindInt);
	bool ok = false;
	QString name = QInputDialog::getText(this, T("mb.source.add"), T("mb.source.name"), QLineEdit::Normal,
					     SceneModel::get().uniqueSourceName(SourceFactory::defaultName(kind)), &ok);
	if (!ok)
		return;

	OBSSourceAutoRelease src = SourceFactory::create(kind, name);
	if (!src) {
		QMessageBox::warning(this, T("mb.error"), T("mb.err.generic"));
		return;
	}
	if (kind == SourceKind::Timer) {
		TimerDialog d(src, this);
		if (d.exec() != QDialog::Accepted) {
			obs_source_remove(src);
			return;
		}
	} else if (SourceFactory::needsSetup(kind)) {
		PropertiesDialog d(src, this);
		if (d.exec() != QDialog::Accepted) {
			obs_source_remove(src);
			return;
		}
	}
	SceneModel::get().addToCurrent(src, SourceFactory::placementFor(kind));
	if (kind == SourceKind::Chat || kind == SourceKind::Pinned || kind == SourceKind::Alerts)
		ChatHub::get().refreshAll();
	for (auto *p : previews)
		p->selectSource(src);
	syncSourceSelection(src);
}

void MainWindow::addExistingSource(obs_source_t *source)
{
	SceneModel::get().addToCurrent(source, Placement::Fit);
}

void MainWindow::removeSource(obs_source_t *source)
{
	if (!source)
		return;
	if (QMessageBox::question(this, T("mb.confirm.title"),
				  T("mb.source.remove.confirm").arg(QString::fromUtf8(obs_source_get_name(source)))) !=
	    QMessageBox::Yes)
		return;
	for (auto *p : previews)
		p->clearSelection();
	OBSSource keep = source;
	SceneModel::get().removeFromCurrent(keep);
}

void MainWindow::openProperties(obs_source_t *source)
{
	if (!source)
		return;
	PropertiesDialog d(source, this);
	d.exec();
	markDirty();
}

void MainWindow::openTransform(obs_source_t *source)
{
	if (!source)
		return;
	obs_sceneitem_t *item = SceneModel::get().findItem(activeLayout, source);
	if (!item)
		return;
	TransformDialog d(item, activeLayout, this);
	connect(&d, &TransformDialog::changed, this, &MainWindow::markDirty);
	d.exec();
}

void MainWindow::showSourceMenu(obs_source_t *source, const QPoint &pos)
{
	QMenu menu(this);
	if (source) {
		OBSSource keep = source;
		if (TimerService::isTimer(keep)) {
			menu.addAction(T("mb.timer.title") + QStringLiteral("…"), this, [this, keep]() {
				TimerDialog d(keep, this);
				d.exec();
				markDirty();
			});
		}
		menu.addAction(T("mb.properties"), this, [this, keep]() { openProperties(keep); });
		menu.addAction(T("mb.transform"), this, [this, keep]() { openTransform(keep); });
		const char *sid = obs_source_get_unversioned_id(keep);
		if (sid && (strcmp(sid, "dshow_input") == 0 || strcmp(sid, "v4l2_input") == 0)) {
			QMenu *bg = menu.addMenu(T("mb.bg.menu"));
			if (!SourceFactory::backgroundEffectsAvailable()) {
				bg->addAction(T("mb.bg.unavailable"))->setEnabled(false);
			} else {
				const BackgroundEffect now = SourceFactory::backgroundEffect(keep);
				const std::pair<BackgroundEffect, const char *> effects[] = {
					{BackgroundEffect::None, "mb.bg.none"},
					{BackgroundEffect::Blur, "mb.bg.blur"},
					{BackgroundEffect::Remove, "mb.bg.remove"},
				};
				for (const auto &e : effects) {
					QAction *a = bg->addAction(T(e.second));
					a->setCheckable(true);
					a->setChecked(now == e.first);
					const BackgroundEffect eff = e.first;
					connect(a, &QAction::triggered, this, [this, keep, eff]() {
						SourceFactory::setBackgroundEffect(keep, eff);
						markDirty();
					});
				}
				bg->addSeparator();
				bg->addAction(T("mb.bg.note"))->setEnabled(false);
			}
		}
		menu.addSeparator();
		const Layout l = activeLayout;
		auto place = [this, keep, l](Placement p) {
			if (obs_sceneitem_t *item = SceneModel::get().findItem(l, keep)) {
				obs_sceneitem_crop none = {0, 0, 0, 0};
				obs_sceneitem_set_crop(item, &none);
				SceneModel::get().placeItem(item, l, p);
				markDirty();
			}
		};
		menu.addAction(T("mb.source.fit"), this, [place]() { place(Placement::Fit); });
		menu.addAction(T("mb.source.fill"), this, [place]() { place(Placement::Cover); });
		menu.addAction(T("mb.source.center"), this, [place]() { place(Placement::Center); });
		menu.addSeparator();
		menu.addAction(T("mb.moveup"), this, [keep]() { SceneModel::get().moveItem(keep, 1); });
		menu.addAction(T("mb.movedown"), this, [keep]() { SceneModel::get().moveItem(keep, -1); });
		menu.addSeparator();
		menu.addAction(T("mb.remove"), this, [this, keep]() { removeSource(keep); });
	} else {
		menu.addAction(T("mb.source.add"), this, [this]() { addSource(int(SourceKind::Screen)); });
	}
	menu.exec(pos);
}

void MainWindow::markDirty()
{
	if (saveTimer)
		saveTimer->start();
}

/* ------------------------------------------------------------------------- */
/* Live and recording                                                        */

void MainWindow::onGoLive()
{
	StreamManager &sm = StreamManager::get();
	if (countdownTimer && countdownTimer->isActive()) {
		// Second click during the countdown cancels it.
		countdownTimer->stop();
		updateLiveUi();
		return;
	}
	if (sm.isLive()) {
		if (QMessageBox::question(this, T("mb.confirm.title"), T("mb.confirm.end")) == QMessageBox::Yes)
			sm.stopLive();
		return;
	}

	// Platforms whose key changes for each live: ask for today's key.
	QVector<Destination *> perLive;
	bool anyEnabled = false;
	for (const auto &d : sm.destinations()) {
		if (!d->enabled)
			continue;
		anyEnabled = true;
		if (StreamManager::keyChangesEachLive(d->platform))
			perLive.append(d.get());
	}
	if (!anyEnabled) {
		QMessageBox::information(this, T("mb.platforms"), T("mb.dest.none"));
		return;
	}
	if (!perLive.isEmpty()) {
		SessionKeysDialog d(perLive, this);
		if (d.exec() != QDialog::Accepted)
			return;
	}

	if (!AppSettings::countdown()) {
		startLiveNow();
		return;
	}
	if (!countdownTimer) {
		countdownTimer = new QTimer(this);
		countdownTimer->setInterval(1000);
		connect(countdownTimer, &QTimer::timeout, this, [this]() {
			if (--countdownValue <= 0) {
				countdownTimer->stop();
				startLiveNow();
			} else {
				liveBtn->setText(T("mb.countdown").arg(countdownValue));
			}
		});
	}
	countdownValue = 3;
	liveBtn->setText(T("mb.countdown").arg(countdownValue));
	countdownTimer->start();
}

void MainWindow::startLiveNow()
{
	liveBtn->setText(T("mb.starting"));
	liveBtn->setEnabled(false);
	QApplication::processEvents();
	QString err;
	const bool ok = StreamManager::get().startLive(&err);
	liveBtn->setEnabled(true);
	if (!ok)
		QMessageBox::warning(this, T("mb.error"), err);
	else if (!err.isEmpty())
		QMessageBox::warning(this, T("mb.warning"), err);
	updateLiveUi();
}

void MainWindow::onRecord()
{
	StreamManager &sm = StreamManager::get();
	if (sm.isRecording()) {
		sm.stopRecording();
		return;
	}
	QString err;
	if (!sm.startRecording(&err))
		QMessageBox::warning(this, T("mb.error"), err);
}

void MainWindow::onTest()
{
	StreamManager &sm = StreamManager::get();
	if (sm.isTesting()) {
		finishTest();
		return;
	}
	QString err;
	if (!sm.startTest(&err))
		QMessageBox::warning(this, T("mb.error"), err);
}

void MainWindow::finishTest()
{
	StreamManager &sm = StreamManager::get();
	if (!sm.isTesting())
		return;
	// Read the numbers before stopping, while the encoders still count.
	const SessionStats stats = HealthMonitor::get().session();
	sm.stopTest();
	showTestReport(stats);
}

void MainWindow::showTestReport(const SessionStats &s)
{
	StreamManager &sm = StreamManager::get();
	int level = 0; // 0 good, 1 warning, 2 bad
	auto mark = [&level](double value, double warn, double bad) {
		if (value > bad) {
			level = std::max(level, 2);
			return QStringLiteral("❌");
		}
		if (value > warn) {
			level = std::max(level, 1);
			return QStringLiteral("⚠️");
		}
		return QStringLiteral("✅");
	};

	QString html = QStringLiteral("<p><b>%1</b></p><table>").arg(T("mb.test.report.duration").arg(formatTime(s.seconds)));
	auto row = [&html](const QString &icon, const QString &what, const QString &value) {
		html += QStringLiteral("<tr><td>%1</td><td style='padding:2px 14px 2px 6px'>%2</td><td>%3</td></tr>")
				.arg(icon, what, value);
	};
	row(mark(s.renderLagPct, 1.0, 5.0), T("mb.health.render"), QStringLiteral("%1 %").arg(s.renderLagPct, 0, 'f', 1));
	for (int i = 0; i < kLayoutCount; ++i) {
		if (!s.encoded[i])
			continue;
		row(mark(s.encodeSkipPct[i], 1.0, 5.0),
		    T("mb.health.encode").arg(i == 0 ? QStringLiteral("16:9") : QStringLiteral("9:16")),
		    QStringLiteral("%1 %").arg(s.encodeSkipPct[i], 0, 'f', 1));
	}
	row(mark(s.cpuAvg, 80.0, 90.0), T("mb.health.cpu"),
	    T("mb.test.report.cpu").arg(s.cpuAvg, 0, 'f', 0).arg(s.cpuMax, 0, 'f', 0));

	const double need = sm.neededUploadMbps();
	const double have = CheckDialog::savedUploadMbps();
	if (have <= 0.0) {
		row(QStringLiteral("❔"), T("mb.test.report.upload"), T("mb.test.report.upload.unknown").arg(need, 0, 'f', 1));
	} else {
		const bool ok = need <= have;
		if (!ok)
			level = std::max(level, 1);
		row(ok ? QStringLiteral("✅") : QStringLiteral("⚠️"), T("mb.test.report.upload"),
		    T("mb.test.report.upload.value").arg(need, 0, 'f', 1).arg(have, 0, 'f', 1));
	}
	html += QStringLiteral("</table>");

	const char *verdict = level == 0 ? "mb.test.report.good" : level == 1 ? "mb.test.report.warn" : "mb.test.report.bad";
	html += QStringLiteral("<p><b>%1</b></p>").arg(T(verdict).toHtmlEscaped());
	if (s.seconds < 30)
		html += QStringLiteral("<p>%1</p>").arg(T("mb.test.report.short").toHtmlEscaped());
	html += QStringLiteral("<p style='color:#9aa0b4'>%1</p>").arg(T("mb.test.report.note").toHtmlEscaped());

	QMessageBox box(this);
	box.setWindowTitle(T("mb.test.report.title"));
	box.setTextFormat(Qt::RichText);
	box.setText(html);
	box.setIcon(level == 0 ? QMessageBox::Information : QMessageBox::Warning);
	QPushButton *check = nullptr;
	if (level > 0 || have <= 0.0)
		check = box.addButton(T("mb.check.open"), QMessageBox::ActionRole);
	box.addButton(QMessageBox::Ok);
	box.exec();
	if (check && box.clickedButton() == check) {
		CheckDialog d(this);
		d.exec();
	}
}

void MainWindow::offerFirstCheck()
{
	if (AppSettings::ini().value("check/done", false).toBool())
		return;
	AppSettings::ini().setValue("check/done", true);
	if (QMessageBox::question(this, T("mb.check.title"), T("mb.check.first")) == QMessageBox::Yes) {
		CheckDialog d(this);
		d.exec();
	}
}

void MainWindow::updateLiveUi()
{
	StreamManager &sm = StreamManager::get();
	const bool live = sm.isLive();
	liveBtn->setText(live ? QStringLiteral("■  ") + T("mb.endlive") : QStringLiteral("●  ") + T("mb.golive"));
	liveBtn->setProperty("live", live);
	liveBtn->style()->unpolish(liveBtn);
	liveBtn->style()->polish(liveBtn);

	const bool testing = sm.isTesting();
	liveBtn->setEnabled(!testing);
	liveBtn->setToolTip(testing ? T("mb.test.busy") : QString());
	testBtn->setText(testing ? QStringLiteral("■  ") + T("mb.test.stop") : QStringLiteral("🧪  ") + T("mb.test"));
	testBtn->setEnabled(!live);
	testBtn->setProperty("testing", testing);
	testBtn->style()->unpolish(testBtn);
	testBtn->style()->polish(testBtn);

	const bool rec = sm.isRecording();
	recBtn->setText(rec ? QStringLiteral("■  ") + T("mb.stoprecord") : QStringLiteral("⏺  ") + T("mb.record"));
	recBtn->setProperty("recording", rec);
	recBtn->style()->unpolish(recBtn);
	recBtn->style()->polish(recBtn);
	updateStatus();
}

void MainWindow::updateStatus()
{
	StreamManager &sm = StreamManager::get();
	QStringList times;
	if (sm.isLive())
		times << T("mb.live.time").arg(formatTime(sm.liveSeconds()));
	if (sm.isRecording())
		times << T("mb.rec.time").arg(formatTime(sm.recordSeconds()));
	if (sm.isTesting()) {
		times << T("mb.test.time").arg(formatTime(sm.testSeconds()));
		if (sm.testSeconds() >= 60)
			QTimer::singleShot(0, this, &MainWindow::finishTest); // a one-minute test is enough
	}
	liveTime->setText(times.join(QStringLiteral("   ")));

	if (cpuInfo)
		cpuLabel->setText(T("mb.status.cpu").arg(os_cpu_usage_info_query(cpuInfo), 0, 'f', 1));
	fpsLabel->setText(T("mb.status.fps").arg(obs_get_active_fps(), 0, 'f', 0));
	int dropped = 0;
	for (const auto &d : sm.destinations())
		dropped += d->dropped;
	droppedLabel->setText(T("mb.status.dropped").arg(dropped));
	encoderLabel->setText(sm.encodersBusy() ? sm.activeEncoderName() : QString());
}

/* ------------------------------------------------------------------------- */
/* Settings / import / export                                                */

void MainWindow::openSettings()
{
	SettingsDialog d(this);
	if (d.exec() != QDialog::Accepted)
		return;
	if (d.languageChanged()) {
		if (QMessageBox::question(this, T("mb.settings"), T("mb.set.language.restart")) == QMessageBox::Yes) {
			restart = true;
			close();
		}
	}
	StreamManager::get().changed(QString());
}

void MainWindow::exportSetup()
{
	QString file = QFileDialog::getSaveFileName(this, QString(), QStringLiteral("MultiBroadcast-setup.json"),
						    QStringLiteral("JSON (*.json)"));
	if (file.isEmpty())
		return;
	if (!SceneModel::get().exportTo(file))
		QMessageBox::warning(this, T("mb.error"), T("mb.err.generic"));
}

void MainWindow::importSetup()
{
	if (StreamManager::get().isLive() || StreamManager::get().isRecording())
		return;
	QString file = QFileDialog::getOpenFileName(this, QString(), QString(), QStringLiteral("JSON (*.json)"));
	if (file.isEmpty())
		return;
	for (auto *p : previews)
		p->clearSelection();
	if (!SceneModel::get().importFrom(file))
		QMessageBox::warning(this, T("mb.error"), T("mb.err.generic"));
	mixer->rebuild();
}

void MainWindow::closeEvent(QCloseEvent *e)
{
	StreamManager &sm = StreamManager::get();
	if ((sm.isLive() || sm.isRecording()) &&
	    QMessageBox::question(this, T("mb.confirm.title"), T("mb.confirm.end")) != QMessageBox::Yes) {
		restart = false;
		e->ignore();
		return;
	}
	sm.stopTest();
	SceneModel::get().save();
	e->accept();
}
