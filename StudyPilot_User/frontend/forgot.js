// forgot page verifies a one-time code and resets the student password.

(function () {
// $ function returns the page element that matches the supplied id.
  const $ = id => document.getElementById(id);
  if (!$('v-forgot')) return;
  let timer = null, deadline = 0, total = 60, expired = false, busy = false;
  const ctx = { user: '', email: '', token: '' };


  const wrap = $('fpBoxes'), boxes = [];
  for (let i = 0; i < 6; i++) {
    const b = document.createElement('input');
    b.type = 'text'; b.inputMode = 'numeric'; b.maxLength = 1; b.className = 'otp-box';
    b.autocomplete = i === 0 ? 'one-time-code' : 'off';
    b.setAttribute('aria-label', 'OTP digit ' + (i + 1));
    wrap.appendChild(b); boxes.push(b);
  }
// code function returns the one-time code entered by the student.
  const code = () => boxes.map(b => b.value).join('');
// clearboxes function clears the one-time code input boxes.
  const clearBoxes = () => boxes.forEach(b => { b.value = ''; b.classList.remove('filled'); });
// lockboxes function prevents code input after the reset timer expires.
  const lockBoxes = lock => boxes.forEach(b => { b.disabled = lock; });
  boxes.forEach((b, i) => {
    b.addEventListener('input', () => {
      b.value = b.value.replace(/\D/g, '').slice(-1);
      b.classList.toggle('filled', !!b.value);
      if (b.value && i < 5) boxes[i + 1].focus();
      if (code().length === 6) verify();
    });
    b.addEventListener('keydown', e => {
      if (e.key === 'Backspace' && !b.value && i > 0) { boxes[i - 1].value = ''; boxes[i - 1].classList.remove('filled'); boxes[i - 1].focus(); }
      else if (e.key === 'ArrowLeft' && i > 0) boxes[i - 1].focus();
      else if (e.key === 'ArrowRight' && i < 5) boxes[i + 1].focus();
    });
    b.addEventListener('focus', () => b.select());
    b.addEventListener('paste', e => {
      e.preventDefault();
      const d = ((e.clipboardData || window.clipboardData).getData('text') || '').replace(/\D/g, '').slice(0, 6);
      if (!d) return;
      d.split('').forEach((ch, k) => { boxes[k].value = ch; boxes[k].classList.add('filled'); });
      boxes[Math.min(d.length, 5)].focus();
      if (d.length === 6) verify();
    });
  });

// setmsg function shows a status message beside the related form.
  function setMsg(id, text, ok) { const m = $(id); m.className = 'msg' + (ok ? ' ok' : ''); m.textContent = text || ''; }
// setstep function shows the selected step in the password reset flow.
  function setStep(n) {
    ['fp1', 'fp2', 'fp3'].forEach((id, k) => $(id).classList.toggle('hidden', k !== n - 1));
    document.querySelectorAll('#fpSteps i').forEach((el, k) => el.classList.toggle('on', k < n));
    const first = { 1: $('fpUser'), 2: boxes[0], 3: $('fpPass') }[n];
    if (first && !first.disabled) setTimeout(() => first.focus(), 60);
  }


// starttimer function starts the countdown for the one-time password reset code.
  function startTimer(sec) {
    total = sec; expired = false;
    deadline = Date.now() + sec * 1000;
    clearInterval(timer);
    $('fpTimer').classList.remove('expired', 'low');
    $('fpResend').classList.add('hidden'); $('fpVerify').classList.remove('hidden');
    lockBoxes(false);
    tick(); timer = setInterval(tick, 250);
  }
// tick function updates the countdown display while the code is valid.
  function tick() {
    const ms = Math.max(0, deadline - Date.now()), left = Math.ceil(ms / 1000);
    $('fpTime').textContent = String(Math.floor(left / 60)).padStart(2, '0') + ':' + String(left % 60).padStart(2, '0');
    $('fpBar').style.width = (ms / (total * 1000) * 100) + '%';
    $('fpTimer').classList.toggle('low', left > 0 && left <= 10);
    if (left === 0) expire();
  }
// expire function ends the one-time code session when its time runs out.
  function expire(text) {
    clearInterval(timer); expired = true;
    $('fpTimer').classList.remove('low'); $('fpTimer').classList.add('expired');
    $('fpTime').textContent = 'Expired'; $('fpBar').style.width = '0%';
    clearBoxes(); lockBoxes(true);
    $('fpVerify').classList.add('hidden'); $('fpResend').classList.remove('hidden');
    setMsg('fpMsg2', text || '⚠ OTP expired. Press Resend to get a new code.');
  }


// sendotp function sends a one-time code to the registered e-mail address.
  async function sendOtp(isResend) {
    if (busy) return;
    busy = true;
    const btn = isResend ? $('fpResend') : $('fpSend'), msgId = isResend ? 'fpMsg2' : 'fpMsg1';
    btn.disabled = true; setMsg(msgId, isResend ? 'Sending a new code…' : '', true);
    const r = await api('/api/forgot/start', { username: ctx.user, email: ctx.email });
    btn.disabled = false; busy = false;
    if (r.ok) {
      $('fpMasked').textContent = r.email || 'your e-mail';
      clearBoxes(); setStep(2); startTimer(r.expiresIn || 60);
      setMsg('fpMsg2', isResend ? '✔ A new OTP was sent. The old one no longer works.' : '', true);
      return;
    }
    if (r.wait) {
      $('fpMasked').textContent = 'your registered e-mail';
      setStep(2); startTimer(r.wait);
      setMsg('fpMsg2', 'A code was already sent. Enter it before the timer ends.', true);
      return;
    }
    setMsg(msgId, '⚠ ' + r.error);
  }
  $('fpForm1').onsubmit = e => {
    e.preventDefault();
    ctx.user = $('fpUser').value.trim(); ctx.email = $('fpEmail').value.trim();
    sendOtp(false);
  };
  $('fpResend').onclick = () => sendOtp(true);
  $('fpChange').onclick = () => { clearInterval(timer); setStep(1); setMsg('fpMsg2', ''); };


// verify function checks the one-time code and allows the next reset step.
  async function verify() {
    if (busy || expired) return;
    const otp = code();
    if (otp.length !== 6) { setMsg('fpMsg2', '⚠ Enter all 6 digits'); return; }
    busy = true; $('fpVerify').disabled = true;
    const r = await api('/api/forgot/verify', { username: ctx.user, otp });
    busy = false; $('fpVerify').disabled = false;
    if (r.ok) {
      clearInterval(timer); ctx.token = r.resetToken;
      setStep(3); setMsg('fpMsg3', '✔ Code verified. Now choose a new password.', true);
      return;
    }
    if (r.expired) { expire('⚠ ' + r.error); return; }
    setMsg('fpMsg2', '⚠ ' + r.error);
    wrap.classList.remove('shake'); void wrap.offsetWidth; wrap.classList.add('shake');
    clearBoxes(); boxes[0].focus();
  }
  $('fpForm2').onsubmit = e => { e.preventDefault(); verify(); };


  $('fpPass').addEventListener('input', () => {
    const p = $('fpPass').value; let n = 0;
    if (p.length >= 8) n++; if (/[A-Z]/.test(p)) n++; if (/[a-z]/.test(p)) n++; if (/\d/.test(p)) n++; if (/[^A-Za-z0-9]/.test(p)) n++;
    $('fpMeter').style.width = (n * 20) + '%';
    $('fpMeter').style.background = n <= 2 ? 'var(--bad)' : n < 5 ? 'var(--warn)' : 'var(--good)';
  });
  $('fpForm3').onsubmit = async e => {
    e.preventDefault();
    const p = $('fpPass').value, p2 = $('fpPass2').value;
    if (p !== p2) { setMsg('fpMsg3', '⚠ The two passwords do not match'); return; }
    if (busy) return;
    busy = true; $('fpSave').disabled = true;
    const r = await api('/api/forgot/reset', { username: ctx.user, resetToken: ctx.token, password: p });
    busy = false; $('fpSave').disabled = false;
    if (r.ok) {
      const user = ctx.user;
      reset();
      $('v-forgot').querySelector('[data-go="login"]').click();
      if ($('liUser')) { $('liUser').value = user; $('liPass').value = ''; $('liPass').focus(); }
      if ($('liMsg')) { $('liMsg').className = 'msg ok'; $('liMsg').textContent = '✔ Password changed! Log in with your new password.'; }
      return;
    }
    if (r.restart) { setStep(1); setMsg('fpMsg1', '⚠ ' + r.error); return; }
    setMsg('fpMsg3', '⚠ ' + r.error);
  };


// reset function saves the new password after the code is verified.
  function reset() {
    clearInterval(timer); expired = false; busy = false; ctx.token = '';
    clearBoxes(); lockBoxes(false);
    ['fpMsg1', 'fpMsg2', 'fpMsg3'].forEach(id => setMsg(id, ''));
    $('fpPass').value = ''; $('fpPass2').value = ''; $('fpMeter').style.width = '0';
    $('fpTimer').classList.remove('expired', 'low');
    $('fpResend').classList.add('hidden'); $('fpVerify').classList.remove('hidden');
    $('fpSend').disabled = false; $('fpVerify').disabled = false; $('fpSave').disabled = false;
    setStep(1);
    if (!$('fpUser').value && $('liUser') && $('liUser').value) $('fpUser').value = $('liUser').value;
  }
  document.addEventListener('sp:view', e => { if (e.detail === 'forgot') reset(); else clearInterval(timer); });
  if (!$('v-forgot').classList.contains('hidden')) reset();
})();