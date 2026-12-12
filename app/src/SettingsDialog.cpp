// SPDX-License-Identifier: GPL-2.0-or-later
#include "SettingsDialog.hpp"
#include "AppSettings.hpp"
#include "CheckDialog.hpp"
#include "Ducking.hpp"
#include "Engine.hpp"
#include "Hotkeys.hpp"
#include "Updates.hpp"
#include "Lang.hpp"
#include "SceneModel.hpp"
#include "StreamManager.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>

SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.settings"));
	setMinimumWidth(620);

	auto *tabs = new QTabWidget(this);

	// General
	auto *general = new QWidget(tabs);
	auto *gf = new QFormLayout(general);
	language = new QComboBox(general);
	language->addItem(QStringLiteral("English"), QStringLiteral("en"));
	language->addItem(QStringLiteral("Français"), QStringLiteral("fr"));
	gf->addRow(T("mb.set.language"), language);
	countdown = new QCheckBox(T("mb.set.confirmlive"), general);
	gf->addRow(QString(), countdown);
	transition = new QComboBox(general);
	transition->addItem(T("mb.transition.fade"), QStringLiteral("fade_transition"));
	transition->addItem(T("mb.transition.slide"), QStringLiteral("slide_transition"));
	transition->addItem(T("mb.transition.cut"), QStringLiteral("cut_transition"));
	gf->addRow(T("mb.transition"), transition);
	transitionMs = new QSpinBox(general);
	transitionMs->setRange(50, 5000);
	transitionMs->setSingleStep(50);
	transitionMs->setSuffix(QStringLiteral(" ms"));
	gf->addRow(QString(), transitionMs);
	duckDb = new QSpinBox(general);
	duckDb->setRange(3, 40);
	duckDb->setSuffix(QStringLiteral(" dB"));
	duckDb->setToolTip(T("mb.audio.duck.tip"));
	gf->addRow(T("mb.set.duckdb"), duckDb);
	updateCheck = new QCheckBox(T("mb.update.setting"), general);
	gf->addRow(QString(), updateCheck);
	tabs->addTab(general, T("mb.set.general"));

	// Hotkeys
	auto *keys = new QWidget(tabs);
	auto *kf = new QFormLayout(keys);
	auto *kHelp = new QLabel(T("mb.hotkey.help"), keys);
	kHelp->setWordWrap(true);
	kHelp->setObjectName(QStringLiteral("hint"));
	kf->addRow(kHelp);
	for (const QString &a : Hotkeys::actions()) {
		auto *row = new QWidget(keys);
		auto *rh = new QHBoxLayout(row);
		rh->setContentsMargins(0, 0, 0, 0);
		auto *edit = new QKeySequenceEdit(Hotkeys::keyFor(a), row);
		auto *clear = new QPushButton(T("mb.hotkey.clear"), row);
		connect(clear, &QPushButton::clicked, edit, &QKeySequenceEdit::clear);
		rh->addWidget(edit, 1);
		rh->addWidget(clear);
		kf->addRow(Hotkeys::actionLabel(a), row);
		hotkeyEdits.insert(a, edit);
	}
	tabs->addTab(keys, T("mb.hotkey.tab"));

	// Video
	auto *video = new QWidget(tabs);
	auto *vf = new QFormLayout(video);
	hRes = new QComboBox(video);
	hRes->addItem(QStringLiteral("1920 × 1080 (Full HD)"), QStringLiteral("1920x1080"));
	hRes->addItem(QStringLiteral("1280 × 720 (HD)"), QStringLiteral("1280x720"));
	vRes = new QComboBox(video);
	vRes->addItem(QStringLiteral("1080 × 1920 (Full HD)"), QStringLiteral("1080x1920"));
	vRes->addItem(QStringLiteral("720 × 1280 (HD)"), QStringLiteral("720x1280"));
	fps = new QComboBox(video);
	fps->addItem(QStringLiteral("30"), 30);
	fps->addItem(QStringLiteral("60"), 60);
	vf->addRow(T("mb.set.hres"), hRes);
	vf->addRow(T("mb.set.vres"), vRes);
	vf->addRow(T("mb.set.fps"), fps);
	tabs->addTab(video, T("mb.set.video"));

	// Streaming
	auto *stream = new QWidget(tabs);
	auto *sf = new QFormLayout(stream);
	encoder = new QComboBox(stream);
	encoder->addItem(T("mb.set.encoder.auto"), QStringLiteral("auto"));
	for (const auto &e : Engine::get().availableVideoEncoders())
		encoder->addItem(e.second, e.first);
	auto mkRate = [stream](int min, int max) {
		auto *s = new QSpinBox(stream);
		s->setRange(min, max);
		s->setSingleStep(250);
		return s;
	};
	hBitrate = mkRate(500, 20000);
	vBitrate = mkRate(500, 20000);
	aBitrate = mkRate(64, 320);
	aBitrate->setSingleStep(32);
	sf->addRow(T("mb.set.encoder"), encoder);
	sf->addRow(T("mb.set.hbitrate"), hBitrate);
	sf->addRow(T("mb.set.vbitrate"), vBitrate);
	sf->addRow(T("mb.set.abitrate"), aBitrate);
	uploadHint = new QLabel(stream);
	uploadHint->setWordWrap(true);
	uploadHint->setObjectName(QStringLiteral("hint"));
	sf->addRow(QString(), uploadHint);
	auto *checkBtn = new QPushButton(T("mb.check.open"), stream);
	connect(checkBtn, &QPushButton::clicked, this, [this]() {
		CheckDialog d(this);
		if (d.exec() == QDialog::Accepted)
			load(); // show the values that were just applied
	});
	sf->addRow(QString(), checkBtn);
	tabs->addTab(stream, T("mb.set.stream"));
	for (QSpinBox *s : {hBitrate, vBitrate, aBitrate})
		connect(s, &QSpinBox::valueChanged, this, &SettingsDialog::updateUploadHint);

	// Recording
	auto *rec = new QWidget(tabs);
	auto *rf = new QFormLayout(rec);
	recFolder = new QLineEdit(rec);
	auto *browse = new QPushButton(T("mb.set.browse"), rec);
	connect(browse, &QPushButton::clicked, this, [this]() {
		QString dir = QFileDialog::getExistingDirectory(this, T("mb.set.recfolder"), recFolder->text());
		if (!dir.isEmpty())
			recFolder->setText(dir);
	});
	auto *folderRow = new QWidget(rec);
	auto *fh = new QHBoxLayout(folderRow);
	fh->setContentsMargins(0, 0, 0, 0);
	fh->addWidget(recFolder, 1);
	fh->addWidget(browse);
	recFormat = new QComboBox(rec);
	recFormat->addItem(T("mb.set.recformat.mkv"), QStringLiteral("mkv"));
	recFormat->addItem(T("mb.set.recformat.mp4"), QStringLiteral("mp4"));
	recLayouts = new QComboBox(rec);
	recLayouts->addItem(T("mb.set.rec.h"), QStringLiteral("h"));
	recLayouts->addItem(T("mb.set.rec.v"), QStringLiteral("v"));
	recLayouts->addItem(T("mb.set.rec.both"), QStringLiteral("both"));
	rf->addRow(T("mb.set.recfolder"), folderRow);
	rf->addRow(T("mb.set.recformat"), recFormat);
	rf->addRow(T("mb.set.reclayouts"), recLayouts);
	tabs->addTab(rec, T("mb.set.recording"));

	auto *buttons = new QDialogButtonBox(this);
	buttons->addButton(QDialogButtonBox::Save)->setText(T("mb.save"));
	buttons->addButton(QDialogButtonBox::Cancel)->setText(T("mb.cancel"));
	connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
		save();
		accept();
	});
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto *v = new QVBoxLayout(this);
	v->addWidget(tabs);
	v->addWidget(buttons);
	load();
}

