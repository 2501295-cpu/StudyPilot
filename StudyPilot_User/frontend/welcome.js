// welcome page builds and controls the introduction screen.


(function () {
  var root = document.documentElement;
  try { if (localStorage.getItem('sp_student_token')) return; } catch (e) {}
  root.classList.add('sp-wlock');

  var GREET = 'Assalamualaikum';
  var FLOAT = ['📚', '✏️', '🚀', '⭐', '🎯', '💡', '📝', '🔥', '🧠'];

// build function creates the requested output from the available data.
  function build() {
    var el = document.createElement('div');
    el.className = 'spw';
    el.setAttribute('role', 'dialog'); el.setAttribute('aria-modal', 'true'); el.setAttribute('aria-label', 'Welcome to StudyPilot');
    var floats = '';
    for (var i = 0; i < 14; i++) {
      floats += '<i style="left:' + (Math.random() * 96).toFixed(1) + '%;font-size:' + (16 + Math.random() * 18 | 0) + 'px;animation-duration:' +
        (9 + Math.random() * 9).toFixed(1) + 's;animation-delay:-' + (Math.random() * 14).toFixed(1) + 's">' + FLOAT[i % FLOAT.length] + '</i>';
    }
    el.innerHTML =
      '<div class="spw-bg">' + floats + '</div>' +
      '<div class="spw-card">' +
        '<div class="spw-title">Welcome to <span>StudyPilot</span> 🚀</div>' +
        '<div class="spw-type" id="spwType" aria-live="polite"></div>' +
        '<div class="spw-dis">' +
          '<h2>📜 About StudyPilot</h2>' +
          '<p class="lead">Your calm study command-centre. Add your courses and tasks, and StudyPilot works out what deserves your attention first, so you stop guessing and start finishing.</p>' +
          '<ul class="spw-feat">' +
            '<li style="animation-delay:.2s"><b>⚡ Smart priorities</b>Tasks ranked by deadline &amp; importance.</li>' +
            '<li style="animation-delay:.3s"><b>📚 Mission board</b>Courses, tasks, undo &amp; profile.</li>' +
            '<li style="animation-delay:.4s"><b>🤖 AI study coach</b>Advice that knows your workload.</li>' +
            '<li style="animation-delay:.5s"><b>🔔 Reminders</b>Deadline alerts &amp; admin updates.</li>' +
          '</ul>' +
          '<div class="spw-note"><span>⚠️</span><div><b>Disclaimer:</b> StudyPilot is a study-planning aid. Priorities and AI suggestions are guidance only and can be wrong, so always double-check important deadlines with your teacher or institution. Keep your password private.</div></div>' +
          '<label class="spw-agree"><input type="checkbox" id="spwAgree"><span class="box">✓</span><span>I have read this and I\'m ready to fly 🛫</span></label>' +
          '<button class="spw-go" id="spwGo" type="button" disabled>Let\'s go! →</button>' +
        '</div>' +
      '</div>' +
      '<canvas id="spwCv"></canvas>';
    document.body.appendChild(el);

    var typeEl = el.querySelector('#spwType'), agree = el.querySelector('#spwAgree'), go = el.querySelector('#spwGo');

    var n = 0;
    (function typeNext() {
      typeEl.textContent = GREET.slice(0, ++n) + (n >= GREET.length ? ' — welcome, student! ✨' : '');
      if (n < GREET.length) setTimeout(typeNext, 85);
    })();

    agree.addEventListener('change', function () {
      go.disabled = !agree.checked; go.classList.toggle('ready', agree.checked); if (agree.checked) confetti(22);
    });
    go.addEventListener('click', function () {
      if (go.disabled) return;
      confetti(90);
      el.classList.add('out'); root.classList.remove('sp-wlock');
      setTimeout(function () { el.remove(); }, 700);
    });


    var cv = el.querySelector('#spwCv'), cx = cv.getContext('2d'), parts = [], running = false;
// fit function shortens text with an ellipsis so it fits the output column.
    function fit() { cv.width = innerWidth; cv.height = innerHeight; }
    fit(); addEventListener('resize', fit);
// confetti function shows a short animation after the welcome step completes.
    function confetti(count) {
      var cols = ['#7c5cff', '#22d3ee', '#fbbf24', '#34d399', '#fb7185', '#ffffff'];
      for (var i = 0; i < count; i++) parts.push({
        x: cv.width / 2 + (Math.random() - .5) * 120, y: cv.height * .55, vx: (Math.random() - .5) * 13, vy: -6 - Math.random() * 11,
        s: 5 + Math.random() * 6, r: Math.random() * 6, vr: (Math.random() - .5) * .4, c: cols[i % cols.length], life: 1
      });
      if (!running) { running = true; requestAnimationFrame(step); }
    }
// step function moves the welcome screen to the selected step.
    function step() {
      cx.clearRect(0, 0, cv.width, cv.height);
      parts = parts.filter(function (p) { return p.life > 0 && p.y < cv.height + 20; });
      parts.forEach(function (p) {
        p.vy += .38; p.x += p.vx; p.y += p.vy; p.vx *= .99; p.r += p.vr; p.life -= .008;
        cx.save(); cx.translate(p.x, p.y); cx.rotate(p.r); cx.globalAlpha = Math.max(0, p.life); cx.fillStyle = p.c;
        cx.fillRect(-p.s / 2, -p.s / 3, p.s, p.s * .6); cx.restore();
      });
      if (parts.length) requestAnimationFrame(step); else running = false;
    }
  }

  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', build); else build();
})();