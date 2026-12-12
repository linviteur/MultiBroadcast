// MultiBroadcast Remote — runs in the tablet's browser, talks to the PC app.
'use strict';

const TEXT = {
  en: {
    'tab.control': 'Control', 'tab.mixer': 'Mixer', 'tab.sounds': 'Sounds', 'tab.chat': 'Chat',
    'live.go': 'Go live everywhere', 'live.stop': 'Stop all', 'rec.start': '● Record', 'rec.stop': '■ Stop recording',
    'test.start': 'Test (nothing is sent)', 'test.stop': 'Stop test', 'platforms': 'Platforms', 'scenes': 'Scenes',
    'scenes.note': 'Each scene switches both layouts at once (16:9 for YouTube and 9:16 for TikTok/Instagram).',
    'mic': 'Microphone', 'desktop': 'PC sound', 'sounds': 'Sounds', 'mute': 'Mute', 'muted': 'Muted', 'fx': 'Effects',
    'fx.noise': 'Noise reduction (mic)', 'fx.duck': 'Lower PC sound when I talk',
    'audio.shared': 'Audio is shared: every platform and recording gets the same mix. The mixer, effects and sounds change what everyone hears.',
    'sb.stop': '■ Stop all sounds', 'sb.help': 'Choose the sounds on the PC: ☰ → Soundboard. You hear them too.',
    'sb.empty': 'Empty', 'unpin': 'Unpin', 'chat.connect': 'Connect chat', 'chat.disconnect': 'Disconnect chat',
    'chat.help': 'Tap a message to pin it on your stream.', 'chat.pin': 'Pin this message on your stream?',
    'pin': 'Pin', 'cancel': 'Cancel', 'ok': 'OK', 'yes': 'Yes',
    'st.off': 'Off', 'st.ready': 'Ready', 'st.nokey': 'No key', 'st.connecting': 'Connecting…', 'st.live': 'Live',
    'st.reconnecting': 'Reconnecting…', 'st.error': 'Error', 'next': 'in next live', 'skip': 'not in next live',
    'reconnect': 'Reconnect', 'newkey': 'New key', 'save': 'Save', 'key.saved': 'Key saved on the PC',
    'key.title': 'New stream key for %1', 'key.help': 'Paste the new key from %1. It is saved encrypted on the PC.',
    'check.title': 'Before going live', 'check.key': 'New %1 key pasted?', 'check.keyhelp': '%1 gives a new key for every live. Paste it here, or tick if you already did it on the PC.',
    'check.mic': 'Mic level OK?', 'check.michelp': 'Speak: the bar should move to the middle, not stay red.',
    'check.scene': 'Scenes ready?', 'check.scenehelp': 'Current scene: %1', 'check.platforms': 'Going live on: %1',
    'check.none': 'No platform is turned on. Turn one on in Control.', 'check.go': 'Go live now',
    'stop.title': 'Stop the live?', 'stop.text': 'This ends the live on every platform. Recording keeps going.',
    'stop.yes': 'Stop everything', 'dest.on': 'Start %1 now?', 'dest.off': 'Stop %1? The other platforms keep going.',
    'conn.wait': 'Connecting to MultiBroadcast on your PC…', 'conn.nocode': 'Open this page by scanning the QR code in MultiBroadcast on your PC (☰ → Tablet remote).',
    'conn.badcode': 'The code is not valid any more. Scan the QR code again on the PC (☰ → Tablet remote).',
    'conn.help': 'Check that the PC and the tablet are on the same Wi-Fi and that MultiBroadcast is open.',
    'err': 'Error: %1', 'yt': 'YouTube', 'tt': 'TikTok', 'chat.off': 'chat not connected', 'kbps': 'kb/s', 'drop': 'dropped',
    'testing': 'TEST', 'rec': 'REC', 'unknown': '—'
  },
  fr: {
    'tab.control': 'Contrôle', 'tab.mixer': 'Mixage', 'tab.sounds': 'Sons', 'tab.chat': 'Chat',
    'live.go': 'Passer en direct partout', 'live.stop': 'Tout arrêter', 'rec.start': '● Enregistrer', 'rec.stop': '■ Arrêter l’enregistrement',
    'test.start': 'Test (rien n’est envoyé)', 'test.stop': 'Arrêter le test', 'platforms': 'Plateformes', 'scenes': 'Scènes',
    'scenes.note': 'Chaque scène change les deux dispositions à la fois (16:9 pour YouTube et 9:16 pour TikTok/Instagram).',
    'mic': 'Micro', 'desktop': 'Son du PC', 'sounds': 'Sons', 'mute': 'Couper', 'muted': 'Coupé', 'fx': 'Effets',
    'fx.noise': 'Réduction du bruit (micro)', 'fx.duck': 'Baisser le son du PC quand je parle',
    'audio.shared': 'Le son est commun : toutes les plateformes et l’enregistrement reçoivent le même mixage. Le mixage, les effets et les sons changent ce que tout le monde entend.',
    'sb.stop': '■ Arrêter tous les sons', 'sb.help': 'Choisissez les sons sur le PC : ☰ → Table de sons. Vous les entendez aussi.',
    'sb.empty': 'Vide', 'unpin': 'Désépingler', 'chat.connect': 'Connecter le chat', 'chat.disconnect': 'Déconnecter le chat',
    'chat.help': 'Touchez un message pour l’épingler sur votre direct.', 'chat.pin': 'Épingler ce message sur votre direct ?',
    'pin': 'Épingler', 'cancel': 'Annuler', 'ok': 'OK', 'yes': 'Oui',
    'st.off': 'Éteint', 'st.ready': 'Prêt', 'st.nokey': 'Pas de clé', 'st.connecting': 'Connexion…', 'st.live': 'En direct',
    'st.reconnecting': 'Reconnexion…', 'st.error': 'Erreur', 'next': 'au prochain direct', 'skip': 'pas au prochain direct',
    'reconnect': 'Reconnecter', 'newkey': 'Nouvelle clé', 'save': 'Enregistrer', 'key.saved': 'Clé enregistrée sur le PC',
    'key.title': 'Nouvelle clé de stream pour %1', 'key.help': 'Collez la nouvelle clé de %1. Elle est enregistrée chiffrée sur le PC.',
    'check.title': 'Avant de passer en direct', 'check.key': 'Nouvelle clé %1 collée ?', 'check.keyhelp': '%1 donne une nouvelle clé à chaque direct. Collez-la ici, ou cochez si c’est déjà fait sur le PC.',
    'check.mic': 'Niveau du micro OK ?', 'check.michelp': 'Parlez : la barre doit monter vers le milieu, sans rester rouge.',
    'check.scene': 'Scènes prêtes ?', 'check.scenehelp': 'Scène actuelle : %1', 'check.platforms': 'Direct sur : %1',
    'check.none': 'Aucune plateforme n’est activée. Activez-en une dans Contrôle.', 'check.go': 'Passer en direct',
    'stop.title': 'Arrêter le direct ?', 'stop.text': 'Le direct s’arrête sur toutes les plateformes. L’enregistrement continue.',
    'stop.yes': 'Tout arrêter', 'dest.on': 'Démarrer %1 maintenant ?', 'dest.off': 'Arrêter %1 ? Les autres plateformes continuent.',
    'conn.wait': 'Connexion à MultiBroadcast sur votre PC…', 'conn.nocode': 'Ouvrez cette page en scannant le QR code dans MultiBroadcast sur votre PC (☰ → Télécommande tablette).',
    'conn.badcode': 'Le code n’est plus valable. Scannez de nouveau le QR code sur le PC (☰ → Télécommande tablette).',
    'conn.help': 'Vérifiez que le PC et la tablette sont sur le même Wi-Fi et que MultiBroadcast est ouvert.',
    'err': 'Erreur : %1', 'yt': 'YouTube', 'tt': 'TikTok', 'chat.off': 'chat non connecté', 'kbps': 'kb/s', 'drop': 'perdues',
    'testing': 'TEST', 'rec': 'REC', 'unknown': '—'
  }
};

