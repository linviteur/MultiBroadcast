// SPDX-License-Identifier: GPL-2.0-or-later
#include "Panels.hpp"
#include "Ducking.hpp"
#include "Health.hpp"
#include "Dialogs.hpp"
#include "Engine.hpp"
#include "Lang.hpp"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include <cmath>

/* ------------------------------------------------------------------------- */
/* VolumeMeter                                                               */

VolumeMeter::VolumeMeter(obs_source_t *source, QWidget *parent) : QWidget(parent)
{
	setMinimumHeight(8);
	setMaximumHeight(10);
	meter = obs_volmeter_create(OBS_FADER_LOG);
	obs_volmeter_attach_source(meter, source);
	obs_volmeter_add_callback(meter, levelCallback, this);

	auto *timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, [this]() {
		const float target = peakDb.load();
		// Fall slowly, rise instantly: easier to read.
		shownDb = target > shownDb ? target : std::max(target, shownDb - 1.5f);
		update();
	});
	timer->start(33);
}

VolumeMeter::~VolumeMeter()
{
	obs_volmeter_remove_callback(meter, levelCallback, this);
	obs_volmeter_detach_source(meter);
	obs_volmeter_destroy(meter);
}

void VolumeMeter::levelCallback(void *param, const float[MAX_AUDIO_CHANNELS], const float peak[MAX_AUDIO_CHANNELS],
				const float[MAX_AUDIO_CHANNELS])
{
	auto *self = static_cast<VolumeMeter *>(param);
	float best = -100.0f;
	for (int i = 0; i < 2; ++i)
		if (std::isfinite(peak[i]))
			best = std::max(best, peak[i]);
	self->peakDb = best;
}

void VolumeMeter::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing);
	const QRectF r = rect();
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0x2a, 0x2d, 0x36));
	p.drawRoundedRect(r, 3, 3);

	const float minDb = -60.0f;
	const float frac = std::clamp((shownDb - minDb) / -minDb, 0.0f, 1.0f);
	if (frac <= 0.0f)
		return;
	QLinearGradient g(r.topLeft(), r.topRight());
	g.setColorAt(0.0, QColor(0x2e, 0xcc, 0x71));
	g.setColorAt(0.75, QColor(0x2e, 0xcc, 0x71));
	g.setColorAt(0.85, QColor(0xf1, 0xc4, 0x0f));
	g.setColorAt(1.0, QColor(0xe7, 0x4c, 0x3c));
	p.setBrush(g);
	QRectF filled = r;
	filled.setWidth(r.width() * frac);
	p.drawRoundedRect(filled, 3, 3);
}

/* ------------------------------------------------------------------------- */
/* AudioRow                                                                  */

AudioRow::AudioRow(obs_source_t *src, const QString &title, bool isMic, QWidget *parent)
	: QFrame(parent),
	  source(src)
{
	setObjectName(QStringLiteral("audioRow"));
	auto *v = new QVBoxLayout(this);
	v->setContentsMargins(10, 6, 10, 6);
	v->setSpacing(4);

	auto *top = new QHBoxLayout();
	auto *label = new QLabel(title, this);
	label->setObjectName(QStringLiteral("audioTitle"));
	top->addWidget(label);
	top->addStretch();

	if (isMic) {
		auto *noise = new QCheckBox(T("mb.audio.noise"), this);
		noise->setChecked(Engine::get().noiseSuppression());
		connect(noise, &QCheckBox::toggled, this, [](bool on) { Engine::get().setNoiseSuppression(on); });
		top->addWidget(noise);
	} else {
		auto *duck = new QCheckBox(T("mb.audio.duck"), this);
		duck->setToolTip(T("mb.audio.duck.tip"));
		duck->setChecked(Ducker::get().enabled());
		connect(duck, &QCheckBox::toggled, this, [](bool on) { Ducker::get().setEnabled(on); });
		top->addWidget(duck);
	}

	auto *device = new QPushButton(QStringLiteral("⚙"), this);
	device->setObjectName(QStringLiteral("iconButton"));
	device->setToolTip(T("mb.audio.device"));
	connect(device, &QPushButton::clicked, this, [this]() {
		PropertiesDialog d(source, window());
		d.exec();
	});
	top->addWidget(device);

	muteBtn = new QPushButton(this);
	muteBtn->setObjectName(QStringLiteral("iconButton"));
	muteBtn->setCheckable(true);
	connect(muteBtn, &QPushButton::clicked, this, [this](bool checked) {
		obs_source_set_muted(source, checked);
		updateMute();
	});
	top->addWidget(muteBtn);
	v->addLayout(top);

	v->addWidget(new VolumeMeter(source, this));

	slider = new QSlider(Qt::Horizontal, this);
	slider->setRange(0, 1000);
	fader = obs_fader_create(OBS_FADER_LOG);
	obs_fader_attach_source(fader, source);
	slider->setValue(int(obs_fader_get_deflection(fader) * 1000.0f));
	connect(slider, &QSlider::valueChanged, this,
		[this](int value) { obs_fader_set_deflection(fader, float(value) / 1000.0f); });
	v->addWidget(slider);

	muteSignal.Connect(obs_source_get_signal_handler(source), "mute",
			   [](void *p, calldata_t *) {
				   QMetaObject::invokeMethod(static_cast<AudioRow *>(p), [p]() {
					   static_cast<AudioRow *>(p)->updateMute();
				   });
			   },
			   this);
	updateMute();
}

