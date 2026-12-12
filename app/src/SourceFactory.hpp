// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "SceneModel.hpp"

#include <QString>

// Kinds of sources offered in the "Add a source" menu.
enum class SourceKind { Screen, Window, Camera, Image, Background, Text, Banner, Color, Media, Timer, Chat, Pinned, Alerts };

// Webcam background effects (needs the background-removal plugin).
enum class BackgroundEffect { None, Blur, Remove };

// Creates OBS sources with sensible defaults. Every function returns a new
// reference (or nullptr) that the caller must release.
namespace SourceFactory {
obs_source_t *create(SourceKind kind, const QString &name);
Placement placementFor(SourceKind kind);
QString defaultName(SourceKind kind);
// True when the user must choose something (window, file...) right away.
bool needsSetup(SourceKind kind);

obs_source_t *createScreen(const QString &name);
obs_source_t *createColor(const QString &name, uint32_t abgr);
obs_source_t *createText(const QString &name, const QString &text, int size);
obs_source_t *createBanner(const QString &name, const QString &text);
obs_source_t *createTimer(const QString &name);
// Text boxes filled by the chat (see ChatHub).
obs_source_t *createChatBox(const QString &name);
obs_source_t *createPinned(const QString &name);
obs_source_t *createAlerts(const QString &name);

bool backgroundEffectsAvailable();
BackgroundEffect backgroundEffect(obs_source_t *camera);
void setBackgroundEffect(obs_source_t *camera, BackgroundEffect effect);
} // namespace SourceFactory
