// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;

class SettingsDialog : public QDialog {
	Q_OBJECT
public:
	explicit SettingsDialog(QWidget *parent = nullptr);

	// True if the user changed the language (the app must restart).
	bool languageChanged() const { return langChanged; }

private:
	void load();
	void save();
	void updateUploadHint();

	QComboBox *language;
	QCheckBox *countdown;
	QComboBox *hRes, *vRes, *fps;
	QComboBox *encoder;
	QSpinBox *hBitrate, *vBitrate, *aBitrate;
	QLabel *uploadHint;
	QLineEdit *recFolder;
	QComboBox *recFormat, *recLayouts;
	QComboBox *transition;
	QSpinBox *transitionMs;
	bool langChanged = false;
};
