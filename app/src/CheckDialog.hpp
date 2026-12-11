// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "SystemCheck.hpp"

#include <QDialog>

class QDoubleSpinBox;
class QLabel;
class QProgressBar;
class QPushButton;

// "Check my PC and connection": shows the PC, measures the upload speed and
// recommends settings that fit, with one button to apply them.
class CheckDialog : public QDialog {
	Q_OBJECT

public:
	explicit CheckDialog(QWidget *parent = nullptr);

	// Upload speed saved from the last check (0 if never checked).
	static double savedUploadMbps();

private:
	void startSpeedTest();
	void updateRecommendation();
	void apply();

	SystemInfo info;
	Recommendation rec;
	SpeedTest *speed;
	QPushButton *testBtn;
	QProgressBar *bar;
	QLabel *speedResult;
	QDoubleSpinBox *upload;
	QLabel *recTable;
	QLabel *notes;
	QPushButton *applyBtn;
};
