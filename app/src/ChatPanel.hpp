// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Chat.hpp"

#include <QDialog>
#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

// The unified chat: YouTube and TikTok messages in one list, with the
// connection state of each platform and the pinned comment.
class ChatPanel : public QWidget {
	Q_OBJECT
public:
	explicit ChatPanel(bool popout, QWidget *parent = nullptr);

private:
	void addLine(const ChatMessage &m);
	void refreshStatus();
	void refreshPinned();
	void showMenu(const QPoint &pos);

	QLabel *ytStatus;
	QLabel *ttStatus;
	QPushButton *connectBtn;
	QListWidget *list;
	QWidget *pinnedBar;
	QLabel *pinnedLabel;
	QVector<ChatMessage> shown; // same order as the list rows
};

class ChatSettingsDialog : public QDialog {
	Q_OBJECT
public:
	explicit ChatSettingsDialog(QWidget *parent = nullptr);

private:
	void save();
	QLineEdit *youtube;
	QLineEdit *tiktok;
	QLineEdit *eulerKey;
	QSpinBox *lines;
	QCheckBox *autoConnect;
	QCheckBox *alertFollow;
	QCheckBox *alertGift;
	QCheckBox *alertMember;
	QCheckBox *alertShare;
};

// Opens (or brings back) the separate chat window.
void showChatWindow(QWidget *parent);