static void selectData(QComboBox *box, const QVariant &value)
{
	const int i = box->findData(value);
	box->setCurrentIndex(i >= 0 ? i : 0);
}

void SettingsDialog::load()
{
	QSettings &s = AppSettings::ini();
	selectData(language, Lang::language());
	countdown->setChecked(AppSettings::countdown());
	selectData(transition, Engine::get().transitionType());
	transitionMs->setValue(Engine::get().transitionDuration());
	duckDb->setValue(Ducker::get().amountDb());
	updateCheck->setChecked(UpdateChecker::enabled());
	selectData(hRes, s.value("video/hres", "1920x1080").toString());
	selectData(vRes, s.value("video/vres", "1080x1920").toString());
	selectData(fps, AppSettings::fps());
	selectData(encoder, AppSettings::encoder());
	hBitrate->setValue(AppSettings::hBitrate());
	vBitrate->setValue(AppSettings::vBitrate());
	aBitrate->setValue(AppSettings::audioBitrate());
	recFolder->setText(AppSettings::recFolder());
	selectData(recFormat, AppSettings::recFormat());
	selectData(recLayouts, AppSettings::recLayouts());
	updateUploadHint();
}

void SettingsDialog::updateUploadHint()
{
	double kbps = 0;
	for (const auto &d : StreamManager::get().destinations()) {
		if (!d->enabled)
			continue;
		kbps += (d->layout == Layout::Vertical ? vBitrate->value() : hBitrate->value()) + aBitrate->value();
	}
	uploadHint->setText(T("mb.set.upload.need").arg(kbps * 1.3 / 1000.0, 0, 'f', 1));
}

