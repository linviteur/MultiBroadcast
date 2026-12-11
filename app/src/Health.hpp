// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>
#include <QHash>
#include <QPointer>
#include <QPushButton>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include <util/platform.h>

class QLabel;
class QVBoxLayout;

enum class HealthLevel { Idle, Good, Warning, Bad };

// Health of one platform while it is live.
struct DestHealth {
	QVector<int> kbpsHistory; // last 60 seconds
	int targetKbps = 0;
	float congestion = 0.0f; // 0 = smooth, 1 = the connection is full
	double droppedPct = 0.0; // frames dropped over the last 10 seconds
	HealthLevel level = HealthLevel::Idle;
};

// Totals since the live or the test started (for the test report).
struct SessionStats {
	qint64 seconds = 0;
	double renderLagPct = 0.0;
	double encodeSkipPct[2] = {0.0, 0.0};
	bool encoded[2] = {false, false};
	double cpuAvg = 0.0;
	double cpuMax = 0.0;
};

// Looks at the stream every second and explains problems in plain words.
class HealthMonitor : public QObject {
	Q_OBJECT

public:
	static HealthMonitor &get();
	void start();
	void stop();

	HealthLevel level() const { return overall; }
	QStringList problems() const { return issues; }
	const QHash<QString, DestHealth> &destinations() const { return dests; }

	double cpuPercent() const { return cpuNow; }
	double renderLagPct() const { return renderLag; }    // last 10 s
	double encodeSkipPct(int layout) const { return encodeSkip[layout]; } // last 10 s
	bool encoding(int layout) const { return encodingNow[layout]; }

	// Starts counting a new session (called when a live or test starts).
	void resetSession();
	SessionStats session() const;

	static QString levelText(HealthLevel l);
	static QString levelColor(HealthLevel l);

signals:
	void updated();

private:
	HealthMonitor() = default;
	~HealthMonitor() override;
	void sample();

	struct Counters {
		uint32_t rendered = 0, lagged = 0;
		uint32_t encTotal[2] = {0, 0}, encSkipped[2] = {0, 0};
		QHash<QString, QPair<int, int>> frames; // id -> (dropped, total)
	};
	Counters read() const;

	QTimer timer;
	os_cpu_usage_info_t *cpuInfo = nullptr;
	QVector<Counters> window; // the last 11 samples (10 seconds of deltas)
	QVector<double> cpuWindow;
	QHash<QString, DestHealth> dests;
	QStringList issues;
	HealthLevel overall = HealthLevel::Idle;
	double cpuNow = 0.0, renderLag = 0.0;
	double encodeSkip[2] = {0.0, 0.0};
	bool encodingNow[2] = {false, false};

	Counters sessionStart;
	qint64 sessionStartMs = 0;
	double cpuSum = 0.0, cpuPeak = 0.0;
	int cpuSamples = 0;
	bool encodedInSession[2] = {false, false};
};

// Small line chart of the bitrate sent, with the target as a dashed line.
class Sparkline : public QWidget {
	Q_OBJECT
public:
	explicit Sparkline(QWidget *parent = nullptr);
	void setData(const QVector<int> &values, int target, const QString &color);
	QSize sizeHint() const override { return QSize(220, 44); }

protected:
	void paintEvent(QPaintEvent *) override;

private:
	QVector<int> values;
	int target = 0;
	QString color;
};

// Status-bar button: a colored dot and one word, opens the health window.
class HealthButton : public QPushButton {
	Q_OBJECT
public:
	explicit HealthButton(QWidget *parent = nullptr);

private:
	void refresh();
	QPointer<QDialog> dialog;
};

class HealthDialog : public QDialog {
	Q_OBJECT
public:
	explicit HealthDialog(QWidget *parent = nullptr);

private:
	void refresh();

	QLabel *banner;
	QLabel *problems;
	QVBoxLayout *destRows;
	QLabel *noDest;
	QLabel *pc;
	QStringList shownIds;
	QHash<QString, QPair<QLabel *, Sparkline *>> rows;
};
