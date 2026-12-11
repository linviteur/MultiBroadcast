// MultiBroadcast - English/French user interface strings.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>
#include <QTranslator>

// Returns the translated text for a key such as "mb.golive".
// Unknown keys are returned unchanged so problems are easy to spot.
QString T(const char *key);

class Lang {
public:
	// "en" or "fr"
	static void setLanguage(const QString &code);
	static QString language();
	// Locale passed to the OBS engine so plugin texts are translated too.
	static const char *obsLocale();
	static QTranslator *translator();
};