let lang = (navigator.language || 'en').toLowerCase().startsWith('fr') ? 'fr' : 'en';
const t = (k, ...a) => { let s = (TEXT[lang] && TEXT[lang][k]) || TEXT.en[k] || k; a.forEach((v, i) => { s = s.replace('%' + (i + 1), v); }); return s; };
const $ = (sel) => document.querySelector(sel);
const el = (tag, cls, text) => { const e = document.createElement(tag); if (cls) e.className = cls; if (text !== undefined) e.textContent = text; return e; };

function applyTexts() {
  document.documentElement.lang = lang;
  document.querySelectorAll('[data-i18n]').forEach((e) => { e.textContent = t(e.dataset.i18n); });
}

/* ---------------- Connection ---------------- */

const CODE_KEY = 'mb-remote-code';
if (location.hash.length > 1) {
  localStorage.setItem(CODE_KEY, decodeURIComponent(location.hash.slice(1)));
  history.replaceState(null, '', location.pathname); // keep the code off the screen
}
const code = localStorage.getItem(CODE_KEY) || '';

let ws = null;
let state = null;
let clockOffset = 0; // PC time - tablet time
let retryMs = 1000;
let badCode = false;
let rid = 0;
const pending = new Map();
let lastPong = Date.now();

function overlay(show, text) {
  $('#overlay').classList.toggle('hidden', !show);
  if (text) $('#overlayText').innerHTML = text;
  $('#conn').className = 'dot ' + (show ? 'off' : 'on');
}

