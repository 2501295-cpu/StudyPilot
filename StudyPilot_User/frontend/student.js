// student page loads tasks and updates the student dashboard.

let ME = null, DATA = null, FILTER = 'priority', SEARCH_IDS = null, ANN = [], UNREAD = 0;

(async function () {
  ME = await requireRole('student');
  if (!ME) return;

  mName.textContent = ME.name; mUser.textContent = '@' + ME.username;
  avatar.textContent = initials(ME.name);
  heroName.textContent = (ME.name || ME.username).split(' ')[0];
  heroDate.textContent = new Date().toLocaleDateString(undefined, { weekday: 'long', year: 'numeric', month: 'long', day: 'numeric' });


  avatar.onclick = () => userMenu.classList.toggle('open');
  bellBtn.onclick = () => { bellMenu.classList.toggle('open'); UNREAD = 0; drawBell(); };
  logoutBtn.onclick = logout;
  profileBtn.onclick = () => { userMenu.classList.remove('open'); openModal('profileModal'); };
  addTaskBtn.onclick = () => openModal('taskModal');
  addCourseBtn.onclick = () => openModal('courseModal');


  filterSeg.querySelectorAll('button').forEach(b => b.onclick = () => {
    filterSeg.querySelectorAll('button').forEach(x => x.classList.remove('active'));
    b.classList.add('active'); FILTER = b.dataset.f; drawTasks();
  });
  let deb;
  searchBox.oninput = () => {
    clearTimeout(deb);
    deb = setTimeout(async () => {
      const q = searchBox.value.trim();
      if (!q) { SEARCH_IDS = null; drawTasks(); return; }
      const r = await api('/api/search?q=' + encodeURIComponent(q));
      SEARCH_IDS = r.ok ? r.results.map(x => x.id) : null; drawTasks();
    }, 250);
  };


  taskForm.onsubmit = async e => {
    e.preventDefault();
    const r = await api('/api/task/add', { courseID: tCourse.value, title: tTitle.value.trim(), deadline: tDeadline.value, hours: parseFloat(tHours.value), difficulty: +tDiff.value });
    if (!r.ok) return toast(r.error, 'bad');
    toast('Task added'); taskForm.reset(); closeModal('taskModal'); load();
  };
  deadlineForm.onsubmit = async e => {
    e.preventDefault();
    const r = await api('/api/task/deadline', { id: +deadlineTaskId.value, deadline: deadlineDate.value });
    if (!r.ok) return toast(r.error, 'bad');
    toast('Deadline updated; an email notification is on its way');
    FILTER = 'priority';
    filterSeg.querySelectorAll('button').forEach(b => b.classList.toggle('active', b.dataset.f === FILTER));
    deadlineForm.reset(); closeModal('deadlineModal'); load();
  };
  courseForm.onsubmit = async e => {
    e.preventDefault();
    const r = await api('/api/course/add', { id: cId.value.trim(), name: cName.value.trim(), credits: +cCred.value, difficulty: +cDiff.value });
    if (!r.ok) return toast(r.error, 'bad');
    toast('Course added'); courseForm.reset(); closeModal('courseModal'); load();
  };
  profileForm.onsubmit = async e => {
    e.preventDefault();
    const r = await api('/api/profile/set', { degree: pDegree.value.trim(), university: pUni.value.trim(), semester: +pSem.value });
    if (!r.ok) return toast(r.error, 'bad');
    localStorage.setItem(Session.promptedKey(ME.sid), '1');
    toast('Profile saved'); closeModal('profileModal');
  };

  const ct = (window.SP_CONFIG || {}).contact || {};
  const digits = String(ct.whatsapp || '').replace(/\D/g, '');
  const intl = digits.startsWith('0') ? '92' + digits.slice(1) : digits;
  ctName.textContent = ctName2.textContent = ct.name || 'Admin';
  ctWa.href = 'https://wa.me/' + intl; ctWaText.textContent = ct.whatsapp || '';
  ctMail.href = 'mailto:' + (ct.email || ''); ctMailText.textContent = ct.email || '';
  ctPhone2.textContent = ct.whatsapp || '';
  msgForm.onsubmit = async e => {
    e.preventDefault();
    msgBtn.disabled = true;
    const r = await api('/api/message/send', { message: msgText.value.trim() });
    msgBtn.disabled = false;
    if (!r.ok) return toast(r.error, 'bad');
    toast('Your message was sent to ' + (ct.name || 'the admin')); msgText.value = '';
  };

  undoBtn.onclick = async () => { const r = await api('/api/task/undo', {}); toast(r.ok ? 'Task restored' : r.error, r.ok ? 'good' : 'bad'); load(); };
  prioBtn.onclick = async () => { const r = await api('/api/email/priority', {}); toast(r.ok ? 'Priority list sent to your email' : r.error, r.ok ? 'good' : 'bad'); };
  remBtn.onclick = async () => { const r = await api('/api/email/reminders', {}); toast(r.ok ? 'Reminder check started' : r.error, r.ok ? 'good' : 'bad'); };


  connectEvents(onLive, ok => {
    live.className = 'live ' + (ok ? 'on' : 'off');
    live.lastElementChild.textContent = ok ? 'live' : 'reconnecting…';
  });
  const ann = await api('/api/announcements');
  if (ann.ok) { ANN = ann.items.reverse(); drawBell(); }

  load();
})();

