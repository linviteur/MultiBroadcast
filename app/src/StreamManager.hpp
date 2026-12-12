// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "Engine.hpp"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVector>

#include <memory>
#include <vector>

enum class Platform { YouTube, YouTubeVertical, TikTok, Instagram, Custom };
enum class DestState { Off, Ready, NoKey, Connecting, Live, Reconnecting, Error };

// One place we stream to (a platform account).
struct Destination {
	QString id; // random, used to find the encrypted key
	Platform platform = Platform::YouTube;
	QString name;
	bool enabled = true;
	Layout layout = Layout::Horizontal;
	QString server;

	// Runtime state (not saved)
	DestState state = DestState::Off;
	QString error;
	int kbps = 0;
	int dropped = 0;
	qint64 liveSince = 0; // ms since epoch when this platform went live, 0 if not live
	uint64_t lastBytes = 0;
	OBSOutputAutoRelease output;
	OBSServiceAutoRelease service;
	std::vector<std::unique_ptr<OBSSignal>> signals_;
};

class StreamManager : public QObject {
	Q_OBJECT

public:
	static StreamManager &get();

	// Platform helpers
	static QString platformName(Platform p);
	static QString platformKey(Platform p); // "youtube", "tiktok", ...
	static Platform platformFromKey(const QString &key);
	static QString defaultServer(Platform p);
	static Layout defaultLayout(Platform p);
	static bool keyChangesEachLive(Platform p);
	static QString stateText(DestState s);

	void load();
	void save() const;

	const std::vector<std::unique_ptr<Destination>> &destinations() const { return dests; }
	Destination *find(const QString &id) const;
	Destination *add(Platform p);
	void remove(const QString &id);
	void setEnabled(const QString &id, bool on);
	void changed(const QString &id); // after editing name/server/layout

	QString key(const QString &id) const;
	void setKey(const QString &id, const QString &key);

	// Live
	bool isLive() const { return live; }
	bool startLive(QString *error);
	void stopLive();
	void reconnect(const QString &id);
	qint64 liveSeconds() const;

	// Recording
	bool isRecording() const { return recording; }
	bool startRecording(QString *error);
	void stopRecording();
	qint64 recordSeconds() const;
	QString lastRecordingFolder() const;

	// Test mode: encodes everything exactly as for a live, but sends nothing
	// anywhere. Shows whether the PC keeps up, without anyone seeing it.
	bool isTesting() const { return testing; }
	bool startTest(QString *error);
	void stopTest();
	qint64 testSeconds() const;

	// Upload needed with the current settings, in Mb/s.
	double neededUploadMbps() const;
	bool encodersBusy() const;
	bool layoutEncoding(Layout l) const; // the encoder of this layout is running
	QString activeEncoderName() const;

	// Frees the encoders (before a video reset or shutdown). No-op while busy.
	void releaseEncoders();
	// Stops everything and frees all OBS objects (before engine shutdown).
	void releaseAll();

	// Called (on the UI thread) when an output has stopped.
	void onOutputStopped(const QString &id, int code, const QString &lastError);

signals:
	void destinationsChanged();
	void destinationStateChanged(const QString &id);
	void liveChanged(bool live);
	void recordingChanged(bool recording);
	void testChanged(bool testing);
	void statsUpdated();

private:
	StreamManager();
	bool ensureEncoders(QString *error);
	bool startOutput(Destination *d, QString *error);
	void stopOutput(Destination *d);
	void setState(Destination *d, DestState s, const QString &error = QString());
	void refreshIdleStates();
	void updateStats();
	void checkAllStopped();
	void stopStatsIfIdle();

	std::vector<std::unique_ptr<Destination>> dests;
	OBSEncoderAutoRelease videoEnc[kLayoutCount];
	OBSEncoderAutoRelease audioEnc;
	QString encoderId;

	std::vector<OBSOutputAutoRelease> recOutputs;
	std::vector<std::unique_ptr<OBSSignal>> recSignals;

	std::vector<OBSOutputAutoRelease> testOutputs;

	bool live = false;
	bool testing = false;
	qint64 testStart = 0;
	bool recording = false;
	qint64 liveStart = 0;
	qint64 recStart = 0;
	QString recFolder;
	QTimer statsTimer;
	bool userStopping = false;
};
