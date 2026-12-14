// common page provides shared session, api, alert, and page helpers.

const CFG0 = window.SP_CONFIG || {};
const TOKEN_KEY = CFG0.tokenKey || 'sp_token';
const API_BASE = (CFG0.apiBase || '').replace(/\/+$/, '');
const Session = {
  get token() { return localStorage.getItem(TOKEN_KEY) || ''; },
  set(r) { localStorage.setItem(TOKEN_KEY, r.token); },
  clear() { localStorage.removeItem(TOKEN_KEY); },
  promptedKey(sid) { return 'sp_profile_prompted_' + sid; }
};

// esc function converts text to safe html so it displays as text instead of markup.
function esc(s) {
  const d = document.createElement('div');
  d.textContent = s == null ? '' : String(s);
  return d.innerHTML;
}
// initials function returns the first letters used in the profile avatar.
function initials(name) {
  const p = String(name || '?').trim().split(/\s+/);
  return ((p[0] || '?')[0] + (p.length > 1 ? p[p.length - 1][0] : '')).toUpperCase();
}
// timeago function formats a timestamp as a short time-ago label.
function timeAgo(ts) {
  const s = Math.max(0, Math.floor(Date.now() / 1000 - ts));
  if (s < 10) return 'just now';
  if (s < 60) return s + 's ago';
  if (s < 3600) return Math.floor(s / 60) + 'm ago';
  if (s < 86400) return Math.floor(s / 3600) + 'h ago';
  return new Date(ts * 1000).toLocaleDateString();
}


// toast function shows a short status message on the current page.
function toast(msg, kind, title) {
  let box = document.getElementById('toasts');
  if (!box) { box = document.createElement('div'); box.id = 'toasts'; box.className = 'toasts'; document.body.appendChild(box); }
  const ico = { good: '✅', bad: '⚠️', info: '🔔' }[kind || 'good'] || '✅';
  const t = document.createElement('div');
  t.className = 'toast ' + (kind || 'good');
  t.innerHTML = '<div class="t-ico">' + ico + '</div><div>' + (title ? '<b>' + esc(title) + '</b>' : '') + '<span>' + esc(msg) + '</span></div>';
  box.appendChild(t);
  setTimeout(() => { t.style.transition = '.3s'; t.style.opacity = '0'; setTimeout(() => t.remove(), 300); }, 4500);
}


// api function sends a request to the server and returns its response.
async function api(path, data) {
  try {
    const opt = { headers: { 'X-Token': Session.token } };
    if (data !== undefined) {
      opt.method = 'POST';
      opt.headers['Content-Type'] = 'application/json';
      opt.body = JSON.stringify(data);
    }
    const r = await fetch(API_BASE + path, opt);
    const j = await r.json();
    if (j.auth === false && !/\/api\/(login|register|suggest)/.test(path)) {
      Session.clear();
      if (!/(^|\/)(index\.html)?$/.test(location.pathname)) location.href = 'index.html';
    }
    return j;
  } catch (e) {
    return { ok: false, error: 'Cannot reach the server. Is StudyPilot.exe --web running?' };
  }
}


// requirerole function checks the session role before allowing access to the page.
async function requireRole(role) {
  if (!Session.token) { location.replace('index.html'); return null; }
  const me = await api('/api/me');
  if (!me.ok) { Session.clear(); location.replace('index.html'); return null; }
  if (me.role !== role) { Session.clear(); location.replace('index.html'); return null; }
  return me;
}
// logout function ends the current session and clears its saved state.
async function logout() {
  await api('/api/logout', {});
  Session.clear();
  location.href = 'index.html';
}


// connectevents function opens a live event connection and returns a way to close it.
function connectEvents(onEvent, onStatus) {
  let es = null, closed = false;
// open function opens the requested page control or connection.
  function open() {
    if (closed) return;
    es = new EventSource(API_BASE + '/api/events?token=' + encodeURIComponent(Session.token));
    es.onopen = () => onStatus && onStatus(true);
    es.onerror = () => { onStatus && onStatus(false); };
    es.onmessage = e => { try { onEvent(JSON.parse(e.data)); } catch (_) {} };
  }
  open();
  return { close() { closed = true; if (es) es.close(); } };
}


// beep function plays a short sound for an important live update.
function beep() {
  try {
    const ctx = new (window.AudioContext || window.webkitAudioContext)();
    const o = ctx.createOscillator(), g = ctx.createGain();
    o.type = 'sine'; o.frequency.value = 880;
    g.gain.setValueAtTime(0.0001, ctx.currentTime);
    g.gain.exponentialRampToValueAtTime(0.18, ctx.currentTime + 0.02);
    g.gain.exponentialRampToValueAtTime(0.0001, ctx.currentTime + 0.35);
    o.connect(g); g.connect(ctx.destination); o.start(); o.stop(ctx.currentTime + 0.36);
  } catch (_) {}
}


// openmodal function shows the requested dialog window.
function openModal(id) { document.getElementById(id).classList.add('open'); }
// closemodal function hides the requested dialog window.
function closeModal(id) { document.getElementById(id).classList.remove('open'); }
document.addEventListener('click', e => {
  if (e.target.classList && e.target.classList.contains('overlay')) e.target.classList.remove('open');
  document.querySelectorAll('.menu.open').forEach(m => { if (!m.parentElement.contains(e.target)) m.classList.remove('open'); });
});