// admin page loads student data and updates the admin dashboard.

let INBOX = [], STUDENTS = [], BASE_TITLE = document.title, UNSEEN = 0, feedFirst = true;
const ICONS = { student_registered: '🆕', student_deleted: '🗑️', login: '🔑', profile: '🎓', task: '📝', done: '✅', course: '📚', announcement: '📣', presence: '🟢', email: '✉️', email_failed: '⚠️', message: '📥', link: '🔗' };

(async function () {
  const me = await requireRole('admin');
  if (!me) return;
  mUser.textContent = '@' + me.username;
  avatar.onclick = () => userMenu.classList.toggle('open');
  logoutBtn.onclick = logout;
  refreshBtn.onclick = () => loadAll(true);
  drawerClose.onclick = () => drawer.classList.remove('open');
  searchBox.oninput = drawStudents;
  document.addEventListener('visibilitychange', () => { if (!document.hidden) { UNSEEN = 0; document.title = BASE_TITLE; } });

  annForm.onsubmit = async e => {
    e.preventDefault();
    const r = await api('/api/admin/announce', { message: annText.value.trim(), target: +annTarget.value });
    if (!r.ok) return toast(r.error, 'bad');
    toast('Message delivered live'); annText.value = '';
  };
  mailForm.onsubmit = async e => {
    e.preventDefault();
    mailBtn.disabled = true;
    const r = await api('/api/admin/email', { to: mailTo.value.trim(), subject: mailSubject.value.trim(), message: mailBody.value });
    mailBtn.disabled = false;
    if (!r.ok) return toast(r.error, 'bad');
    toast(r.count > 1 ? 'Sending ' + r.count + ' e-mails…' : 'Sending e-mail…', 'info', '✉️ E-mail queued');
    mailSubject.value = ''; mailBody.value = ''; if (r.count > 1 || !mailTo.dataset.keep) mailTo.value = '';
  };
  delAllBtn.onclick = async () => {
    if (prompt('This deletes EVERY student and all their data.\nType DELETE ALL to confirm:') !== 'DELETE ALL') return;
    const r = await api('/api/student/deleteall', { confirm: 'DELETE ALL' });
    toast(r.ok ? r.removed + ' students deleted' : r.error, r.ok ? 'good' : 'bad'); loadAll();
  };

  connectEvents(onLive, ok => {
    live.className = 'live ' + (ok ? 'on' : 'off');
    live.lastElementChild.textContent = ok ? 'live' : 'reconnecting…';
    if (ok) loadAll();
  });
})();

// loadall function loads the saved or server data needed by the application.
async function loadAll(manual) {
  const [st, list, act, inb] = await Promise.all([api('/api/admin/stats'), api('/api/students'), api('/api/admin/activity'), api('/api/admin/inbox')]);
  setLinkBadge(!!st.ok);
  if (inb.ok) { INBOX = inb.items; drawInbox(); }
  if (st.ok) { setStat('stStudents', st.students); setStat('stOnline', st.online); setStat('stCourses', st.courses); setStat('stTasks', st.tasks); }
  if (list.ok) { STUDENTS = list.students; drawStudents(); fillTargets(); fillMailList(); }
  if (act.ok && feedFirst) { feedFirst = false; feed.innerHTML = ''; act.items.forEach(i => addFeed(i, false)); if (!act.items.length) feed.innerHTML = '<div class="empty">Waiting for activity…</div>'; }
  if (manual) toast('Refreshed');
}
// setstat function updates a dashboard statistic with its latest value.
function setStat(id, v) {
  const el = document.getElementById(id), b = el.querySelector('b');
  if (b.textContent != v) { b.textContent = v; el.classList.remove('bump'); void el.offsetWidth; el.classList.add('bump'); }
}
let reloadT;
// softreload function refreshes dashboard data without reloading the page.
function softReload() { clearTimeout(reloadT); reloadT = setTimeout(() => loadAll(), 400); }


