// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>
#include <QHash>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QKeySequenceEdit;
class QSpinBox;

// Applies the resolutions / FPS saved in AppSettings to the engine if they
// differ from what runs now. While live, recording or testing it changes
// nothing (and says so, unless quiet: then it is retried after the live).
// Returns false if the engine refused the change.
bool applyVideoSettings(QWidget *parent, bool quiet = false);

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
	QSpinBox *duckDb;
	QCheckBox *updateCheck;
	QHash<QString, QKeySequenceEdit *> hotkeyEdits;
	bool langChanged = false;
};
