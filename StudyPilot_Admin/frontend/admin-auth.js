// admin-auth page checks the admin session before opening the console.

(async function () {
  if (Session.token) {
    const me = await api('/api/me');
    if (me.ok && me.role === 'admin') return (location.href = 'admin.html');
    Session.clear();
  }
  document.getElementById('loginForm').onsubmit = async e => {
    e.preventDefault();
    const btn = document.getElementById('liBtn'), msg = document.getElementById('liMsg');
    btn.disabled = true; msg.textContent = '';
    const r = await api('/api/login', { username: liUser.value.trim(), password: liPass.value });
    btn.disabled = false;
    if (!r.ok) { msg.textContent = '⚠ ' + r.error; return; }
    if (r.role !== 'admin') {
      await fetch(API_BASE + '/api/logout', { method: 'POST', headers: { 'X-Token': r.token, 'Content-Type': 'application/json' }, body: '{}' }).catch(() => {});
      msg.textContent = '⚠ This is the admin panel. Students please use the student site (/student/).';
      return;
    }
    Session.set(r);
    location.href = 'admin.html';
  };
})();