// onlive function updates the page when a live server event arrives.
function onLive(ev) {
  if (ev.type === 'hello') { setLinkBadge(!!ev.link); return; }
  if (ev.type === 'presence') {
    const s = STUDENTS.find(x => x.sid === ev.sid); if (s) s.online = ev.online;
    drawStudents(); softReload(); return;
  }
  addFeed(ev, true);
  if (ev.type === 'link') { toast(ev.online ? 'Student server connected' : 'Student server disconnected', ev.online ? 'good' : 'bad', '🔗 Link'); setLinkBadge(ev.online); if (ev.online) loadAll(); return; }
  if (DRAWER_SID && ev.sid === DRAWER_SID && drawer.classList.contains('open') && ev.type !== 'presence') {
    clearTimeout(window._drT); window._drT = setTimeout(() => viewStudent(DRAWER_SID, true), 400);
  }
  if (ev.type === 'message') {
    INBOX.push({ ts: ev.ts, sid: ev.sid, name: ev.name, text: ev.msg }); drawInbox();
    toast(ev.msg, 'info', '📥 Message from ' + ev.name); beep(); notifyTab('📥 Message from ' + ev.name);
  }
  if (ev.type === 'email') toast(ev.text, 'good', '✉️ E-mail');
  if (ev.type === 'email_failed') toast(ev.text, 'bad', '✉️ E-mail problem');
  if (ev.type === 'student_registered') {
    if (!STUDENTS.find(x => x.sid === ev.sid))
      STUDENTS.unshift({ sid: ev.sid, name: ev.name, username: ev.username, email: ev.email, online: true, tasks: 0, done: 0, courses: 0, degree: '', university: '', semester: 0, _new: true });
    drawStudents(); fillTargets();
    toast(ev.name + ' (@' + ev.username + ') just created an account', 'info', '🆕 New student');
    beep(); notifyTab('🆕 New student: ' + ev.name);
  }
  softReload();
}
// notifytab function updates the browser tab when new activity arrives.
function notifyTab(t) { if (document.hidden) { UNSEEN++; document.title = '(' + UNSEEN + ') ' + t; } }
// addfeed function adds a new event to the live activity feed.
function addFeed(ev, isNew) {
  const empty = feed.querySelector('.empty'); if (empty) empty.remove();
  const d = document.createElement('div');
  d.className = 'feed-item' + (isNew ? ' new' : '');
  d.innerHTML = '<div class="ico">' + (ICONS[ev.type] || '•') + '</div><div><p>' + esc(ev.text) + '</p><small>' + timeAgo(ev.ts) + '</small></div>';
  feed.insertBefore(d, feed.firstChild);
  if (isNew) setTimeout(() => d.classList.remove('new'), 4000);
  while (feed.children.length > 60) feed.removeChild(feed.lastChild);
}


// drawstudents function refreshes the student table using the latest records.
function drawStudents() {
  const q = searchBox.value.trim().toLowerCase();
  const rows = STUDENTS.filter(s => !q || (s.name + ' ' + s.username + ' ' + s.email).toLowerCase().includes(q));
  studentBody.innerHTML = rows.length ? rows.map(s => {
    const pct = s.tasks ? Math.round(s.done * 100 / s.tasks) : 0;
    const studies = s.degree ? esc(s.degree) + (s.semester ? ' · Sem ' + s.semester : '') : '<span class="badge gray">no profile</span>';
    return '<tr class="' + (s._new ? 'flash' : '') + '"><td><div class="user-cell"><div class="avatar ' + (s.online ? 'on' : '') + '">' + esc(initials(s.name)) + '</div><div><b>' + esc(s.name) + '</b><small>@' + esc(s.username) + ' · #' + s.sid + '</small></div></div></td>' +
      '<td>' + esc(s.email) + '</td><td>' + studies + '</td>' +
      '<td><span class="mini-progress"><i style="width:' + pct + '%"></i></span> <small class="sub">' + s.done + '/' + s.tasks + '</small></td>' +
      '<td style="white-space:nowrap"><button class="btn sm ghost" onclick="viewStudent(' + s.sid + ')">View</button> <button class="btn sm ghost" title="Live message" onclick="msgStudent(' + s.sid + ')">💬</button> <button class="btn sm ghost" title="Send e-mail" onclick="mailStudent(' + s.sid + ')">✉️</button> <button class="btn sm danger" onclick="delStudent(' + s.sid + ')">✖</button></td></tr>';
  }).join('') : '<tr><td colspan="5" class="empty">No students found.</td></tr>';
  STUDENTS.forEach(s => delete s._new);
}
// filltargets function fills the message recipient list with available students.
function fillTargets() {
  const cur = annTarget.value;
  annTarget.innerHTML = '<option value="0">All students</option>' + STUDENTS.map(s => '<option value="' + s.sid + '">' + esc(s.name) + ' (@' + esc(s.username) + ')</option>').join('');
  annTarget.value = STUDENTS.some(s => String(s.sid) === cur) ? cur : '0';
}
// msgstudent function sends a live message to the selected student.
function msgStudent(sid) { annTarget.value = String(sid); annText.focus(); annText.scrollIntoView({ behavior: 'smooth', block: 'center' }); }

