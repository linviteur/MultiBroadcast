// SPDX-License-Identifier: GPL-2.0-or-later
#include "SystemCheck.hpp"
#include "Engine.hpp"
#include "Lang.hpp"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QSettings>
#include <QSysInfo>
#include <QThread>

#include <obs.h>
#include <util/platform.h>

#include <algorithm>

/* ------------------------------------------------------------------------- */
/* PC information                                                            */

static bool addAdapter(void *param, const char *name, uint32_t)
{
	auto *list = static_cast<QStringList *>(param);
	const QString n = QString::fromUtf8(name).trimmed();
	// Skip Windows' software renderer, it is not a real graphics card.
	if (!n.isEmpty() && !n.contains(QStringLiteral("Basic Render"), Qt::CaseInsensitive) && !list->contains(n))
		list->append(n);
	return true;
}

SystemInfo SystemInfo::collect()
{
	SystemInfo info;
#ifdef _WIN32
	QSettings cpu(QStringLiteral("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0"),
		      QSettings::NativeFormat);
	info.cpuName = cpu.value(QStringLiteral("ProcessorNameString")).toString().simplified();
#endif
	if (info.cpuName.isEmpty())
		info.cpuName = QSysInfo::currentCpuArchitecture();
	info.cpuThreads = std::max(os_get_logical_cores(), QThread::idealThreadCount());
	info.ramGb = double(os_get_sys_total_size()) / (1024.0 * 1024.0 * 1024.0);

	if (obs_initialized()) {
		obs_enter_graphics();
		gs_enum_adapters(addAdapter, &info.gpus);
		obs_leave_graphics();
	}

	const auto encoders = Engine::get().availableVideoEncoders();
	for (const auto &e : encoders) {
		if (Engine::isHardwareEncoder(e.first)) {
			info.encoderId = e.first;
			info.encoderName = e.second;
			info.hardwareEncoder = true;
			break;
		}
	}
	if (!info.hardwareEncoder) {
		info.encoderId = QStringLiteral("obs_x264");
		const char *n = obs_encoder_get_display_name("obs_x264");
		info.encoderName = n ? QString::fromUtf8(n) : QStringLiteral("x264");
	}
	return info;
}

/* ------------------------------------------------------------------------- */
/* Recommendations                                                           */

namespace {

struct Tier {
	int width, height; // 16:9 size; the 9:16 size is the same turned around
	int fps;
	int hKbps, vKbps;
	bool needsGpu; // only offered with a graphics-card encoder
};

// Best first. Bitrates follow what YouTube, TikTok and Instagram accept.
const Tier kTiers[] = {
	{1920, 1080, 60, 9000, 6000, true},
	{1920, 1080, 30, 6000, 4500, false},
	{1920, 1080, 30, 6000, 3500, false},
	{1920, 1080, 30, 4500, 3500, false},
	{1920, 1080, 30, 4500, 2500, false},
	{1280, 720, 30, 3000, 2500, false},
	{1280, 720, 30, 2500, 1800, false},
	{1280, 720, 30, 1500, 1200, false},
};
constexpr int kTierCount = int(sizeof(kTiers) / sizeof(kTiers[0]));

} // namespace

double Recommendation::needed(int hKbps, int vKbps, int audioKbps, int hOutputs, int vOutputs)
{
	const double kbps = double(hOutputs) * (hKbps + audioKbps) + double(vOutputs) * (vKbps + audioKbps);
	return kbps * 1.3 / 1000.0;
}

Recommendation Recommendation::compute(const RecommendInput &inRaw)
{
	RecommendInput in = inRaw;
	if (in.horizontalOutputs <= 0 && in.verticalOutputs <= 0) {
		// Nothing turned on yet: plan for YouTube + TikTok + Instagram.
		in.horizontalOutputs = 1;
		in.verticalOutputs = 2;
		in.instagram = true;
	}

	// Without a graphics-card encoder the processor encodes both layouts:
	// keep it lighter so the PC does not struggle.
	int firstAllowed = 0;
	if (!in.hardwareEncoder)
		firstAllowed = in.cpuThreads >= 12 ? 3 : 5;

	int chosen = -1;
	for (int i = firstAllowed; i < kTierCount; ++i) {
		const Tier &t = kTiers[i];
		if (t.needsGpu && !in.hardwareEncoder)
			continue;
		if (t.fps > 30 && in.instagram)
			continue;
		if (needed(t.hKbps, t.vKbps, in.audioKbps, in.horizontalOutputs, in.verticalOutputs) <= in.uploadMbps) {
			chosen = i;
			break;
		}
	}

	Recommendation r;
	r.fits = chosen >= 0;
	const Tier &t = kTiers[chosen >= 0 ? chosen : kTierCount - 1];
	r.hRes = QSize(t.width, t.height);
	r.vRes = QSize(t.height, t.width);
	r.fps = t.fps;
	r.hBitrate = t.hKbps;
	r.vBitrate = t.vKbps;
	r.neededMbps = needed(t.hKbps, t.vKbps, in.audioKbps, in.horizontalOutputs, in.verticalOutputs);

	r.notes << T("mb.rec.note.upload")
			   .arg(in.uploadMbps, 0, 'f', 1)
			   .arg(in.horizontalOutputs + in.verticalOutputs)
			   .arg(r.neededMbps, 0, 'f', 1);
	if (in.hardwareEncoder)
		r.notes << T("mb.rec.note.gpu");
	else
		r.notes << T("mb.rec.note.cpu");
	if (!r.fits)
		r.notes << T("mb.rec.note.tight");
	else if (t.width < 1920)
		r.notes << T("mb.rec.note.720");
	if (in.ramGb > 0 && in.ramGb < 7.5)
		r.notes << T("mb.rec.note.ram");
	r.notes << T("mb.rec.note.cable");
	return r;
}

