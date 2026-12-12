// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>
#include <QHash>
#include <QObject>
#include <QTimer>

#include <obs.hpp>

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTimeEdit;

// A timer is a normal text source with a few extra settings ("mb_timer_*").
// This service rewrites its text twice a second.
class TimerService : public QObject {
	Q_OBJECT
public:
	static TimerService &get();
	void start();
	void stop();

	static bool isTimer(obs_source_t *source);
	static void makeTimer(obs_source_t *source); // adds default timer settings
	// The text the timer shows right now.
	QString textFor(obs_source_t *source, obs_data_t *settings);

private:
	TimerService() = default;
	void tick();

	QTimer timer;
	QHash<QString, qint64> shownSince; // countdowns start when their scene is shown
};

class TimerDialog : public QDialog {
	Q_OBJECT
public:
	TimerDialog(obs_source_t *source, QWidget *parent = nullptr);

private:
	void updateVisibility();
	void save();

	OBSSource source;
	QComboBox *mode;
	QSpinBox *minutes;
	QTimeEdit *until;
	QLineEdit *endText;
	QLabel *minutesLabel, *untilLabel, *endLabel, *help;
};
