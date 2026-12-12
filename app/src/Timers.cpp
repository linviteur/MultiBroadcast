// SPDX-License-Identifier: GPL-2.0-or-later
#include "Timers.hpp"
#include "Dialogs.hpp"
#include "Lang.hpp"
#include "SceneModel.hpp"
#include "StreamManager.hpp"

#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>

namespace {

const char *kMode = "mb_timer_mode"; // countdown, until, live, clock
const char *kMinutes = "mb_timer_minutes";
const char *kUntil = "mb_timer_until"; // "HH:mm"
const char *kEnd = "mb_timer_end";

QString formatDuration(qint64 secs)
{
	if (secs < 0)
		secs = 0;
	const qint64 h = secs / 3600, m = (secs / 60) % 60, s = secs % 60;
	if (h > 0)
		return QStringLiteral("%1:%2:%3").arg(h).arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
	return QStringLiteral("%1:%2").arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
}

QString uuidOf(obs_source_t *s)
{
	return QString::fromUtf8(obs_source_get_uuid(s));
}

} // namespace

TimerService &TimerService::get()
{
	static TimerService t;
	return t;
}

void TimerService::start()
{
	timer.setInterval(500);
	connect(&timer, &QTimer::timeout, this, &TimerService::tick, Qt::UniqueConnection);
	timer.start();
}

void TimerService::stop()
{
	timer.stop();
}

bool TimerService::isTimer(obs_source_t *source)
{
	if (!source)
		return false;
	OBSDataAutoRelease s = obs_source_get_settings(source);
	return obs_data_has_user_value(s, kMode);
}

void TimerService::makeTimer(obs_source_t *source)
{
	OBSDataAutoRelease s = obs_data_create();
	obs_data_set_string(s, kMode, "countdown");
	obs_data_set_int(s, kMinutes, 5);
	obs_data_set_string(s, kUntil, "20:00");
	obs_data_set_string(s, kEnd, T("mb.timer.end.default").toUtf8().constData());
	obs_source_update(source, s);
}

QString TimerService::textFor(obs_source_t *source, obs_data_t *settings)
{
	const QString mode = QString::fromUtf8(obs_data_get_string(settings, kMode));
	const QString end = QString::fromUtf8(obs_data_get_string(settings, kEnd));
	const QDateTime now = QDateTime::currentDateTime();

	if (mode == QStringLiteral("clock"))
		return now.toString(QStringLiteral("HH:mm"));
	if (mode == QStringLiteral("live")) {
		StreamManager &sm = StreamManager::get();
		return sm.isLive() ? formatDuration(sm.liveSeconds()) : QStringLiteral("00:00");
	}
	if (mode == QStringLiteral("until")) {
		const QTime t = QTime::fromString(QString::fromUtf8(obs_data_get_string(settings, kUntil)),
						  QStringLiteral("HH:mm"));
		if (!t.isValid())
			return QStringLiteral("--:--");
		QDateTime target(now.date(), t);
		// A time more than 12 hours ago means "tomorrow" (e.g. 00:30 set at 23:00).
		if (target.secsTo(now) > 12 * 3600)
			target = target.addDays(1);
		const qint64 left = now.secsTo(target);
		return left > 0 ? formatDuration(left) : end;
	}
	// countdown: starts when its scene is shown
	const QString id = uuidOf(source);
	if (!obs_source_showing(source)) {
		shownSince.remove(id);
		return formatDuration(obs_data_get_int(settings, kMinutes) * 60);
	}
	if (!shownSince.contains(id))
		shownSince.insert(id, now.toSecsSinceEpoch());
	const qint64 left = obs_data_get_int(settings, kMinutes) * 60 - (now.toSecsSinceEpoch() - shownSince.value(id));
	return left > 0 ? formatDuration(left) : end;
}

void TimerService::tick()
{
	for (const OBSSource &src : SceneModel::get().allSources()) {
		OBSDataAutoRelease s = obs_source_get_settings(src);
		if (!obs_data_has_user_value(s, kMode))
			continue;
		const QString text = textFor(src, s);
		if (text == QString::fromUtf8(obs_data_get_string(s, "text")))
			continue;
		OBSDataAutoRelease upd = obs_data_create();
		obs_data_set_string(upd, "text", text.toUtf8().constData());
		obs_source_update(src, upd);
	}
}