AudioRow::~AudioRow()
{
	muteSignal.Disconnect();
	obs_fader_detach_source(fader);
	obs_fader_destroy(fader);
}

void AudioRow::updateMute()
{
	const bool muted = obs_source_muted(source);
	muteBtn->setChecked(muted);
	muteBtn->setText(muted ? QStringLiteral("🔇") : QStringLiteral("🔊"));
	muteBtn->setToolTip(muted ? T("mb.audio.unmute") : T("mb.audio.mute"));
	slider->setEnabled(!muted);
}

/* ------------------------------------------------------------------------- */
/* AudioMixer                                                                */

AudioMixer::AudioMixer(QWidget *parent) : QWidget(parent)
{
	rows = new QVBoxLayout(this);
	rows->setContentsMargins(0, 0, 0, 0);
	rows->setSpacing(6);
	rebuild();
}

void AudioMixer::rebuild()
{
	while (QLayoutItem *it = rows->takeAt(0)) {
		if (QWidget *w = it->widget()) {
			w->hide();
			w->deleteLater();
		}
		delete it;
	}
	Engine &e = Engine::get();
	if (e.micAudio())
		rows->addWidget(new AudioRow(e.micAudio(), T("mb.audio.mic"), true, this));
	if (e.desktopAudio())
		rows->addWidget(new AudioRow(e.desktopAudio(), T("mb.audio.desktop"), false, this));
	rows->addStretch();
}

/* ------------------------------------------------------------------------- */
/* DestinationCard                                                           */

namespace {
QString badgeStyle(Platform p)
{
	switch (p) {
	case Platform::YouTube:
	case Platform::YouTubeVertical:
		return QStringLiteral("background:#ff0033;color:white;");
	case Platform::TikTok:
		return QStringLiteral("background:#111;color:#25f4ee;border:1px solid #fe2c55;");
	case Platform::Instagram:
		return QStringLiteral("background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #feda75,stop:0.5 #d62976,"
				      "stop:1 #4f5bd5);color:white;");
	case Platform::Custom:
		return QStringLiteral("background:#555b6e;color:white;");
	}
	return QString();
}

QString badgeText(Platform p)
{
	switch (p) {
	case Platform::YouTube:
	case Platform::YouTubeVertical:
		return QStringLiteral("YT");
	case Platform::TikTok:
		return QStringLiteral("TT");
	case Platform::Instagram:
		return QStringLiteral("IG");
	case Platform::Custom:
		return QStringLiteral("RTMP");
	}
	return QString();
}

QString stateColor(DestState s)
{
	switch (s) {
	case DestState::Live:
		return QStringLiteral("#ff3b5c");
	case DestState::Connecting:
	case DestState::Reconnecting:
		return QStringLiteral("#f1c40f");
	case DestState::Error:
		return QStringLiteral("#e74c3c");
	case DestState::Ready:
		return QStringLiteral("#2ecc71");
	case DestState::NoKey:
		return QStringLiteral("#e67e22");
	case DestState::Off:
		break;
	}
	return QStringLiteral("#6b7080");
}
} // namespace

DestinationCard::DestinationCard(const QString &id, QWidget *parent) : QFrame(parent), destId(id)
{
	setObjectName(QStringLiteral("destCard"));
	auto *v = new QVBoxLayout(this);
	v->setContentsMargins(10, 8, 10, 8);
	v->setSpacing(4);

	auto *top = new QHBoxLayout();
	enabled = new QCheckBox(this);
	enabled->setObjectName(QStringLiteral("switch"));
	connect(enabled, &QCheckBox::toggled, this,
		[this](bool on) { StreamManager::get().setEnabled(destId, on); });
	badge = new QLabel(this);
	badge->setObjectName(QStringLiteral("badge"));
	badge->setAlignment(Qt::AlignCenter);
	name = new QLabel(this);
	name->setObjectName(QStringLiteral("destName"));
	editBtn = new QPushButton(QStringLiteral("⚙"), this);
	editBtn->setObjectName(QStringLiteral("iconButton"));
	editBtn->setToolTip(T("mb.edit"));
	connect(editBtn, &QPushButton::clicked, this, [this]() {
		Destination *d = StreamManager::get().find(destId);
		if (!d)
			return;
		DestinationDialog dlg(d, window());
		const int r = dlg.exec();
		if (r == 2) {
			if (QMessageBox::question(window(), T("mb.confirm.title"),
						  T("mb.dest.remove.confirm").arg(d->name)) == QMessageBox::Yes)
				StreamManager::get().remove(destId);
		}
	});
	top->addWidget(enabled);
	top->addWidget(badge);
	top->addWidget(name, 1);
	top->addWidget(editBtn);
	v->addLayout(top);

	auto *bottom = new QHBoxLayout();
	layoutLabel = new QLabel(this);
	layoutLabel->setObjectName(QStringLiteral("layoutTag"));
	dot = new QLabel(QStringLiteral("●"), this);
	status = new QLabel(this);
	status->setObjectName(QStringLiteral("destStatus"));
	reconnectBtn = new QPushButton(T("mb.dest.reconnect"), this);
	reconnectBtn->setObjectName(QStringLiteral("smallButton"));
	connect(reconnectBtn, &QPushButton::clicked, this, [this]() { StreamManager::get().reconnect(destId); });
	bottom->addWidget(layoutLabel);
	bottom->addSpacing(6);
	bottom->addWidget(dot);
	bottom->addWidget(status, 1);
	bottom->addWidget(reconnectBtn);
	v->addLayout(bottom);

	error = new QLabel(this);
	error->setObjectName(QStringLiteral("destError"));
	error->setWordWrap(true);
	v->addWidget(error);

	refresh();
}

