// ===== show / hide password: adds an eye button to every password box on the page =====
(function () {
  var EYE = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M1 12s4-7 11-7 11 7 11 7-4 7-11 7S1 12 1 12z"/><circle cx="12" cy="12" r="3"/><path class="slash" d="M3 3l18 18"/></svg>';
  function wrap(inp) {
    if (inp.dataset.pw) return;
    inp.dataset.pw = '1';
    var w = document.createElement('div'); w.className = 'pw-wrap';
    inp.parentNode.insertBefore(w, inp); w.appendChild(inp);
    var b = document.createElement('button');
    b.type = 'button'; b.className = 'pw-eye'; b.innerHTML = EYE;
    b.setAttribute('aria-label', 'Show password'); b.title = 'Show password';
    b.addEventListener('mousedown', function (e) { e.preventDefault(); });   // keep focus + caret in the box
    b.addEventListener('click', function () {
      var show = inp.type === 'password';
      inp.type = show ? 'text' : 'password';
      b.classList.toggle('on', show);
      var t = show ? 'Hide password' : 'Show password';
      b.setAttribute('aria-label', t); b.title = t;
      inp.focus();
    });
    w.appendChild(b);
  }
  function init() { document.querySelectorAll('input[type="password"]').forEach(wrap); }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', init); else init();
})();