function connect() {
  if (!code) { overlay(true, t('conn.nocode')); return; }
  if (badCode) return;
  overlay(true, t('conn.wait') + '<br><small>' + t('conn.help') + '</small>');
  ws = new WebSocket(`ws://${location.host}/ws`);
  ws.onopen = () => { retryMs = 1000; lastPong = Date.now(); ws.send(JSON.stringify({ cmd: 'hello', code })); };
  ws.onmessage = (ev) => { let m; try { m = JSON.parse(ev.data); } catch (e) { return; } onMessage(m); };
  ws.onclose = (ev) => {
    ws = null;
    if (ev.code === 4401 || ev.code === 4429) { badCode = true; overlay(true, t('conn.badcode')); return; }
    overlay(true, t('conn.wait') + '<br><small>' + t('conn.help') + '</small>');
    setTimeout(connect, retryMs);
    retryMs = Math.min(retryMs * 2, 8000);
  };
}

// Notice a dead connection (Wi-Fi lost) quickly.
setInterval(() => {
  if (!ws || ws.readyState !== 1) return;
  if (Date.now() - lastPong > 8000) { ws.close(); return; }
  ws.send(JSON.stringify({ cmd: 'ping' }));
}, 3000);

function send(cmd, args = {}) {
  return new Promise((resolve) => {
    if (!ws || ws.readyState !== 1) { toast(t('conn.wait'), true); resolve({ ok: false }); return; }
    const id = ++rid;
    pending.set(id, resolve);
    ws.send(JSON.stringify(Object.assign({ cmd, rid: id }, args)));
    setTimeout(() => { if (pending.has(id)) { pending.delete(id); resolve({ ok: false }); } }, 15000);
  });
}

function onMessage(m) {
  switch (m.t) {
    case 'state':
      lastPong = Date.now();
      if (m.lang && m.lang !== lang) { lang = m.lang; applyTexts(); }
      clockOffset = m.now - Date.now();
      state = m;
      overlay(false);
      render();
      break;
    case 'levels': lastPong = Date.now(); levels(m); break;
    case 'pong': lastPong = Date.now(); break;
    case 'chatlog': $('#chatList').innerHTML = ''; m.list.forEach((x) => addChat(x, true)); scrollChat(true); break;
    case 'chat': addChat(m.m, false); break;
    case 'result': {
      const r = pending.get(m.rid);
      if (r) { pending.delete(m.rid); r(m); }
      if (!m.ok && m.error) toast(t('err', m.error), true);
      break;
    }
  }
}

/* ---------------- UI helpers ---------------- */

let toastTimer = 0;
function toast(text, err) {
  const e = $('#toast');
  e.textContent = text; e.className = 'toast' + (err ? ' err' : '');
  clearTimeout(toastTimer); toastTimer = setTimeout(() => e.classList.add('hidden'), 3500);
}

