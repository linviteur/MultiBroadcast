// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>
#include <QStringList>

// Ready-made scenes (names and texts follow the app language).
namespace Templates {
QStringList ids(); // "chatting", "gaming", "tutorial", "pack"
QString label(const QString &id);
// Adds the scene(s) and returns the index of the first one, or -1.
int add(const QString &id);
} // namespace Templates
