// SPDX-License-Identifier: GPL-2.0-or-later
#include "Soundboard.hpp"
#include "AppSettings.hpp"
#include "Lang.hpp"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {
// Output channels 1 and 3 hold the desktop and mic; the pads use 20 to 31.
constexpr uint32_t kFirstChannel = 20;

QString key(int pad, const char *what)
{
	return QStringLiteral("soundboard/%1_%2").arg(pad).arg(QLatin1String(what));
}

void mediaEnded(void *param, calldata_t *)
{
	auto *sb = static_cast<Soundboard *>(param);
	QMetaObject::invokeMethod(sb, [sb]() { emit sb->changed(); }, Qt::QueuedConnection);
}
} // namespace

Soundboard &Soundboard::get()
{
	static Soundboard s;
	return s;
}

QString Soundboard::name(int pad) const
{
	QString n = AppSettings::ini().value(key(pad, "name")).toString();
	if (n.isEmpty() && !file(pad).isEmpty())
		n = QFileInfo(file(pad)).completeBaseName();
	return n;
}

QString Soundboard::file(int pad) const
{
	return AppSettings::ini().value(key(pad, "file")).toString();
}

int Soundboard::padVolumeDb(int pad) const
{
	return AppSettings::ini().value(key(pad, "db"), 0).toInt();
}

void Soundboard::setPad(int pad, const QString &n, const QString &f, int db)
{
	if (pad < 0 || pad >= kPads)
		return;
	const bool fileChanged = f != file(pad);
	AppSettings::ini().setValue(key(pad, "name"), n.trimmed());
	AppSettings::ini().setValue(key(pad, "file"), f.trimmed());
	AppSettings::ini().setValue(key(pad, "db"), db);
	if (running) {
		if (fileChanged)
			rebuild(pad);
		else
			applyVolume(pad);
	}
	emit changed();
}

void Soundboard::start()
{
	running = true;
	master = AppSettings::ini().value("soundboard/master_db", 0.0).toDouble();
	isMuted = false;
	for (int i = 0; i < kPads; ++i)
		rebuild(i);
}

void Soundboard::stop()
{
	running = false;
	for (int i = 0; i < kPads; ++i) {
		obs_set_output_source(kFirstChannel + uint32_t(i), nullptr);
		if (sources[i]) {
			signal_handler_disconnect(obs_source_get_signal_handler(sources[i]), "media_ended", mediaEnded, this);
			sources[i] = nullptr;
		}
	}
}

void Soundboard::rebuild(int pad)
{
	const uint32_t channel = kFirstChannel + uint32_t(pad);
	obs_set_output_source(channel, nullptr);
	if (sources[pad]) {
		signal_handler_disconnect(obs_source_get_signal_handler(sources[pad]), "media_ended", mediaEnded, this);
		sources[pad] = nullptr;
	}
	const QString f = file(pad);
	if (f.isEmpty() || !QFileInfo::exists(f))
		return;
	OBSDataAutoRelease s = obs_data_create();
	obs_data_set_string(s, "local_file", f.toUtf8().constData());
	obs_data_set_bool(s, "is_local_file", true);
	obs_data_set_bool(s, "looping", false);
	obs_data_set_bool(s, "restart_on_activate", false);
	obs_data_set_bool(s, "close_when_inactive", false);
	obs_data_set_bool(s, "hw_decode", false);
	const QString srcName = QStringLiteral("MB Sound %1").arg(pad + 1);
	OBSSourceAutoRelease src = obs_source_create_private("ffmpeg_source", srcName.toUtf8().constData(), s);
	if (!src)
		return;
	sources[pad] = src.Get();
	obs_source_set_monitoring_enabled(src, true); // you hear it too (and it still goes to the live)
	signal_handler_connect(obs_source_get_signal_handler(src), "media_ended", mediaEnded, this);
	applyVolume(pad);
	obs_set_output_source(channel, src);
	// Loaded but silent until a pad is pressed.
	obs_source_media_stop(src);
}

void Soundboard::applyVolume(int pad)
{
	if (!sources[pad])
		return;
	const double db = master + padVolumeDb(pad);
	obs_source_set_volume(sources[pad], isMuted ? 0.0f : obs_db_to_mul(float(db)));
}

void Soundboard::play(int pad)
{
	if (pad < 0 || pad >= kPads || !sources[pad])
		return;
	obs_source_media_restart(sources[pad]);
	emit changed();
}