function modal(build) {
  const box = $('#modalBox'); box.innerHTML = '';
  const close = () => { $('#modal').classList.add('hidden'); box.innerHTML = ''; modalTick = null; };
  build(box, close);
  $('#modal').classList.remove('hidden');
  return close;
}
let modalTick = null; // called with each "levels" message while a modal is open

function confirmBox(title, text, yesText, yesClass) {
  return new Promise((resolve) => {
    modal((box, close) => {
      box.append(el('h3', '', title));
      if (text) box.append(el('p', '', text));
      const a = el('div', 'actions');
      const no = el('button', 'btn', t('cancel'));
      const yes = el('button', 'btn ' + (yesClass || 'on'), yesText || t('yes'));
      no.onclick = () => { close(); resolve(false); };
      yes.onclick = () => { close(); resolve(true); };
      a.append(no, yes); box.append(a);
    });
  });
}

function fmtTime(sec) {
  sec = Math.max(0, Math.floor(sec));
  const h = Math.floor(sec / 3600), m = Math.floor((sec % 3600) / 60), s = sec % 60;
  const p = (n) => String(n).padStart(2, '0');
  return (h ? h + ':' + p(m) : p(m)) + ':' + p(s);
}
const pcNow = () => Date.now() + clockOffset;

/* ---------------- Rendering ---------------- */

function render() {
  if (!state) return;
  renderChips();
  renderControl();
  renderMixer();
  renderPads();
  renderChatState();
}

function renderChips() {
  const box = $('#chips'); box.innerHTML = '';
  for (const d of state.dests) {
    if (!d.enabled && d.state === 'off') continue;
    const c = el('div', 'chip ' + d.state);
    c.append(el('div', 'name', d.name + (d.vertical ? ' · 9:16' : ' · 16:9')));
    let sub = t('st.' + d.state);
    if (d.state === 'live' || d.state === 'reconnecting') {
      const secs = d.liveSince ? (pcNow() - d.liveSince) / 1000 : 0;
      sub = fmtTime(secs) + ' · ' + d.kbps + ' ' + t('kbps') + ' · ' + d.droppedPct + '% ' + t('drop');
    }
    const s = el('div', 'sub'); s.append(el('span', 'h-' + d.health, sub)); c.append(s);
    box.append(c);
  }
  const rec = $('#recChip');
  if (state.recording || state.testing) {
    rec.classList.remove('hidden');
    rec.textContent = (state.testing ? t('testing') : '● ' + t('rec') + ' ' + fmtTime(state.recSeconds));
  } else rec.classList.add('hidden');
}

