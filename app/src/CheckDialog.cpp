// SPDX-License-Identifier: GPL-2.0-or-later
#include "CheckDialog.hpp"
#include "AppSettings.hpp"
#include "Engine.hpp"
#include "Lang.hpp"
#include "SettingsDialog.hpp"
#include "StreamManager.hpp"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QString sizeText(const QSize &s)
{
	return QStringLiteral("%1 × %2").arg(s.width()).arg(s.height());
}

QString kbpsText(int kbps)
{
	return T("mb.unit.kbps").arg(kbps);
}

} // namespace

double CheckDialog::savedUploadMbps()
{
	return AppSettings::ini().value("check/upload_mbps", 0.0).toDouble();
}

CheckDialog::CheckDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(T("mb.check.title"));
	setMinimumWidth(640);
	info = SystemInfo::collect();

	auto *v = new QVBoxLayout(this);
	auto *intro = new QLabel(T("mb.check.intro"), this);
	intro->setWordWrap(true);
	v->addWidget(intro);

	// 1. The PC
	auto *pcBox = new QGroupBox(T("mb.check.pc"), this);
	auto *pf = new QFormLayout(pcBox);
	pf->addRow(T("mb.check.cpu"), new QLabel(QStringLiteral("%1  (%2)").arg(info.cpuName,
									      T("mb.check.threads").arg(info.cpuThreads)),
						 pcBox));
	pf->addRow(T("mb.check.ram"), new QLabel(T("mb.unit.gb").arg(info.ramGb, 0, 'f', 0), pcBox));
	pf->addRow(T("mb.check.gpu"),
		   new QLabel(info.gpus.isEmpty() ? T("mb.check.unknown") : info.gpus.join(QStringLiteral("\n")), pcBox));
	auto *enc = new QLabel(QStringLiteral("%1 %2").arg(info.hardwareEncoder ? QStringLiteral("✅") : QStringLiteral("⚠️"),
							      info.hardwareEncoder ? T("mb.check.enc.gpu").arg(info.encoderName)
										  : T("mb.check.enc.cpu")),
			       pcBox);
	enc->setWordWrap(true);
	pf->addRow(T("mb.check.encoder"), enc);
	v->addWidget(pcBox);

	// 2. The connection
	auto *netBox = new QGroupBox(T("mb.check.net"), this);
	auto *nv = new QVBoxLayout(netBox);
	auto *row = new QHBoxLayout();
	testBtn = new QPushButton(T("mb.check.speed.start"), netBox);
	testBtn->setObjectName(QStringLiteral("primaryButton"));
	bar = new QProgressBar(netBox);
	bar->setRange(0, 100);
	bar->setTextVisible(false);
	bar->setVisible(false);
	row->addWidget(testBtn);
	row->addWidget(bar, 1);
	nv->addLayout(row);
	speedResult = new QLabel(netBox);
	speedResult->setWordWrap(true);
	nv->addWidget(speedResult);

	auto *manual = new QHBoxLayout();
	manual->addWidget(new QLabel(T("mb.check.upload"), netBox));
	upload = new QDoubleSpinBox(netBox);
	upload->setRange(0.0, 1000.0);
	upload->setDecimals(1);
	upload->setSingleStep(0.5);
	upload->setSuffix(QStringLiteral(" Mb/s"));
	upload->setValue(savedUploadMbps());
	manual->addWidget(upload);
	manual->addStretch();
	nv->addLayout(manual);
	auto *privacy = new QLabel(T("mb.check.privacy"), netBox);
	privacy->setObjectName(QStringLiteral("hint"));
	privacy->setWordWrap(true);
	nv->addWidget(privacy);
	v->addWidget(netBox);

	// 3. What we recommend
	auto *recBox = new QGroupBox(T("mb.check.rec"), this);
	auto *rv = new QVBoxLayout(recBox);
	recTable = new QLabel(recBox);
	recTable->setTextFormat(Qt::RichText);
	rv->addWidget(recTable);
	notes = new QLabel(recBox);
	notes->setWordWrap(true);
	notes->setTextFormat(Qt::RichText);
	rv->addWidget(notes);
	v->addWidget(recBox);

	auto *buttons = new QDialogButtonBox(this);
	applyBtn = buttons->addButton(T("mb.check.apply"), QDialogButtonBox::AcceptRole);
	applyBtn->setObjectName(QStringLiteral("primaryButton"));
	buttons->addButton(QDialogButtonBox::Close)->setText(T("mb.close"));
	connect(applyBtn, &QPushButton::clicked, this, &CheckDialog::apply);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(buttons);

	speed = new SpeedTest(this);
	connect(testBtn, &QPushButton::clicked, this, [this]() {
		if (speed->isRunning()) {
			speed->cancel();
			testBtn->setText(T("mb.check.speed.start"));
			bar->setVisible(false);
			speedResult->clear();
		} else {
			startSpeedTest();
		}
	});
	connect(speed, &SpeedTest::progress, bar, &QProgressBar::setValue);
	connect(speed, &SpeedTest::finished, this, [this](double mbps) {
		testBtn->setText(T("mb.check.speed.again"));
		bar->setVisible(false);
		speedResult->setText(T("mb.check.speed.result").arg(mbps, 0, 'f', 1));
		upload->setValue(mbps);
		AppSettings::ini().setValue("check/upload_mbps", mbps);
	});
	connect(speed, &SpeedTest::failed, this, [this](const QString &err) {
		testBtn->setText(T("mb.check.speed.again"));
		bar->setVisible(false);
		speedResult->setText(T("mb.check.speed.failed").arg(err));
	});
	connect(upload, &QDoubleSpinBox::valueChanged, this, [this](double mbps) {
		AppSettings::ini().setValue("check/upload_mbps", mbps);
		updateRecommendation();
	});

	AppSettings::ini().setValue("check/done", true);
	updateRecommendation();
}

