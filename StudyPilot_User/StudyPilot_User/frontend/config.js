// ===== StudyPilot STUDENT site config =====
window.SP_CONFIG = {
  tokenKey: 'sp_student_token',
  apiBase: '',    // User server is on port 8081 — same origin as this page
  // ---- AI chatbot (OpenRouter) ----
  // 1) make a free key at https://openrouter.ai/keys   2) paste it below   3) refresh the page
  openrouter: {
    key: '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',
    // tried in order; if one is busy / rate-limited / gone, the next is used.
    // 'openrouter/free' = OpenRouter picks a working free model for you (best default).
    models: ['openrouter/free', 'meta-llama/llama-3.3-70b-instruct:free', 'google/gemma-3-27b-it:free']
  },
  contact: {
    name: 'Ahmer Rizwan',
    whatsapp: '03335808110',
    email: 'shiekhahmer1234@gmail.com'
  }
};