void DestinationCard::refresh()
{
	Destination *d = StreamManager::get().find(destId);
	if (!d)
		return;
	const QSignalBlocker block(enabled);
	enabled->setChecked(d->enabled);
	badge->setText(badgeText(d->platform));
	badge->setStyleSheet(badgeStyle(d->platform));
	name->setText(d->name);
	layoutLabel->setText(d->layout == Layout::Vertical ? QStringLiteral("9:16") : QStringLiteral("16:9"));
	dot->setStyleSheet(QStringLiteral("color:%1;").arg(stateColor(d->state)));
	QString s = StreamManager::stateText(d->state);
	if (d->state == DestState::Live && d->kbps > 0)
		s += QStringLiteral(" · ") + T("mb.dest.bitrate").arg(d->kbps);
	if (d->state == DestState::Live) {
		const HealthLevel h = HealthMonitor::get().destinations().value(d->id).level;
		if (h == HealthLevel::Warning || h == HealthLevel::Bad)
			s += QStringLiteral(" · ⚠ ") + T("mb.health.unstable");
	}
	status->setText(s);
	error->setText(d->state == DestState::Error ? d->error : QString());
	error->setVisible(d->state == DestState::Error && !d->error.isEmpty());
	reconnectBtn->setVisible(StreamManager::get().isLive() && d->state == DestState::Error);
	setProperty("live", d->state == DestState::Live);
	style()->unpolish(this);
	style()->polish(this);
}

/* ------------------------------------------------------------------------- */
/* DestinationsPanel                                                         */

DestinationsPanel::DestinationsPanel(QWidget *parent) : QWidget(parent)
{
	auto *v = new QVBoxLayout(this);
	v->setContentsMargins(0, 0, 0, 0);
	v->setSpacing(8);

	cards = new QVBoxLayout();
	cards->setSpacing(8);
	v->addLayout(cards);

	auto *add = new QPushButton(T("mb.dest.add"), this);
	add->setObjectName(QStringLiteral("addButton"));
	connect(add, &QPushButton::clicked, this, [this]() {
		Destination *d = StreamManager::get().add(Platform::Custom);
		DestinationDialog dlg(d, window());
		const int r = dlg.exec();
		if (r != QDialog::Accepted)
			StreamManager::get().remove(d->id);
	});
	v->addWidget(add);

	uploadLabel = new QLabel(this);
	uploadLabel->setObjectName(QStringLiteral("hint"));
	uploadLabel->setWordWrap(true);
	v->addWidget(uploadLabel);
	v->addStretch();

	StreamManager &m = StreamManager::get();
	connect(&m, &StreamManager::destinationsChanged, this, &DestinationsPanel::rebuild);
	connect(&m, &StreamManager::destinationStateChanged, this, [this](const QString &id) {
		if (auto *c = byId.value(id))
			c->refresh();
		uploadLabel->setText(T("mb.set.upload.need").arg(StreamManager::get().neededUploadMbps(), 0, 'f', 1));
	});
	connect(&m, &StreamManager::statsUpdated, this, [this]() {
		for (auto *c : byId)
			c->refresh();
	});
	connect(&m, &StreamManager::liveChanged, this, [this]() {
		for (auto *c : byId)
			c->refresh();
	});
	rebuild();
}

void DestinationsPanel::rebuild()
{
	// deleteLater: a card may be rebuilt from inside one of its own buttons.
	while (QLayoutItem *it = cards->takeAt(0)) {
		if (QWidget *w = it->widget()) {
			w->hide();
			w->deleteLater();
		}
		delete it;
	}
	byId.clear();
	for (const auto &d : StreamManager::get().destinations()) {
		auto *card = new DestinationCard(d->id, this);
		cards->addWidget(card);
		byId.insert(d->id, card);
	}
	uploadLabel->setText(T("mb.set.upload.need").arg(StreamManager::get().neededUploadMbps(), 0, 'f', 1));
}
