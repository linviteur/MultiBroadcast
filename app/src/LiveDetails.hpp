// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>
#include <QObject>
#include <QString>

#include <functional>

class QCheckBox;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QPlainTextEdit;
class QPushButton;
class QTcpServer;

// Optional link to your YouTube account (with your own Google "client ID"),
// used only to set the title and description of your live.
class YouTubeAccount : public QObject {
	Q_OBJECT
public:
	static YouTubeAccount &get();

	bool isConnected() const;
	static QString clientId();
	static QString clientSecret();
	static void setClient(const QString &id, const QString &secret);

	// Opens the browser so you can allow access. done(ok, message).
	void connectAccount(std::function<void(bool, QString)> done);
	void disconnectAccount();

	// Sets title + description on your current (or next) live. done(ok, message).
	void applyDetails(const QString &title, const QString &description, std::function<void(bool, QString)> done);

	// Called when you go live: applies the saved details if you asked for it.
	void applyOnLive();

signals:
	void notice(const QString &text); // a short message for the status bar

private:
	YouTubeAccount() = default;
	QNetworkAccessManager *network();
	void withToken(std::function<void(QString token, QString error)> cb);
	void findBroadcast(const QString &token, int attempt, std::function<void(QString videoId, QString error)> cb);

	QNetworkAccessManager *net = nullptr;
	QTcpServer *server = nullptr;
	QString accessToken;
	qint64 tokenExpiry = 0;
};

class LiveDetailsDialog : public QDialog {
	Q_OBJECT
public:
	explicit LiveDetailsDialog(QWidget *parent = nullptr);

private:
	void saveFields();
	void refreshAccount();

	QLineEdit *title;
	QPlainTextEdit *description;
	QCheckBox *autoApply;
	QLabel *accountState;
	QPushButton *connectBtn;
	QPushButton *applyBtn;
	QLineEdit *clientIdEdit;
	QLineEdit *clientSecretEdit;
	QLabel *result;
};