/* ------------------------------------------------------------------------- */
/* Upload speed test                                                         */

namespace {
constexpr qint64 kWarmupBytes = 1 << 20;   // 1 MB
constexpr int kParallel = 4;               // uploads at the same time, to fill the line
constexpr qint64 kMinPart = 2 << 20;       // 2 MB
constexpr qint64 kMaxPart = 25 << 20;      // 25 MB
constexpr double kTargetSeconds = 8.0;     // aim for a test of about this long
constexpr qint64 kMainTimeoutMs = 20000;   // stop and use what was measured so far
} // namespace

SpeedTest::SpeedTest(QObject *parent) : QObject(parent)
{
	net = new QNetworkAccessManager(this);
	tick.setInterval(250);
	connect(&tick, &QTimer::timeout, this, &SpeedTest::onTick);
}

SpeedTest::~SpeedTest()
{
	abortAll();
}

QNetworkReply *SpeedTest::post(qint64 bytes)
{
	QByteArray data(int(bytes), Qt::Uninitialized);
	// Random bytes, so nothing on the way can compress them.
	QRandomGenerator::global()->fillRange(reinterpret_cast<quint32 *>(data.data()), int(bytes / 4));

	QNetworkRequest req(QUrl(QStringLiteral("https://speed.cloudflare.com/__up")));
	req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
	req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("MultiBroadcast"));
	req.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
	return net->post(req, data);
}

void SpeedTest::start()
{
	abortAll();
	running = true;
	mainPhase = false;
	emit progress(2);

	clock.start();
	QNetworkReply *r = post(kWarmupBytes);
	replies = {r};
	connect(r, &QNetworkReply::finished, this, [this, r]() {
		if (!running || mainPhase)
			return;
		const qint64 ms = std::max<qint64>(clock.elapsed(), 1);
		if (r->error() != QNetworkReply::NoError) {
			fail(r->errorString());
			return;
		}
		r->deleteLater();
		startMainPhase(double(kWarmupBytes) * 8.0 / (double(ms) / 1000.0) / 1e6);
	});
}

void SpeedTest::startMainPhase(double warmupMbps)
{
	mainPhase = true;
	emit progress(10);

	// The warm-up underestimates (connection start-up), so this stays short enough.
	const double totalBytes = warmupMbps * 1e6 / 8.0 * kTargetSeconds;
	const qint64 part = std::clamp<qint64>(qint64(totalBytes / kParallel), kMinPart, kMaxPart);

	replies.clear();
	sent = QVector<qint64>(kParallel, 0);
	finishedCount = 0;
	mainBytes = part * kParallel;
	clock.restart();
	for (int i = 0; i < kParallel; ++i) {
		QNetworkReply *r = post(part);
		replies.append(r);
		connect(r, &QNetworkReply::uploadProgress, this, [this, i](qint64 done, qint64) {
			if (i < sent.size())
				sent[i] = done;
		});
		connect(r, &QNetworkReply::finished, this, [this, r, i, part]() {
			if (!running)
				return;
			if (r->error() != QNetworkReply::NoError) {
				fail(r->errorString());
				return;
			}
			if (i < sent.size())
				sent[i] = part;
			if (++finishedCount == kParallel)
				finishMain();
		});
	}
	tick.start();
}

void SpeedTest::onTick()
{
	if (!running || !mainPhase)
		return;
	qint64 done = 0;
	for (qint64 s : sent)
		done += s;
	const qint64 ms = clock.elapsed();
	const int byBytes = mainBytes > 0 ? int(90.0 * double(done) / double(mainBytes)) : 0;
	const int byTime = int(90.0 * double(ms) / double(kMainTimeoutMs));
	emit progress(10 + std::min(89, std::max(byBytes, byTime)));
	if (ms >= kMainTimeoutMs)
		finishMain(); // slow line: use what was sent so far
}

void SpeedTest::finishMain()
{
	if (!running)
		return;
	tick.stop();
	qint64 done = 0;
	for (qint64 s : sent)
		done += s;
	const double secs = std::max(0.001, double(clock.elapsed()) / 1000.0);
	running = false;
	abortAll();
	if (done < kMinPart) {
		emit failed(T("mb.check.speed.toolittle"));
		return;
	}
	emit progress(100);
	emit finished(double(done) * 8.0 / secs / 1e6);
}

void SpeedTest::fail(const QString &error)
{
	running = false;
	tick.stop();
	abortAll();
	emit failed(error);
}

void SpeedTest::cancel()
{
	running = false;
	tick.stop();
	abortAll();
}

void SpeedTest::abortAll()
{
	const auto list = replies;
	replies.clear();
	for (const QPointer<QNetworkReply> &r : list) {
		if (!r)
			continue;
		r->disconnect(this);
		r->abort();
		r->deleteLater();
	}
}