// delstudent function deletes the selected student after the admin confirms the action.
async function delStudent(sid) {
  const s = STUDENTS.find(x => x.sid === sid);
  if (!confirm('Delete ' + (s ? s.name : '#' + sid) + ' and ALL their data?')) return;
  const r = await api('/api/student/delete', { target: sid });
  toast(r.ok ? 'Student deleted' : r.error, r.ok ? 'good' : 'bad');
  drawer.classList.remove('open'); loadAll();
}


let DRAWER_SID = 0;
// actfor function runs the selected admin action for a student.
async function actFor(sid, path, data, okMsg) {
  const r = await api('/api/admin/act?target=' + sid + '&p=' + encodeURIComponent(path), data || {});
  toast(r.ok ? okMsg : r.error, r.ok ? 'good' : 'bad');
  if (r.ok) viewStudent(sid, true);
  return r;
}
// drawdata function refreshes the admin dashboard with the latest data.
function drawData(sid, d) {
  const s = d.student, p = d.profile, st = d.stats;
  const rec = d.recommendation;
  return '<dl class="kv"><dt>Degree</dt><dd>' + esc(p.degree || '—') + '</dd><dt>University</dt><dd>' + esc(p.university || '—') + '</dd><dt>Semester</dt><dd>' + (p.semester || '—') + '</dd></dl>' +
    '<div class="stats" style="margin-bottom:16px"><div class="card stat"><b>' + st.pending + '</b><span>Pending</span></div><div class="card stat good"><b>' + st.done + '</b><span>Done</span></div><div class="card stat bad"><b>' + st.overdue + '</b><span>Overdue</span></div><div class="card stat warn"><b>' + (+st.hoursLeft).toFixed(1) + '</b><span>Hours left</span></div></div>' +
    (rec ? '<div class="card" style="padding:12px;margin-bottom:14px"><small class="sub">🎯 Top priority right now</small><br><b>' + esc(rec.title) + '</b> <small class="sub">(' + esc(rec.courseID) + ', ' + esc(rec.deadline) + ')</small></div>' : '') +
    '<h3 style="margin:8px 0">Courses (' + d.courses.length + ')</h3>' +
    (d.courses.length ? d.courses.map(c => '<div class="course-item"><div class="code">' + esc(c.id.slice(0, 5)) + '</div><div><b>' + esc(c.name) + '</b><small>' + c.credits + ' credits · difficulty ' + c.difficulty + '</small></div></div>').join('') : '<div class="sub">No courses</div>') +
    '<h3 style="margin:18px 0 8px">Tasks (' + d.tasks.length + ')</h3>' +
    (d.tasks.length ? d.tasks.map(t => '<div class="undo-item"><span>' + (t.completed ? '✅ ' : '⏳ ') + esc(t.title) + ' <small class="sub">(' + esc(t.courseID) + ', ' + esc(t.deadline) + ', ' + t.remainingHours + 'h)</small></span><span style="white-space:nowrap">' +
      (t.completed ? '' : '<button class="btn sm ghost" title="Mark done" onclick="actFor(' + sid + ',\'/api/task/complete\',{id:' + t.id + '},\'Task completed\')">✔</button> ') +
      '<button class="btn sm danger" title="Delete task" onclick="actFor(' + sid + ',\'/api/task/delete\',{id:' + t.id + '},\'Task deleted\')">✖</button></span></div>').join('') : '<div class="sub">No tasks</div>') +
    '<div class="sub" style="margin-top:8px">Undo stack: ' + d.undo.count + ' deleted task(s)</div>';
}
// viewstudent function opens the selected student details in the admin drawer.
async function viewStudent(sid, silent) {
  DRAWER_SID = sid;
  drawer.classList.add('open');
  if (!silent) drawerBody.innerHTML = '<div class="empty">Loading…</div>';
  const d = await api('/api/admin/student?target=' + sid);
  if (!d.ok) { drawerBody.innerHTML = '<div class="empty">' + esc(d.error) + '</div>'; return; }
  const dataHtml = drawData(sid, d);
  if (silent && document.getElementById('drData')) { document.getElementById('drData').innerHTML = dataHtml; fillTaskCourses(d); return; }
  const s = d.student, p = d.profile;
  drawerBody.innerHTML =
    '<div class="user-cell" style="margin:6px 0 4px"><div class="avatar" style="width:54px;height:54px;font-size:18px">' + esc(initials(s.name)) + '</div><div><h2 style="font-size:20px">' + esc(s.name) + '</h2><small>@' + esc(s.username) + ' · ' + esc(s.email) + '</small></div></div>' +
    '<div class="pill-row" style="margin:10px 0 14px"><button class="btn sm" onclick="drawer.classList.remove(\'open\');msgStudent(' + sid + ')">💬 Message</button><button class="btn sm ghost" onclick="drawer.classList.remove(\'open\');mailStudent(' + sid + ')">✉️ E-mail</button><button class="btn sm ghost" onclick="actFor(' + sid + ',\'/api/email/priority\',{},\'Priority list e-mailed to the student\')">📧 Send priority list</button><button class="btn sm ghost" onclick="actFor(' + sid + ',\'/api/task/undo\',{},\'Undo done\')">↩ Undo delete</button></div>' +
    '<div id="drData">' + dataHtml + '</div>' +
    '<h3 style="margin:22px 0 8px">✍️ Do it for this student</h3>' +
    '<details class="card" style="padding:12px;margin-bottom:10px"><summary><b>＋ Add course</b></summary><div class="form" style="margin-top:10px">' +
      '<div class="field"><label>Course code</label><input id="acId" placeholder="CS101"></div><div class="field"><label>Name</label><input id="acName" placeholder="Data Structures"></div>' +
      '<div class="field"><label>Credit hours</label><input id="acCr" type="number" min="1" max="6" value="3"></div><div class="field"><label>Difficulty (1-5)</label><input id="acDf" type="number" min="1" max="5" value="3"></div>' +
      '<button class="btn sm" onclick="addCourseFor(' + sid + ')">Add course</button></div></details>' +
    '<details class="card" style="padding:12px;margin-bottom:10px"><summary><b>＋ Add task</b></summary><div class="form" style="margin-top:10px">' +
      '<div class="field"><label>Course</label><select id="atCourse"></select></div><div class="field"><label>Title</label><input id="atTitle" placeholder="Assignment 1"></div>' +
      '<div class="field"><label>Deadline</label><input id="atDate" type="date"></div><div class="field"><label>Estimated hours</label><input id="atHours" type="number" min="0.5" step="0.5" value="2"></div>' +
      '<div class="field"><label>Difficulty (1-5)</label><input id="atDf" type="number" min="1" max="5" value="3"></div>' +
      '<button class="btn sm" onclick="addTaskFor(' + sid + ')">Add task</button></div></details>' +
    '<details class="card" style="padding:12px;margin-bottom:10px"><summary><b>🎓 Edit profile</b></summary><div class="form" style="margin-top:10px">' +
      '<div class="field"><label>Degree</label><input id="apDeg" value="' + esc(p.degree || '') + '"></div><div class="field"><label>University</label><input id="apUni" value="' + esc(p.university || '') + '"></div>' +
      '<div class="field"><label>Semester</label><input id="apSem" type="number" min="1" max="12" value="' + (p.semester || 1) + '"></div>' +
      '<button class="btn sm" onclick="saveProfileFor(' + sid + ')">Save profile</button></div></details>' +
    '<div class="pill-row" style="margin-top:18px"><button class="btn sm danger" onclick="delStudent(' + sid + ')">Delete student</button></div>';
  fillTaskCourses(d);
}
// filltaskcourses function fills the task form with the selected student courses.
function fillTaskCourses(d) {
  const sel = document.getElementById('atCourse'); if (!sel) return;
  const cur = sel.value;
  sel.innerHTML = d.courses.length ? d.courses.map(c => '<option value="' + esc(c.id) + '">' + esc(c.id) + ' — ' + esc(c.name) + '</option>').join('') : '<option value="">(add a course first)</option>';
  if (cur) sel.value = cur;
}
// addcoursefor function creates a course for the selected student.
async function addCourseFor(sid) {
  const r = await actFor(sid, '/api/course/add', { id: acId.value.trim(), name: acName.value.trim(), credits: +acCr.value, difficulty: +acDf.value }, 'Course added');
  if (r.ok) { acId.value = ''; acName.value = ''; }
}
// addtaskfor function creates a task for the selected student.
async function addTaskFor(sid) {
  if (!atCourse.value) return toast('Add a course first', 'bad');
  const r = await actFor(sid, '/api/task/add', { courseID: atCourse.value, title: atTitle.value.trim(), deadline: atDate.value, hours: +atHours.value, difficulty: +atDf.value }, 'Task added');
  if (r.ok) atTitle.value = '';
}
// saveprofilefor function saves profile changes for the selected student.
function saveProfileFor(sid) {
  return actFor(sid, '/api/profile/set', { degree: apDeg.value.trim(), university: apUni.value.trim(), semester: +apSem.value }, 'Profile saved');
}