let destShape = '', sceneShape = '', destStateEls = {};
function renderControl() {
  $('#goLive').disabled = state.live;
  $('#stopAll').disabled = !state.live;
  $('#stopAll').classList.toggle('armed', state.live);
  $('#recBtn').textContent = state.recording ? t('rec.stop') : t('rec.start');
  $('#recBtn').classList.toggle('danger', state.recording);
  $('#testBtn').textContent = state.testing ? t('test.stop') : t('test.start');
  $('#testBtn').classList.toggle('on', state.testing);
  $('#testBtn').disabled = state.live;

  const pr = $('#problems');
  if (state.problems && state.problems.length && (state.live || state.testing)) { pr.classList.remove('hidden'); pr.textContent = state.problems.join(' · '); }
  else pr.classList.add('hidden');

  // Rebuild the cards only when something other than the numbers changed, so taps are never lost.
  const box = $('#dests');
  const shape = JSON.stringify([state.live, state.dests.map((d) => [d.id, d.name, d.vertical, d.enabled, d.state, d.error, d.newKeyEachLive, d.hasKey])]);
  if (shape !== destShape) {
    destShape = shape;
    box.innerHTML = '';
    destStateEls = {};
    for (const d of state.dests) {
      const card = el('div', 'dest');
      const top = el('div', 'top');
      top.append(el('div', 'title', d.name + (d.vertical ? ' · 9:16' : ' · 16:9')));
      const sw = el('label', 'switch'); const inp = el('input'); inp.type = 'checkbox'; inp.checked = d.enabled;
      sw.append(inp, el('span'));
      inp.onchange = async () => {
        const on = inp.checked;
        if (state.live) {
          const okd = await confirmBox(on ? t('dest.on', d.name) : t('dest.off', d.name), '', on ? t('yes') : t('live.stop'), on ? 'on' : 'danger');
          if (!okd) { inp.checked = !on; return; }
        }
        send('dest', { id: d.id, on });
      };
      top.append(sw); card.append(top);
      const stEl = el('div', 'state'); card.append(stEl); destStateEls[d.id] = stEl;
      if (d.error) card.append(el('div', 'err', d.error));
      const btns = el('div', 'btns');
      if (d.newKeyEachLive) { const k = el('button', 'btn', t('newkey')); k.onclick = () => keyDialog(d); btns.append(k); }
      if (state.live && d.enabled && d.state !== 'live') { const r = el('button', 'btn', t('reconnect')); r.onclick = () => send('reconnect', { id: d.id }); btns.append(r); }
      if (btns.children.length) card.append(btns);
      box.append(card);
    }
  }
  for (const d of state.dests) {
    let st = t('st.' + d.state);
    if (!state.live) st = d.enabled ? (d.hasKey ? t('next') : t('st.nokey')) : t('skip');
    if (d.state === 'live' && d.liveSince) st += ' · ' + fmtTime((pcNow() - d.liveSince) / 1000) + ' · ' + d.kbps + ' ' + t('kbps');
    if (destStateEls[d.id]) destStateEls[d.id].textContent = st;
  }

  const sc = $('#scenes');
  const sceneKey = JSON.stringify(state.scenes);
  if (sceneKey !== sceneShape) {
    sceneShape = sceneKey;
    sc.innerHTML = '';
    state.scenes.forEach((name, i) => {
      const b = el('button', 'scene', name);
      b.onclick = () => send('scene', { index: i });
      sc.append(b);
    });
  }
  Array.from(sc.children).forEach((b, i) => b.classList.toggle('current', i === state.scene));
}
const dragging = {};
function setupStrip(id, src, cmdVol, cmdMute) {
  const strip = $('#strip-' + id);
  const fader = strip.querySelector('.fader');
  let last = 0;
  fader.addEventListener('pointerdown', () => { dragging[id] = true; });
  const end = () => { dragging[id] = false; send(cmdVol, { src, db: +fader.value }); };
  fader.addEventListener('pointerup', end); fader.addEventListener('pointercancel', end); fader.addEventListener('change', end);
  fader.addEventListener('input', () => {
    strip.querySelector('.db').textContent = dbText(+fader.value);
    const now = Date.now();
    if (now - last > 80) { last = now; send(cmdVol, { src, db: +fader.value }); }
  });
  strip.querySelector('.mute').onclick = () => {
    const muted = strip.querySelector('.mute').classList.contains('muted');
    send(cmdMute, { src, on: !muted });
  };
}
const dbText = (db) => (db <= -59.5 ? '-∞' : (db > 0 ? '+' : '') + db.toFixed(1)) + ' dB';

function renderStrip(id, db, muted, present) {
  const strip = $('#strip-' + id);
  strip.style.opacity = present === false ? .4 : 1;
  const fader = strip.querySelector('.fader');
  if (!dragging[id]) { fader.value = db; strip.querySelector('.db').textContent = dbText(db); }
  const m = strip.querySelector('.mute');
  m.classList.toggle('muted', muted); m.textContent = muted ? t('muted') : t('mute');
}

function renderMixer() {
  renderStrip('mic', state.mic.db, state.mic.muted, state.mic.present);
  renderStrip('desktop', state.desktop.db, state.desktop.muted, state.desktop.present);
  renderStrip('sb', state.sbMaster, state.sbMuted, true);
  $('#noise').checked = state.noise;
  $('#duck').checked = state.duck;
}

function meterHeight(db) { return Math.max(0, Math.min(100, (db + 60) / 60 * 100)); }
let micLevel = -100;
function levels(m) {
  micLevel = m.mic;
  for (const [id, db] of [['mic', m.mic], ['desktop', m.desktop]]) {
    const strip = $('#strip-' + id);
    const meter = strip.querySelector('.meter');
    const fill = strip.querySelector('.fill');
    meter.style.setProperty('--h', meter.clientHeight + 'px');
    fill.style.height = meterHeight(db) + '%';
  }
  if (modalTick) modalTick(m);
}

