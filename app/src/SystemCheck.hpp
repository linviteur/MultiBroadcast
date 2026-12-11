// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>

class QNetworkAccessManager;
class QNetworkReply;

// What this PC has, for the recommendations.
struct SystemInfo {
	QString cpuName;
	int cpuThreads = 0;
	double ramGb = 0;
	QStringList gpus;
	QString encoderId;   // best video encoder found ("obs_x264" if none on the GPU)
	QString encoderName; // its display name
	bool hardwareEncoder = false;

	static SystemInfo collect();
};

struct RecommendInput {
	double uploadMbps = 0;
	bool hardwareEncoder = false;
	int cpuThreads = 0;
	double ramGb = 0;
	int horizontalOutputs = 1; // platforms using the 16:9 layout
	int verticalOutputs = 2;   // platforms using the 9:16 layout
	int audioKbps = 160;
	bool instagram = true; // Instagram accepts 30 FPS at most
};

// Settings we suggest for this PC and this connection.
struct Recommendation {
	QSize hRes{1920, 1080};
	QSize vRes{1080, 1920};
	int fps = 30;
	int hBitrate = 6000;
	int vBitrate = 4500;
	double neededMbps = 0; // with the same 30 % safety margin as the rest of the app
	bool fits = true;      // false: even the lightest settings need more upload than measured
	QStringList notes;     // plain-language explanations, already translated

	static Recommendation compute(const RecommendInput &in);
	// Upload needed (Mb/s) for the given bitrates and platform counts.
	static double needed(int hKbps, int vKbps, int audioKbps, int hOutputs, int vOutputs);
};

// Measures the upload speed by sending random data to Cloudflare's public
// speed-test server (speed.cloudflare.com). Nothing personal is sent.
class SpeedTest : public QObject {
	Q_OBJECT

public:
	explicit SpeedTest(QObject *parent = nullptr);
	~SpeedTest() override;

	void start();
	void cancel();
	bool isRunning() const { return running; }

signals:
	void progress(int percent);
	void finished(double uploadMbps);
	void failed(const QString &error);

private:
	QNetworkReply *post(qint64 bytes);
	void startMainPhase(double warmupMbps);
	void onTick();
	void finishMain();
	void fail(const QString &error);
	void abortAll();

	QNetworkAccessManager *net = nullptr;
	QVector<QPointer<QNetworkReply>> replies;
	QVector<qint64> sent;
	QElapsedTimer clock;
	QTimer tick;
	bool running = false;
	bool mainPhase = false;
	int finishedCount = 0;
	qint64 mainBytes = 0;
};
