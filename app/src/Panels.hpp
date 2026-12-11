// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "StreamManager.hpp"

#include <QFrame>
#include <QHash>
#include <QWidget>

#include <atomic>

class QCheckBox;
class QLabel;
class QPushButton;
class QSlider;
class QVBoxLayout;

// Horizontal level meter for one audio source.
class VolumeMeter : public QWidget {
	Q_OBJECT
public:
	VolumeMeter(obs_source_t *source, QWidget *parent = nullptr);
	~VolumeMeter() override;
	QSize sizeHint() const override { return QSize(160, 10); }

protected:
	void paintEvent(QPaintEvent *) override;

private:
	static void levelCallback(void *param, const float magnitude[MAX_AUDIO_CHANNELS],
				  const float peak[MAX_AUDIO_CHANNELS], const float inputPeak[MAX_AUDIO_CHANNELS]);
	obs_volmeter_t *meter = nullptr;
	std::atomic<float> peakDb{-100.0f};
	float shownDb = -100.0f;
};

// One audio row: name, level meter, volume slider, mute, (noise reduction).
class AudioRow : public QFrame {
	Q_OBJECT
public:
	AudioRow(obs_source_t *source, const QString &title, bool isMic, QWidget *parent = nullptr);
	~AudioRow() override;

private:
	void updateMute();
	OBSSource source;
	obs_fader_t *fader = nullptr;
	QSlider *slider;
	QPushButton *muteBtn;
	OBSSignal muteSignal;
};

class AudioMixer : public QWidget {
	Q_OBJECT
public:
	explicit AudioMixer(QWidget *parent = nullptr);
	void rebuild();

private:
	QVBoxLayout *rows;
};

// One card per platform with its on/off switch and live status.
class DestinationCard : public QFrame {
	Q_OBJECT
public:
	DestinationCard(const QString &id, QWidget *parent = nullptr);
	void refresh();
	QString id() const { return destId; }

private:
	QString destId;
	QCheckBox *enabled;
	QLabel *badge;
	QLabel *name;
	QLabel *layoutLabel;
	QLabel *dot;
	QLabel *status;
	QLabel *error;
	QPushButton *editBtn;
	QPushButton *reconnectBtn;
};

class DestinationsPanel : public QWidget {
	Q_OBJECT
public:
	explicit DestinationsPanel(QWidget *parent = nullptr);
	void rebuild();

private:
	QVBoxLayout *cards;
	QHash<QString, DestinationCard *> byId;
	QLabel *uploadLabel;
};
