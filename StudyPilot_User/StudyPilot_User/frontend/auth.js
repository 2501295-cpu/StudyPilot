// ============ Login / Register page ============
(async function () {
  // already logged in? ask the server, then jump to the right place
  if (Session.token) {
    const me = await api('/api/me');
    if (me.ok && me.role === 'student') return goHome(me);
    Session.clear();
  }

  const views = ['gate', 'login', 'register', 'forgot'];
  function show(name) {
    views.forEach(v => document.getElementById('v-' + v).classList.toggle('hidden', v !== name));
    history.replaceState(null, '', name === 'gate' ? location.pathname : '#' + name);
    document.dispatchEvent(new CustomEvent('sp:view', { detail: name }));
  }
  document.querySelectorAll('[data-go]').forEach(b => b.addEventListener('click', e => { e.preventDefault(); show(b.dataset.go); }));
  show(views.includes(location.hash.slice(1)) ? location.hash.slice(1) : 'gate');

  function goHome(r) {
    if (!r.hasProfile && !localStorage.getItem(Session.promptedKey(r.sid))) location.href = 'profile.html';
    else location.href = 'student.html';
  }

  // ----- login -----
  document.getElementById('loginForm').onsubmit = async e => {
    e.preventDefault();
    const btn = document.getElementById('liBtn'), msg = document.getElementById('liMsg');
    btn.disabled = true; msg.textContent = '';
    const r = await api('/api/login', { username: liUser.value.trim(), password: liPass.value });
    btn.disabled = false;
    if (!r.ok) { msg.textContent = '⚠ ' + r.error; return; }
    if (r.role !== 'student') {
      await fetch(API_BASE + '/api/logout', { method: 'POST', headers: { 'X-Token': r.token, 'Content-Type': 'application/json' }, body: '{}' }).catch(() => {});
      msg.textContent = '⚠ This is the student site. Admins please use the admin panel.';
      return;
    }
    Session.set(r);
    goHome(r);
  };

  // ----- username suggestions -----
  let deb;
  rgName.oninput = () => {
    clearTimeout(deb);
    deb = setTimeout(async () => {
      const name = rgName.value.trim();
      if (name.length < 2) { rgSugg.innerHTML = ''; return; }
      const r = await api('/api/suggest?name=' + encodeURIComponent(name));
      rgSugg.innerHTML = (r.suggestions || []).map(s => '<button type="button" class="chip" data-u="' + esc(s) + '">⚡ ' + esc(s) + '</button>').join('');
      rgSugg.querySelectorAll('.chip').forEach(c => c.onclick = () => { rgUser.value = c.dataset.u; });
    }, 350);
  };

  // ----- password strength -----
  rgPass.oninput = () => {
    const p = rgPass.value;
    let n = 0;
    if (p.length >= 8) n++; if (/[A-Z]/.test(p)) n++; if (/[a-z]/.test(p)) n++; if (/\d/.test(p)) n++; if (/[^A-Za-z0-9]/.test(p)) n++;
    rgMeter.style.width = (n * 20) + '%';
    rgMeter.style.background = n <= 2 ? 'var(--bad)' : n < 5 ? 'var(--warn)' : 'var(--good)';
  };

  // ----- register -> straight to the "create profile?" page -----
  document.getElementById('registerForm').onsubmit = async e => {
    e.preventDefault();
    const btn = document.getElementById('rgBtn'), msg = document.getElementById('rgMsg');
    btn.disabled = true; msg.className = 'msg'; msg.textContent = '';
    const r = await api('/api/register', {
      name: rgName.value.trim(), username: rgUser.value.trim(),
      email: rgEmail.value.trim(), password: rgPass.value
    });
    btn.disabled = false;
    if (!r.ok) { msg.textContent = '⚠ ' + r.error; return; }
    if (!r.token) { msg.className = 'msg ok'; msg.textContent = '✔ Account created! Please login.'; show('login'); return; }
    Session.set(r);
    msg.className = 'msg ok'; msg.textContent = '✔ Account created! Taking you in…';
    setTimeout(() => location.href = 'profile.html', 600);
  };
})();