void SettingsDialog::save()
{
	QSettings &s = AppSettings::ini();
	const QString newLang = language->currentData().toString();
	langChanged = newLang != Lang::language();
	AppSettings::setLanguage(newLang);
	s.setValue("general/countdown", countdown->isChecked());
	Ducker::get().setAmountDb(duckDb->value());

	Engine &e = Engine::get();
	const QString tr = transition->currentData().toString();
	e.setTransitionDuration(transitionMs->value());
	s.setValue("scenes/transition_ms", transitionMs->value());
	if (tr != e.transitionType())
		e.setTransitionType(tr);

	s.setValue("video/hres", hRes->currentData().toString());
	s.setValue("video/vres", vRes->currentData().toString());
	s.setValue("video/fps", fps->currentData().toInt());
	s.setValue("output/encoder", encoder->currentData().toString());
	s.setValue("output/hbitrate", hBitrate->value());
	s.setValue("output/vbitrate", vBitrate->value());
	s.setValue("output/abitrate", aBitrate->value());
	s.setValue("record/folder", recFolder->text());
	s.setValue("record/format", recFormat->currentData().toString());
	s.setValue("record/layouts", recLayouts->currentData().toString());
	s.setValue("update/check", updateCheck->isChecked());
	for (auto it = hotkeyEdits.begin(); it != hotkeyEdits.end(); ++it)
		Hotkeys::setKeyFor(it.key(), it.value()->keySequence());
	s.sync();
	const QStringList taken = Hotkeys::get().reload();
	if (!taken.isEmpty()) {
		QStringList names;
		for (const QString &a : taken)
			names << Hotkeys::actionLabel(a);
		QMessageBox::warning(this, T("mb.hotkey.tab"), T("mb.hotkey.taken").arg(names.join(QStringLiteral(", "))));
	}

	applyVideoSettings(this);
}

bool applyVideoSettings(QWidget *parent, bool quiet)
{
	Engine &e = Engine::get();
	obs_video_info ovi = {};
	const bool haveVideo = obs_get_video_info(&ovi);
	const bool changed = !haveVideo || e.canvasSize(Layout::Horizontal) != AppSettings::hResolution() ||
			     e.canvasSize(Layout::Vertical) != AppSettings::vResolution() ||
			     int(ovi.fps_num / std::max(1u, ovi.fps_den)) != AppSettings::fps();
	if (!changed)
		return true;

	StreamManager &sm = StreamManager::get();
	if (sm.isLive() || sm.isRecording() || sm.isTesting() || sm.encodersBusy()) {
		if (!quiet)
			QMessageBox::information(parent, T("mb.settings"), T("mb.set.applylive"));
		return true;
	}
	QString err;
	const QSize oldSizes[2] = {e.canvasSize(Layout::Horizontal), e.canvasSize(Layout::Vertical)};
	sm.releaseEncoders();
	if (!e.resetVideo(&err)) {
		blog(LOG_WARNING, "[MultiBroadcast] Video reset failed: %s", err.toUtf8().constData());
		if (!quiet)
			QMessageBox::warning(parent, T("mb.error"), T("mb.set.reseterr").arg(err));
		return false;
	}
	blog(LOG_INFO, "[MultiBroadcast] Video settings applied");
	SceneModel::get().rescale(Layout::Horizontal, oldSizes[0], e.canvasSize(Layout::Horizontal));
	SceneModel::get().rescale(Layout::Vertical, oldSizes[1], e.canvasSize(Layout::Vertical));
	return true;
}