// fillmaillist function fills e-mail suggestions with known student addresses.
function fillMailList() {
  mailList.innerHTML = '<option value="ALL">Every student</option>' + STUDENTS.map(s => '<option value="' + esc(s.email) + '">' + esc(s.name) + ' (@' + esc(s.username) + ')</option>').join('');
}
// mailstudent function sends the prepared message to the selected recipient.
function mailStudent(sid) {
  const s = STUDENTS.find(x => x.sid === sid); if (!s) return;
  mailTo.value = s.email; mailTo.dataset.keep = '1';
  emailCard.scrollIntoView({ behavior: 'smooth', block: 'center' }); mailSubject.focus();
}


// drawinbox function shows the latest messages received from students.
function drawInbox() {
  inboxCount.textContent = INBOX.length;
  const items = INBOX.slice().reverse();
  inbox.innerHTML = items.length ? items.map(m => {
    const s = STUDENTS.find(x => x.sid === m.sid);
    return '<div class="inbox-item"><b>' + esc(m.name) + '</b><small>' + timeAgo(m.ts) + (s ? ' · @' + esc(s.username) : ' · student removed') + '</small><p>' + esc(m.text) + '</p>' +
      (s ? '<div class="pill-row"><button class="btn sm ghost" onclick="msgStudent(' + m.sid + ')">💬 Reply live</button><button class="btn sm ghost" onclick="mailStudent(' + m.sid + ')">✉️ Reply by e-mail</button></div>' : '') + '</div>';
  }).join('') : '<div class="empty">No messages yet</div>';
}


// setlinkbadge function shows the connection status to the student service.
function setLinkBadge(up) {
  const b = document.getElementById('linkBadge'); if (!b) return;
  b.textContent = up ? '🔗 Student server: connected' : '⛓️‍💥 Student server: NOT connected';
  b.className = 'badge ' + (up ? 'green' : 'red');
}