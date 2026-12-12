// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>
#include <QObject>
#include <QString>
#include <QVector>

#include <obs.hpp>

class QLineEdit;
class QSpinBox;

// Up to 12 short sounds (applause, jingle...) you can play during a live, from
// the PC or the tablet. They are mixed into every platform and recording.
class Soundboard : public QObject {
	Q_OBJECT
public:
	static constexpr int kPads = 12;
	static Soundboard &get();

	void start(); // after the engine is up
	void stop();  // before the engine shuts down

	QString name(int pad) const;
	QString file(int pad) const;
	int padVolumeDb(int pad) const;
	void setPad(int pad, const QString &name, const QString &file, int volumeDb);

	void play(int pad); // starts again from the beginning if already playing
	void stopAll();
	bool isPlaying(int pad) const;

	// Master level of all pads, in dB (0 = normal).
	double masterDb() const { return master; }
	void setMasterDb(double db);
	bool muted() const { return isMuted; }
	void setMuted(bool on);

signals:
	void changed(); // pads edited, or a sound started/stopped

private:
	Soundboard() = default;
	void rebuild(int pad);
	void applyVolume(int pad);

	OBSSource sources[kPads];
	double master = 0.0;
	bool isMuted = false;
	bool running = false;
};

class SoundboardDialog : public QDialog {
	Q_OBJECT
public:
	explicit SoundboardDialog(QWidget *parent = nullptr);

private:
	QLineEdit *names[Soundboard::kPads];
	QLineEdit *files[Soundboard::kPads];
	QSpinBox *volumes[Soundboard::kPads];
};