function renderPads() {
  const box = $('#pads');
  if (box.children.length !== state.pads.length) {
    box.innerHTML = '';
    state.pads.forEach((_, i) => { const b = el('button', 'pad'); b.onclick = () => send('sb.play', { pad: i }); box.append(b); });
  }
  state.pads.forEach((p, i) => {
    const b = box.children[i];
    b.textContent = p.has ? (p.name || String(i + 1)) : t('sb.empty');
    b.disabled = !p.has;
    b.classList.toggle('playing', p.playing);
  });
}

/* ---------------- Chat ---------------- */

let unread = 0;
function renderChatState() {
  const s = $('#chatStatus'); s.innerHTML = '';
  s.append(el('div', '', t('yt') + ': ' + (state.chatYt || t('chat.off'))));
  s.append(el('div', '', t('tt') + ': ' + (state.chatTt || t('chat.off'))));
  $('#chatBtn').textContent = state.chatOn ? t('chat.disconnect') : t('chat.connect');
  $('#pinned').classList.toggle('hidden', !state.pinned);
  $('#pinnedText').textContent = '📌 ' + (state.pinned || '');
}

function chatNearBottom() { const tab = $('#chat'); return tab.scrollHeight - tab.scrollTop - tab.clientHeight < 80; }
function scrollChat(force) { const tab = $('#chat'); if (force || chatNearBottom()) tab.scrollTop = tab.scrollHeight; }

function addChat(m, bulk) {
  const stick = chatNearBottom();
  const row = el('div', 'msg' + (m.kind !== 'msg' ? ' event' : ''));
  if (m.src === 'yt' || m.src === 'tt') row.append(el('span', 'src ' + m.src, m.src === 'yt' ? 'YT' : 'TT'));
  row.append(el('span', 'who', m.author + (m.kind === 'paid' && m.extra ? ' (' + m.extra + ')' : '')));
  row.append(document.createTextNode(m.text || ''));
  row.onclick = async () => {
    if (await confirmBox(t('chat.pin'), (m.author ? m.author + ': ' : '') + (m.text || ''), t('pin'))) send('pin', { seq: m.seq });
  };
  const list = $('#chatList');
  list.append(row);
  while (list.children.length > 300) list.firstChild.remove();
  if (!bulk) {
    if (stick) scrollChat(true);
    if (!$('#chat').classList.contains('active')) { unread++; $('#chatBadge').textContent = unread; $('#chatBadge').classList.remove('hidden'); }
  }
}

/* ---------------- Dialogs ---------------- */

function keyDialog(d, after) {
  modal((box, close) => {
    box.append(el('h3', '', t('key.title', d.name)));
    box.append(el('p', '', t('key.help', d.name)));
    const row = el('div', 'keyrow');
    const input = el('input'); input.type = 'password'; input.autocomplete = 'off';
    const save = el('button', 'btn on', t('save'));
    save.onclick = async () => {
      if (!input.value.trim()) return;
      const r = await send('key', { id: d.id, key: input.value.trim() });
      input.value = '';
      if (r.ok) { toast(t('key.saved')); close(); if (after) after(); }
    };
    row.append(input, save); box.append(row);
    const a = el('div', 'actions'); const c = el('button', 'btn', t('cancel')); c.onclick = close; a.append(c); box.append(a);
    setTimeout(() => input.focus(), 50);
  });
}

function checkItem(title, help, extra) {
  const row = el('div', 'check');
  const cb = el('input'); cb.type = 'checkbox';
  const body = el('div', 'body'); body.append(el('b', '', title));
  if (help) body.append(el('div', 'note', help));
  if (extra) body.append(extra);
  row.append(cb, body);
  return { row, cb };
}