void CheckDialog::startSpeedTest()
{
	if (StreamManager::get().isLive()) {
		// Testing while live would steal upload from the live itself.
		QMessageBox::information(this, T("mb.check.title"), T("mb.check.speed.live"));
		return;
	}
	testBtn->setText(T("mb.cancel"));
	bar->setValue(0);
	bar->setVisible(true);
	speedResult->setText(T("mb.check.speed.running"));
	speed->start();
}

void CheckDialog::updateRecommendation()
{
	RecommendInput in;
	in.uploadMbps = upload->value();
	in.hardwareEncoder = info.hardwareEncoder;
	in.cpuThreads = info.cpuThreads;
	in.ramGb = info.ramGb;
	in.audioKbps = AppSettings::audioBitrate();
	in.horizontalOutputs = 0;
	in.verticalOutputs = 0;
	in.instagram = false;
	for (const auto &d : StreamManager::get().destinations()) {
		if (!d->enabled)
			continue;
		(d->layout == Layout::Vertical ? in.verticalOutputs : in.horizontalOutputs)++;
		in.instagram = in.instagram || d->platform == Platform::Instagram;
	}

	if (in.uploadMbps <= 0.0) {
		recTable->setText(T("mb.check.rec.needspeed"));
		notes->clear();
		applyBtn->setEnabled(false);
		return;
	}
	rec = Recommendation::compute(in);
	applyBtn->setEnabled(true);

	auto row = [](const QString &what, const QString &now, const QString &suggested) {
		const bool differs = now != suggested;
		return QStringLiteral("<tr><td style='padding:2px 14px 2px 0'>%1</td>"
				      "<td style='padding:2px 14px 2px 0; color:#9aa0b4'>%2</td>"
				      "<td style='padding:2px 0; %4'>%3</td></tr>")
			.arg(what, now, suggested,
			     differs ? QStringLiteral("color:#4ade80; font-weight:bold") : QString());
	};
	QString html = QStringLiteral("<table><tr><th align='left'></th><th align='left' style='color:#9aa0b4'>%1</th>"
				      "<th align='left'>%2</th></tr>")
			       .arg(T("mb.check.rec.now"), T("mb.check.rec.suggested"));
	html += row(T("mb.set.hres"), sizeText(AppSettings::hResolution()), sizeText(rec.hRes));
	html += row(T("mb.set.vres"), sizeText(AppSettings::vResolution()), sizeText(rec.vRes));
	html += row(T("mb.set.fps"), QString::number(AppSettings::fps()), QString::number(rec.fps));
	html += row(T("mb.set.hbitrate"), kbpsText(AppSettings::hBitrate()), kbpsText(rec.hBitrate));
	html += row(T("mb.set.vbitrate"), kbpsText(AppSettings::vBitrate()), kbpsText(rec.vBitrate));
	const QString nowEnc = AppSettings::encoder() == QStringLiteral("auto") ? T("mb.set.encoder.auto")
										: AppSettings::encoder();
	html += row(T("mb.set.encoder"), nowEnc, T("mb.set.encoder.auto"));
	html += QStringLiteral("</table>");
	recTable->setText(html);

	QString n;
	for (const QString &line : rec.notes)
		n += QStringLiteral("• ") + line.toHtmlEscaped() + QStringLiteral("<br>");
	if (!rec.fits)
		n = QStringLiteral("<span style='color:#fbbf24'>") + n + QStringLiteral("</span>");
	notes->setText(n);
}

void CheckDialog::apply()
{
	StreamManager &sm = StreamManager::get();
	if (sm.isLive() || sm.isRecording() || sm.isTesting()) {
		QMessageBox::information(this, T("mb.check.title"), T("mb.set.applylive"));
		return;
	}
	QSettings &s = AppSettings::ini();
	s.setValue("video/hres", QStringLiteral("%1x%2").arg(rec.hRes.width()).arg(rec.hRes.height()));
	s.setValue("video/vres", QStringLiteral("%1x%2").arg(rec.vRes.width()).arg(rec.vRes.height()));
	s.setValue("video/fps", rec.fps);
	s.setValue("output/hbitrate", rec.hBitrate);
	s.setValue("output/vbitrate", rec.vBitrate);
	s.setValue("output/encoder", QStringLiteral("auto"));
	s.sync();
	StreamManager::get().releaseEncoders(); // new bitrates are used from the next start
	applyVideoSettings(this);
	StreamManager::get().changed(QString());
	QMessageBox::information(this, T("mb.check.title"), T("mb.check.applied"));
	accept();
}