void Soundboard::stopAll()
{
	for (const OBSSource &s : sources)
		if (s)
			obs_source_media_stop(s);
	emit changed();
}

bool Soundboard::isPlaying(int pad) const
{
	return pad >= 0 && pad < kPads && sources[pad] &&
	       obs_source_media_get_state(sources[pad]) == OBS_MEDIA_STATE_PLAYING;
}

void Soundboard::setMasterDb(double db)
{
	master = db;
	AppSettings::ini().setValue("soundboard/master_db", db);
	for (int i = 0; i < kPads; ++i)
		applyVolume(i);
	emit changed();
}

void Soundboard::setMuted(bool on)
{
	isMuted = on;
	for (int i = 0; i < kPads; ++i)
		applyVolume(i);
	emit changed();
}

/* ------------------------------------------------------------------------- */

SoundboardDialog::SoundboardDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.sb.title"));
	resize(760, 620);
	auto *v = new QVBoxLayout(this);
	auto *help = new QLabel(T("mb.sb.help"), this);
	help->setWordWrap(true);
	v->addWidget(help);

	auto *scroll = new QScrollArea(this);
	scroll->setWidgetResizable(true);
	auto *inner = new QWidget(scroll);
	auto *g = new QGridLayout(inner);
	g->addWidget(new QLabel(T("mb.sb.name"), inner), 0, 1);
	g->addWidget(new QLabel(T("mb.sb.file"), inner), 0, 2);
	g->addWidget(new QLabel(T("mb.sb.volume"), inner), 0, 4);
	Soundboard &sb = Soundboard::get();
	for (int i = 0; i < Soundboard::kPads; ++i) {
		const int row = i + 1;
		g->addWidget(new QLabel(QString::number(i + 1), inner), row, 0);
		names[i] = new QLineEdit(AppSettings::ini().value(QStringLiteral("soundboard/%1_name").arg(i)).toString(), inner);
		names[i]->setPlaceholderText(T("mb.sb.name.ph"));
		files[i] = new QLineEdit(sb.file(i), inner);
		files[i]->setReadOnly(true);
		auto *browse = new QPushButton(T("mb.browse"), inner);
		QLineEdit *fileEdit = files[i];
		connect(browse, &QPushButton::clicked, this, [this, fileEdit]() {
			const QString f = QFileDialog::getOpenFileName(this, T("mb.sb.file"), QString(),
								       T("mb.sb.filter") + QStringLiteral(" (*.mp3 *.wav *.ogg *.m4a *.flac *.aac)"));
			if (!f.isEmpty())
				fileEdit->setText(f);
		});
		auto *clear = new QPushButton(QStringLiteral("✕"), inner);
		clear->setFixedWidth(32);
		connect(clear, &QPushButton::clicked, fileEdit, &QLineEdit::clear);
		volumes[i] = new QSpinBox(inner);
		volumes[i]->setRange(-30, 10);
		volumes[i]->setSuffix(QStringLiteral(" dB"));
		volumes[i]->setValue(sb.padVolumeDb(i));
		auto *test = new QPushButton(QStringLiteral("▶"), inner);
		test->setFixedWidth(36);
		test->setToolTip(T("mb.sb.test"));
		const int pad = i;
		connect(test, &QPushButton::clicked, this, [this, pad]() {
			Soundboard::get().setPad(pad, names[pad]->text(), files[pad]->text(), volumes[pad]->value());
			Soundboard::get().play(pad);
		});
		auto *fileRow = new QHBoxLayout();
		fileRow->addWidget(files[i], 1);
		fileRow->addWidget(browse);
		fileRow->addWidget(clear);
		g->addWidget(names[i], row, 1);
		g->addLayout(fileRow, row, 2, 1, 2);
		g->addWidget(volumes[i], row, 4);
		g->addWidget(test, row, 5);
	}
	g->setColumnStretch(2, 1);
	scroll->setWidget(inner);
	v->addWidget(scroll, 1);

	auto *bb = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(bb, &QDialogButtonBox::accepted, this, [this]() {
		for (int i = 0; i < Soundboard::kPads; ++i)
			Soundboard::get().setPad(i, names[i]->text(), files[i]->text(), volumes[i]->value());
		AppSettings::ini().sync();
		accept();
	});
	connect(bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(bb);
}