// onlive function updates the page when a live server event arrives.
function onLive(ev) {
  if (ev.type === 'announcement') {
    ANN.unshift({ ts: ev.ts, text: ev.text, direct: ev.target > 0 });
    UNREAD++; drawBell(); beep();
    toast(ev.text, 'info', ev.target > 0 ? '💬 Message from Admin' : '📢 Announcement');
  } else if (ev.type === 'kicked') {
    toast(ev.text, 'bad', 'Signed out');
    Session.clear(); setTimeout(() => location.href = 'index.html', 1800);
  }
}
// drawbell function refreshes admin messages and their unread count.
function drawBell() {
  bellCount.textContent = UNREAD; bellCount.classList.toggle('hidden', UNREAD === 0);
  bellMenu.innerHTML = ANN.length ? ANN.map(a =>
    '<div class="bell-item">' + (a.direct ? '💬 ' : '📢 ') + esc(a.text) + '<small>' + timeAgo(a.ts) + (a.direct ? ' · sent to you' : ' · everyone') + '</small></div>').join('')
    : '<div class="empty">No messages yet</div>';
}

// load function loads the latest data needed to refresh the page.
async function load() {
  const d = await api('/api/dashboard');
  if (!d.ok) { if (d.auth !== false) toast(d.error, 'bad'); return; }
  DATA = d;
  const activeTasks = d.tasks.filter(t => !t.completed);
  const overdueCount = activeTasks.filter(isOverdueTask).length;
  const rankedTasks = activeTasks.filter(isPriorityEligible)
    .sort((a, b) => (b.score - a.score) || (a.id - b.id));
  sPending.textContent = d.stats.pending; sDone.textContent = d.stats.done;
  sOverdue.textContent = d.stats.overdue; sHours.textContent = (+d.stats.hoursLeft).toFixed(1);
  progressText.textContent = d.stats.total ? d.stats.done + ' of ' + d.stats.total + ' completed' : '';


  if (rankedTasks.length) {
    const r = rankedTasks[0];
    const st = r.daysLeft === 0 ? '<span style="background:rgba(251,113,133,.25)">DUE TODAY</span>'
      : '<span>' + r.daysLeft + ' days left</span>';
    priorityCard.innerHTML = '<div class="eyebrow">⚡ Do this first</div><div class="title">' + esc(r.title) + '</div>' +
      '<div class="meta"><span>📚 ' + esc(r.courseID) + '</span><span>📅 ' + esc(r.deadline) + '</span><span>⏱ ' + (+r.remainingHours).toFixed(1) + 'h left</span>' + st + '</div>' +
      '<div class="scorebar"><i style="width:' + Math.min(100, r.score) + '%"></i></div><div class="sub" style="margin-top:8px">Priority score ' + (+r.score).toFixed(1) + ' / 100</div>';
  } else if (overdueCount > 0) {
    priorityCard.innerHTML = '<div class="eyebrow">⚠️ Deadline attention</div><div class="title">Overdue tasks need new deadlines</div>' +
      '<p class="sub">Your ' + overdueCount + ' overdue task(s) remain on the board, but are not ranked until their deadlines are extended. Find and edit them in the Overdue filter.</p>';
  } else if (activeTasks.length > 0) {
    priorityCard.innerHTML = '<div class="eyebrow">⚠️ Priority unavailable</div><div class="title">Pending tasks need valid deadlines and scores</div>' +
      '<p class="sub">They remain on the board, but cannot be ranked until their deadline and priority score are valid.</p>';
  } else {
    priorityCard.innerHTML = '<div class="eyebrow">⚡ Do this first</div><div class="title">All clear 🎉</div><p class="sub">No pending tasks. Add a new one when you are ready.</p>';
  }


  courseList.innerHTML = d.courses.length ? d.courses.map(c =>
    '<div class="course-item"><div class="code">' + esc(c.id.slice(0, 5)) + '</div><div><b>' + esc(c.name) + '</b><small>' + c.credits + ' credits · ' + ['', 'Easy', 'Medium', 'Hard'][c.difficulty] + '</small></div></div>').join('')
    : '<div class="empty">No courses yet.<br>Add your first one!</div>';
  tCourse.innerHTML = d.courses.length ? d.courses.map(c => '<option value="' + esc(c.id) + '">' + esc(c.id) + ' — ' + esc(c.name) + '</option>').join('') : '<option value="">Add a course first</option>';


  pDegree.value = d.profile.degree || ''; pUni.value = d.profile.university || ''; pSem.value = d.profile.semester || '';


  deletedList.innerHTML = d.undo.count ? '<div class="sub" style="margin-bottom:6px">Recently deleted</div>' +
    d.undo.items.map(i => '<div class="undo-item"><span>' + esc(i.title) + '</span><span class="badge gray">' + esc(i.courseID) + '</span></div>').join('') : '';
  drawTasks();
}