/* ------------------------------------------------------------------------- */
/* Dialog                                                                    */

TimerDialog::TimerDialog(obs_source_t *src, QWidget *parent) : QDialog(parent), source(src)
{
	setWindowTitle(T("mb.timer.title"));
	setMinimumWidth(460);
	OBSDataAutoRelease s = obs_source_get_settings(source);

	auto *v = new QVBoxLayout(this);
	auto *f = new QFormLayout();
	mode = new QComboBox(this);
	mode->addItem(T("mb.timer.mode.countdown"), QStringLiteral("countdown"));
	mode->addItem(T("mb.timer.mode.until"), QStringLiteral("until"));
	mode->addItem(T("mb.timer.mode.live"), QStringLiteral("live"));
	mode->addItem(T("mb.timer.mode.clock"), QStringLiteral("clock"));
	const int i = mode->findData(QString::fromUtf8(obs_data_get_string(s, kMode)));
	mode->setCurrentIndex(i >= 0 ? i : 0);
	f->addRow(T("mb.timer.mode"), mode);

	minutes = new QSpinBox(this);
	minutes->setRange(1, 600);
	minutes->setSuffix(QStringLiteral(" min"));
	minutes->setValue(int(std::max<long long>(1, obs_data_get_int(s, kMinutes))));
	minutesLabel = new QLabel(T("mb.timer.minutes"), this);
	f->addRow(minutesLabel, minutes);

	until = new QTimeEdit(this);
	until->setDisplayFormat(QStringLiteral("HH:mm"));
	const QTime t = QTime::fromString(QString::fromUtf8(obs_data_get_string(s, kUntil)), QStringLiteral("HH:mm"));
	until->setTime(t.isValid() ? t : QTime(20, 0));
	untilLabel = new QLabel(T("mb.timer.until"), this);
	f->addRow(untilLabel, until);

	endText = new QLineEdit(QString::fromUtf8(obs_data_get_string(s, kEnd)), this);
	endLabel = new QLabel(T("mb.timer.end"), this);
	f->addRow(endLabel, endText);
	v->addLayout(f);

	help = new QLabel(this);
	help->setObjectName(QStringLiteral("hint"));
	help->setWordWrap(true);
	v->addWidget(help);

	auto *buttons = new QDialogButtonBox(this);
	auto *style = buttons->addButton(T("mb.timer.style"), QDialogButtonBox::ActionRole);
	buttons->addButton(QDialogButtonBox::Ok)->setText(T("mb.ok"));
	buttons->addButton(QDialogButtonBox::Cancel)->setText(T("mb.cancel"));
	connect(style, &QPushButton::clicked, this, [this]() {
		save();
		PropertiesDialog d(source, this);
		d.exec();
	});
	connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
		save();
		accept();
	});
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	v->addWidget(buttons);

	connect(mode, &QComboBox::currentIndexChanged, this, &TimerDialog::updateVisibility);
	updateVisibility();
}

void TimerDialog::updateVisibility()
{
	const QString m = mode->currentData().toString();
	const bool cd = m == QStringLiteral("countdown"), un = m == QStringLiteral("until");
	minutes->setVisible(cd);
	minutesLabel->setVisible(cd);
	until->setVisible(un);
	untilLabel->setVisible(un);
	endText->setVisible(cd || un);
	endLabel->setVisible(cd || un);
	help->setText(T(("mb.timer.help." + m).toUtf8().constData()));
}

void TimerDialog::save()
{
	OBSDataAutoRelease s = obs_data_create();
	obs_data_set_string(s, kMode, mode->currentData().toString().toUtf8().constData());
	obs_data_set_int(s, kMinutes, minutes->value());
	obs_data_set_string(s, kUntil, until->time().toString(QStringLiteral("HH:mm")).toUtf8().constData());
	obs_data_set_string(s, kEnd, endText->text().toUtf8().constData());
	obs_source_update(source, s);
	OBSDataAutoRelease all = obs_source_get_settings(source);
	OBSDataAutoRelease txt = obs_data_create();
	obs_data_set_string(txt, "text", TimerService::get().textFor(source, all).toUtf8().constData());
	obs_source_update(source, txt);
}
