# MultiBroadcast – plan and decisions

## Agreed requirements (December 2026)
- Windows-only desktop app to stream to TikTok, YouTube, Instagram and custom RTMP at the same time.
- Two layouts at once sharing the same sources: 16:9 (YouTube) and 9:16 (TikTok, Instagram).
- Per-platform on/off, status, reconnect. GPU encoding with fallback. Upload/PC check with recommendations.
- Built-in stream-key guide; keys stored encrypted (DPAPI).
- Sources: screen, window, pictures/background, webcam (+ background blur/removal), mic (+ noise reduction),
  desktop audio, text/titles/banners/timers, alerts. Scenes with one-click switching and transitions.
  Mouse editing (move/resize/crop/layer) in the previews.
- Unified chat (YouTube official API, TikTok unofficial connector – user accepted the risks, Instagram via its
  own web page) with optional overlay. Local recording. UI in English and French.
- Inno Setup installer, GitHub Actions builds on each `v*` tag and publishes to Releases. Public repo, GPL.
- Extra features accepted (all 11): YouTube title/description from the app, stream health panel, hotkeys,
  scene/layout templates (EN + FR), pinned-comment overlay, setup export/import, test mode, 3-2-1 countdown +
  end-live confirmation, update notification, separate recordings per layout, audio ducking.

## User context
- PC: AMD RX 580 8 GB, Ryzen 5, 16 GB RAM, Windows 11. Upload ≈ 20 Mb/s.
- YouTube ~1,900 subscribers, has live access. Instagram professional account. TikTok key availability unknown
  (no PC access to check yet).

## Technical choices
- Engine: OBS Studio's libobs + core plugins (GPL-2.0-or-later), pinned in `obs-version.txt`.
- Our app replaces OBS's `frontend/` folder at build time and reuses OBS's CMake/deps/install layout.
- Second canvas (`obs_canvas_create_private`) for 9:16. Audio is global (output channels), mixed once.
- One video encoder per layout shared by every platform using that layout, one shared AAC encoder.

## Milestones
1. ✅ Skeleton, CI, installer, EN/FR. Engine starts, both previews render.
2. ✅ (code) One scene → YouTube; multiple outputs with status/reconnect; key storage; key guide.
3. Layout editing polish, sources, scenes/transitions (most already in place) – user testing.
4. ✅ (code) Speed/PC test + recommendations (Cloudflare upload test, Instagram keeps 30 FPS), stream health
   panel (per platform + PC, plain-language advice), one-minute test run with a report. Qt TLS/image plugins
   now shipped by CI.
5. ✅ (code) Webcam background blur/removal (obs-backgroundremoval 1.5.0 bundled by CI, loaded only from our
   folder), desktop-audio ducking (gain filter driven by the mic level), timers (countdown, until a time,
   live duration, clock). Alerts move to milestone 6 (they need the chat events).
6. ✅ (code) Unified chat (tab + pop-out window). YouTube: public live chat read without login (unofficial,
   finds the live from the channel name). TikTok: Euler Stream WebSocket with the user's own API key (stored
   with DPAPI). Instagram: button only (no API). On-stream sources: chat box, pinned comment, alerts
   (follows, gifts, members/Super Chats, shares). Auto-connect when live, disconnect 2 min after.
7. ✅ (code) Live title/description window (copy buttons + optional YouTube account link with the user's own
   Google client ID: loopback OAuth with PKCE, refresh token in DPAPI, videos.update on the active/upcoming
   broadcast, optional auto-apply when going live). Daily update check (GitHub latest release). Global
   hotkeys (RegisterHotKey). Scene templates (just chatting, gaming, tutorial, start/break/end) in EN/FR.
8. ✅ (code) Tablet remote: built-in HTTP + WebSocket server (Qt sockets, port 4466, off by default, secret code
   in DPAPI shared by QR code, 10 wrong tries → refused). Web page in Qt resources (EN/FR): per-platform
   status/timer/health, go live everywhere with a checklist (new TikTok key sent to the PC), stop all,
   per-platform start/stop, scenes (one scene = both layouts), mixer with meters, noise/ducking, soundboard
   (12 pads on output channels 20–31, monitored), chat with pin. Tested in Chromium against a mock PC.
