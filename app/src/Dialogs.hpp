// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Engine.hpp"
#include "StreamManager.hpp"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTextBrowser;
class OBSPropertiesView;

// Settings of one source (which screen, which window, file, text...), shown
// with the same property panels OBS Studio uses.
class PropertiesDialog : public QDialog {
	Q_OBJECT
public:
	PropertiesDialog(obs_source_t *source, QWidget *parent = nullptr);
	~PropertiesDialog() override;

private:
	void revert();

	OBSSource source;
	OBSDataAutoRelease oldSettings;
	OBSPropertiesView *view = nullptr;
};

// Exact position / size / crop of one source in one layout.
class TransformDialog : public QDialog {
	Q_OBJECT
public:
	TransformDialog(obs_sceneitem_t *item, Layout layout, QWidget *parent = nullptr);

signals:
	void changed();

private:
	void loadValues();
	void apply();

	OBSSceneItem item;
	Layout layout;
	bool loading = false;
	QDoubleSpinBox *posX, *posY, *width, *height, *rotation;
	QSpinBox *cropL, *cropR, *cropT, *cropB;
};

// Add / edit one platform: name, server URL, stream key.
class DestinationDialog : public QDialog {
	Q_OBJECT
public:
	DestinationDialog(Destination *dest, QWidget *parent = nullptr);

private:
	void save();
	void updateHint();

	Destination *dest;
	QComboBox *platform;
	QLineEdit *name;
	QComboBox *layoutBox;
	QLineEdit *server;
	QLineEdit *key;
	QLabel *hint;
};

// Before going live: paste today's key for platforms whose key changes.
class SessionKeysDialog : public QDialog {
	Q_OBJECT
public:
	SessionKeysDialog(const QVector<Destination *> &dests, QWidget *parent = nullptr);

private:
	struct Row {
		Destination *dest;
		QLineEdit *server;
		QLineEdit *key;
	};
	QVector<Row> rows;
};

// Step-by-step guide to find the server URL and stream key of each platform.
class KeyGuideDialog : public QDialog {
	Q_OBJECT
public:
	KeyGuideDialog(Platform start = Platform::YouTube, QWidget *parent = nullptr);
	static QString guideHtml(Platform p);
};

// Small helper: a line edit with "Show" and "Paste" buttons for secrets.
QWidget *makeSecretField(QLineEdit *edit, QWidget *parent);