// drawtasks function refreshes the task table using the current data and filter.
function drawTasks() {
  if (!DATA) return;
  let list = DATA.tasks.slice();
  if (SEARCH_IDS) list = list.filter(t => SEARCH_IDS.includes(t.id));
  if (FILTER === 'pending') list = list.filter(t => !t.completed);
  if (FILTER === 'overdue') list = list.filter(isOverdueTask);
  if (FILTER === 'done') list = list.filter(t => t.completed);
  if (FILTER === 'priority') {
    list = list.filter(isPriorityEligible);
    list.sort((a, b) => (b.score - a.score) || (a.id - b.id));
  }
  if (FILTER === 'deadline') list.sort((a, b) => (a.completed - b.completed) || (a.daysLeft - b.daysLeft));
  taskBody.innerHTML = list.length ? list.map(t => {
    const course = DATA.courses.find(c => c.id === t.courseID);
    const courseLabel = course ? t.courseID + ' - ' + course.name : t.courseID;
    let badge;
    if (t.completed) badge = '<span class="badge green">DONE</span>';
    else if (t.daysLeft === -9999) badge = '<span class="badge gray">no date</span>';
    else if (t.daysLeft < 0) badge = '<span class="badge red">OVERDUE ' + (-t.daysLeft) + 'd</span>';
    else if (t.daysLeft === 0) badge = '<span class="badge red">TODAY</span>';
    else if (t.daysLeft <= 3) badge = '<span class="badge amber">' + t.daysLeft + 'd left</span>';
    else badge = '<span class="badge gray">' + t.daysLeft + 'd left</span>';
    const overdue = isOverdueTask(t);
    const act = t.completed ? '' : '<button class="btn sm ghost" title="' + (overdue ? 'Overdue tasks cannot be marked done' : 'Mark done') + '" ' +
      (overdue ? 'disabled' : 'onclick="markDone(' + t.id + ')"') + '>✔</button> ' +
      '<button class="btn sm ghost" title="Edit deadline" onclick="openDeadlineEditor(' + t.id + ')">✏</button> ' +
      '<button class="btn sm danger" title="Delete" onclick="delTask(' + t.id + ')">✖</button>';
    return '<tr class="' + (t.completed ? 'done' : '') + '"><td><b>' + esc(t.title) + '</b></td><td>' + esc(courseLabel) + '</td><td>' + esc(t.deadline) + '</td><td>' + badge + '</td><td>' + (t.completed || overdue ? '—' : (+t.score).toFixed(1)) + '</td><td style="white-space:nowrap">' + act + '</td></tr>';
  }).join('') : '<tr><td colspan="6" class="empty">' + (FILTER === 'priority' ? 'No pending tasks with valid deadlines and priority scores to rank.' : 'Nothing here yet.') + '</td></tr>';
}

// isoverduetask function checks whether the task is past its deadline.
function isOverdueTask(task) {
  return !task.completed && task.daysLeft !== -9999 && task.daysLeft < 0;
}

// ispriorityeligible function checks whether a pending task can be ranked by priority.
function isPriorityEligible(task) {
  return !task.completed && Number.isFinite(task.daysLeft) && task.daysLeft >= 0 &&
    Number.isFinite(task.score) && task.score >= 0 && task.score <= 100;
}

// opendeadlineeditor function opens the form for changing a task deadline.
function openDeadlineEditor(id) {
  const task = DATA && DATA.tasks.find(t => t.id === id);
  if (!task) return toast('Task not found', 'bad');
  const previous = new Date(task.deadline + 'T00:00:00Z');
  if (Number.isNaN(previous.getTime())) return toast('This task has an invalid current deadline', 'bad');
  previous.setUTCDate(previous.getUTCDate() + 1);
  if (previous.getUTCFullYear() > 2100) return toast('No supported deadline can follow this task deadline', 'bad');
  deadlineTaskId.value = task.id;
  deadlineDate.max = '2100-12-31';
  deadlineDate.min = previous.toISOString().slice(0, 10);
  deadlineDate.value = '';
  openModal('deadlineModal');
}

// markdone function marks the selected task as completed and refreshes the task list.
async function markDone(id) { const r = await api('/api/task/complete', { id }); toast(r.ok ? 'Nice work! Marked as done' : r.error, r.ok ? 'good' : 'bad'); load(); }
// deltask function deletes the selected task and refreshes the task list.
async function delTask(id) { if (!confirm('Delete this task? (you can undo it)')) return; const r = await api('/api/task/delete', { id }); toast(r.ok ? 'Task deleted' : r.error, r.ok ? 'good' : 'bad'); load(); }