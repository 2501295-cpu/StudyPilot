// chat page sends study questions and displays assistant replies.

const CFG = window.SP_CONFIG || {};
const OR = CFG.openrouter || {};
const OR_KEY = OR.key || '';
const MODELS = (OR.models && OR.models.length) ? OR.models : ['openrouter/free'];
const OR_URL = 'https://openrouter.ai/api/v1/chat/completions';
let chatHistory = [], pendingFiles = [], studyContext = '', activeModel = 0;

if (document.getElementById('chatFab')) {
  chatFab.onclick = () => { chatDock.classList.toggle('open'); if (chatDock.classList.contains('open')) loadContext(); };
  chatClose.onclick = () => chatDock.classList.remove('open');
  chatSend.onclick = send;
  chatInput.onkeydown = e => { if (e.key === 'Enter') send(); };
  chatFile.onchange = () => { for (const f of chatFile.files) pendingFiles.push(f); chatFile.value = ''; drawChips(); };
  quickAsk.querySelectorAll('button').forEach(b => b.onclick = () => { chatInput.value = b.textContent; send(); });
  say('Hi! I am your StudyPilot coach 🤖 Ask me anything about your tasks. You can attach a text file or an image too.');
}

// loadcontext function loads the study context used to prepare assistant answers.
async function loadContext() {
  const d = await api('/api/dashboard');
  if (!d.ok) return;
  const top = d.tasks.filter(isPriorityEligible)
    .sort((a, b) => b.score - a.score).slice(0, 6);
  const overdue = d.tasks.filter(t => !t.completed && t.daysLeft !== -9999 && t.daysLeft < 0);
  studyContext = 'Student: ' + d.student.name + '. Today: ' + new Date().toDateString() +
    '. Degree: ' + (d.profile.degree || 'n/a') + ', semester ' + (d.profile.semester || 'n/a') +
    '. Pending by priority: ' + top.map(t => t.title + ' (' + t.courseID + ', due ' + t.deadline + ', ' + t.daysLeft + ' days, score ' + t.score.toFixed(0) + ')').join('; ') +
    '. Overdue (not ranked until the deadline is extended): ' + overdue.map(t => t.title + ' (' + t.courseID + ', due ' + t.deadline + ')').join('; ') +
    '. Done: ' + d.stats.done + ' of ' + d.stats.total + '.';
}
// drawchips function shows suggested prompts that the student can select.
function drawChips() {
  fileChips.innerHTML = pendingFiles.map((f, i) => '<span class="chip" data-i="' + i + '">📄 ' + esc(f.name) + ' ✕</span>').join('');
  fileChips.querySelectorAll('.chip').forEach(c => c.onclick = () => { pendingFiles.splice(+c.dataset.i, 1); drawChips(); });
}
// say function adds a message to the chat conversation.
function say(text, cls) {
  const m = document.createElement('div');
  m.className = 'msg-b ' + (cls || 'bot');
  m.textContent = text;
  chatLog.appendChild(m);
  chatLog.scrollTop = chatLog.scrollHeight;
  return m;
}
// dataurl function converts an image value to the format used by the assistant request.
function dataUrl(file) {
  return new Promise(res => { const r = new FileReader(); r.onload = () => res(r.result); r.readAsDataURL(file); });
}
// sleep function waits for the requested time before continuing.
const sleep = ms => new Promise(r => setTimeout(r, ms));



// callai function sends the prompt and study context to the assistant service.
async function callAI(messages) {
  let lastErr = 'request failed', lastStatus = 0;
  for (let round = 0; round < 2; round++) {
    for (let k = 0; k < MODELS.length; k++) {
      const i = (activeModel + k) % MODELS.length;
      let r, d;
      try {
        r = await fetch(OR_URL, {
          method: 'POST',
          headers: {
            'Content-Type': 'application/json',
            'Authorization': 'Bearer ' + OR_KEY,
            'HTTP-Referer': location.origin,
            'X-Title': 'StudyPilot'
          },
          body: JSON.stringify({ model: MODELS[i], messages })
        });
        d = await r.json();
      } catch (e) { lastErr = e.message; continue; }
      lastStatus = r.status;
      if (!d.error && d.choices && d.choices[0]) {
        const text = (d.choices[0].message && d.choices[0].message.content) || '';
        if (text.trim()) { activeModel = i; return { text }; }
        lastErr = 'empty reply'; continue;
      }
      lastErr = (d.error && (d.error.message || (d.error.metadata && d.error.metadata.raw))) || lastErr;
      if (r.status === 401) return { error: 'Invalid OpenRouter key. Check frontend/config.js (key must start with sk-or-).' };
      if (r.status === 402) return { error: 'OpenRouter says the account needs credits for this model. Use a :free model.' };
      const retry = [404, 408, 429, 500, 502, 503, 504].includes(r.status) || /busy|overload|rate|unavailable|no endpoints|provider/i.test(lastErr);
      if (!retry) return { error: lastErr };
    }
    await sleep(1500);
  }
  if (lastStatus === 429) return { error: 'Free limit reached (about 20 messages/minute, 50/day). Wait a bit and try again.' };
  return { error: 'The free AI models are busy right now. Try again in a minute. (' + lastErr + ')' };
}

// send function sends the requested message to its intended recipient.
async function send() {
  const text = chatInput.value.trim();
  if (!text && !pendingFiles.length) return;
  if (!OR_KEY || OR_KEY.startsWith('PASTE_')) { say('The chat needs an OpenRouter key. Open frontend/config.js and set openrouter.key (free at openrouter.ai/keys).', 'err'); return; }
  if (!studyContext) await loadContext();
  chatInput.value = '';

  const parts = [];
  if (text) parts.push({ type: 'text', text });
  const skipped = [];
  for (const f of pendingFiles) {
    if (f.type.startsWith('text/') || /\.(txt|md|csv|json)$/i.test(f.name)) parts.push({ type: 'text', text: '--- FILE: ' + f.name + ' ---\n' + (await f.text()).slice(0, 20000) });
    else if (f.type.startsWith('image/')) parts.push({ type: 'image_url', image_url: { url: await dataUrl(f) } });
    else skipped.push(f.name);
  }
  pendingFiles = []; drawChips();
  if (skipped.length) say('Skipped (not supported on free models): ' + skipped.join(', ') + '. Attach .txt/.md/.csv or an image instead.', 'err');
  if (!parts.length) return;

  say(text || '[attached files]', 'user');
  chatHistory.push({ role: 'user', content: parts.length === 1 && parts[0].type === 'text' ? parts[0].text : parts });
  chatHistory = chatHistory.slice(-12);

  const typing = document.createElement('div');
  typing.className = 'msg-b bot typing';
  typing.innerHTML = '<span></span><span></span><span></span>';
  chatLog.appendChild(typing); chatLog.scrollTop = chatLog.scrollHeight;

  const sys = 'You are StudyPilot AI, a friendly study coach inside a student dashboard. Give short, practical advice, planning help and simple explanations. ' +
    'Reply in the same language the student writes in (English, Urdu or Roman Urdu). Use uploaded material when given. ' + (studyContext ? 'Live context: ' + studyContext : '');
  const out = await callAI([{ role: 'system', content: sys }, ...chatHistory]);
  typing.remove();
  if (out.error) { chatHistory.pop(); say(out.error, 'err'); return; }
  chatHistory.push({ role: 'assistant', content: out.text });
  say(out.text);
}