function checklist() {
  const enabled = state.dests.filter((d) => d.enabled);
  modal((box, close) => {
    box.append(el('h3', '', t('check.title')));
    if (!enabled.length) {
      box.append(el('p', '', t('check.none')));
      const a = el('div', 'actions'); const c = el('button', 'btn', t('ok')); c.onclick = close; a.append(c); box.append(a);
      return;
    }
    box.append(el('p', 'note', t('check.platforms', enabled.map((d) => d.name).join(', '))));
    const checks = [];
    for (const d of enabled.filter((x) => x.newKeyEachLive)) {
      const kr = el('div', 'keyrow');
      const input = el('input'); input.type = 'password'; input.autocomplete = 'off'; input.placeholder = t('newkey');
      const save = el('button', 'btn on', t('save'));
      kr.append(input, save);
      const item = checkItem(t('check.key', d.name), t('check.keyhelp', d.name), kr);
      save.onclick = async () => {
        if (!input.value.trim()) return;
        const r = await send('key', { id: d.id, key: input.value.trim() });
        input.value = '';
        if (r.ok) { item.cb.checked = true; update(); toast(t('key.saved')); }
      };
      checks.push(item); box.append(item.row);
    }
    const meter = el('div', 'hmeter'); const bar = el('div'); meter.append(bar);
    const mic = checkItem(t('check.mic'), t('check.michelp'), meter); checks.push(mic); box.append(mic.row);
    const sceneName = state.scenes[state.scene] || t('unknown');
    const scene = checkItem(t('check.scene'), t('check.scenehelp', sceneName)); checks.push(scene); box.append(scene.row);
    modalTick = (m) => {
      const h = meterHeight(m.mic);
      bar.style.width = h + '%';
      bar.style.background = m.mic > -6 ? '#ff5c5c' : (m.mic > -20 ? '#f5b942' : '#3ddc84');
    };

    const a = el('div', 'actions');
    const c = el('button', 'btn', t('cancel')); c.onclick = close;
    const go = el('button', 'btn go', t('check.go'));
    const update = () => { go.disabled = !checks.every((x) => x.cb.checked); };
    checks.forEach((x) => { x.cb.onchange = update; });
    go.onclick = async () => {
      close();
      const r = await send('golive');
      if (!r.ok && !r.error) toast(t('err', '?'), true);
    };
    a.append(c, go); box.append(a);
    update();
  });
}

/* ---------------- Wiring ---------------- */

document.querySelectorAll('#tabs button').forEach((b) => {
  b.onclick = () => {
    document.querySelectorAll('#tabs button').forEach((x) => x.classList.toggle('active', x === b));
    document.querySelectorAll('.tab').forEach((x) => x.classList.toggle('active', x.id === b.dataset.tab));
    if (b.dataset.tab === 'chat') { unread = 0; $('#chatBadge').classList.add('hidden'); scrollChat(true); }
  };
});
$('#goLive').onclick = () => { if (state) checklist(); };
$('#stopAll').onclick = async () => { if (await confirmBox(t('stop.title'), t('stop.text'), t('stop.yes'), 'danger')) send('stopall'); };
$('#recBtn').onclick = () => send('record', { on: !state.recording });
$('#testBtn').onclick = () => send('test', { on: !state.testing });
$('#noise').onchange = (e) => send('noise', { on: e.target.checked });
$('#duck').onchange = (e) => send('duck', { on: e.target.checked });
$('#sbStop').onclick = () => send('sb.stop');
$('#unpin').onclick = () => send('unpin');
$('#chatBtn').onclick = () => send('chat', { on: !state.chatOn });
$('#fullBtn').onclick = () => {
  if (document.fullscreenElement) document.exitFullscreen();
  else document.documentElement.requestFullscreen({ navigationUI: 'hide' }).catch(() => {});
  keepAwake();
};
setupStrip('mic', 'mic', 'volume', 'mute');
setupStrip('desktop', 'desktop', 'volume', 'mute');
setupStrip('sb', 'sb', 'sb.master', 'sb.mute');

// Keep the tablet screen on during the live (works where the browser allows it).
let wakeLock = null;
async function keepAwake() {
  try { if ('wakeLock' in navigator && !wakeLock) { wakeLock = await navigator.wakeLock.request('screen'); wakeLock.onrelease = () => { wakeLock = null; }; } } catch (e) { /* needs https on some browsers */ }
}
document.addEventListener('visibilitychange', () => { if (document.visibilityState === 'visible') keepAwake(); });
document.addEventListener('click', keepAwake, { once: true });

// Timers in the top bar tick every second even between PC updates.
setInterval(() => { if (state) { renderChips(); } }, 1000);

applyTexts();
connect();
