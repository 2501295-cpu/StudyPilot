// webserver implementation serves student pages and handles api requests.
#define _CRT_SECURE_NO_WARNINGS
#include "WebServer.h"
#include "Database.h"
#include "TaskList.h"
#include "CourseList.h"
#include "Profile.h"
#include "InputUtils.h"
#include "EmailSender.h"
#include "ReminderService.h"
#include "Trie.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <pthread.h>
#endif
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <deque>
#include <set>
#include <ctime>
#include <csignal>
#include "PasswordUtils.h"
using namespace std;

#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif

#ifndef _WIN32
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif

template <class T>
// s function returns a string value from the server response.
static string S(T v) {
    ostringstream o;
    o << v;
    return o.str();
}

#ifdef _WIN32
static CRITICAL_SECTION g_cs;
static CRITICAL_SECTION g_evcs;
static CRITICAL_SECTION g_mailcs;
static bool g_csReady = false;

// ensurelockinit function initializes shared locks before server threads use them.
static void ensureLockInit() {
    if (!g_csReady) {
        InitializeCriticalSection(&g_cs);
        InitializeCriticalSection(&g_evcs);
        InitializeCriticalSection(&g_mailcs);
        g_csReady = true;
    }
}

// lock struct groups the values needed to represent the related data.
struct Lock {
    Lock() { EnterCriticalSection(&g_cs); }
    ~Lock() { LeaveCriticalSection(&g_cs); }
};

// evlock struct groups the values needed to represent the related data.
struct EvLock {
    EvLock() { EnterCriticalSection(&g_evcs); }
    ~EvLock() { LeaveCriticalSection(&g_evcs); }
};

// maillock struct groups the values needed to represent the related data.
struct MailLock {
    MailLock() { EnterCriticalSection(&g_mailcs); }
    ~MailLock() { LeaveCriticalSection(&g_mailcs); }
};
static void sleepMs(int ms) { Sleep(ms); }

// taskthunk function runs a background task without blocking the server.
static DWORD WINAPI taskThunk(LPVOID param) {
    function<void()>* job = static_cast<function<void()>*>(param);
    (*job)();
    delete job;
    return 0;
}

// detachtask function starts the supplied work on a separate worker thread.
static void detachTask(function<void()> job) {
    function<void()>* heapJob = new function<void()>(job);
    HANDLE h = CreateThread(nullptr, 0, taskThunk, heapJob, 0, nullptr);
    if (h != nullptr) CloseHandle(h);
    else delete heapJob;
}
#else
static pthread_mutex_t g_mtx;
static pthread_mutex_t g_evmtx;
static pthread_mutex_t g_mailmtx;
static bool g_csReady = false;

// ensurelockinit function initializes shared locks before server threads use them.
static void ensureLockInit() {
    if (!g_csReady) {
        pthread_mutexattr_t a;
        pthread_mutexattr_init(&a);
        pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&g_mtx, &a);
        pthread_mutex_init(&g_evmtx, nullptr);
        pthread_mutex_init(&g_mailmtx, nullptr);
        g_csReady = true;
    }
}

// lock struct groups the values needed to represent the related data.
struct Lock {
    Lock() { pthread_mutex_lock(&g_mtx); }
    ~Lock() { pthread_mutex_unlock(&g_mtx); }
};

// evlock struct groups the values needed to represent the related data.
struct EvLock {
    EvLock() { pthread_mutex_lock(&g_evmtx); }
    ~EvLock() { pthread_mutex_unlock(&g_evmtx); }
};

// maillock struct groups the values needed to represent the related data.
struct MailLock {
    MailLock() { pthread_mutex_lock(&g_mailmtx); }
    ~MailLock() { pthread_mutex_unlock(&g_mailmtx); }
};
static void sleepMs(int ms) { usleep(ms * 1000); }

// taskthunk function runs a background task without blocking the server.
static void* taskThunk(void* param) {
    function<void()>* job = static_cast<function<void()>*>(param);
    (*job)();
    delete job;
    return nullptr;
}

// detachtask function starts the supplied work on a separate worker thread.
static void detachTask(function<void()> job) {
    function<void()>* heapJob = new function<void()>(job);
    pthread_t th;
    if (pthread_create(&th, nullptr, taskThunk, heapJob) == 0) pthread_detach(th);
    else delete heapJob;
}
#endif

static Database db;
static map<int, UndoStack*> undoBins;

// jesc function escapes text so it can be safely included in json.
static string jesc(const string& s) {
    string o;
    for (char c : s) {
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else o += c;
    }
    return o;
}
// urldecode function converts encoded url text back to readable characters.
static string urlDecode(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '+') o += ' ';
        else if (c == '%' && i + 2 < s.size()) {
            int v = 0;
            istringstream iss(s.substr(i + 1, 2));
            iss >> hex >> v;
            o += (char)v;
            i += 2;
        }
        else o += c;
    }
    return o;
}
// qget function returns a named value from the url query string.
static string qget(const string& q, const string& key) {
    size_t pos = 0;
    while (pos < q.size()) {
        size_t amp = q.find('&', pos);
        if (amp == string::npos) amp = q.size();
        string pair = q.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != string::npos && pair.substr(0, eq) == key) return urlDecode(pair.substr(eq + 1));
        pos = amp + 1;
    }
    return "";
}
// jget function returns a named value from a json object.
static string jget(const string& b, const string& key) {
    string pat = "\"" + key + "\"";
    size_t p = b.find(pat);
    if (p == string::npos) return "";
    p = b.find(':', p + pat.size());
    if (p == string::npos) return "";
    p++;
    while (p < b.size() && isspace((unsigned char)b[p])) p++;
    if (p >= b.size()) return "";
    if (b[p] == '"') {
        string out; size_t q = p + 1;
        while (q < b.size() && b[q] != '"') { if (b[q] == '\\' && q + 1 < b.size()) q++; out += b[q]; q++; }
        return out;
    }
    string out;
    while (p < b.size() && b[p] != ',' && b[p] != '}') out += b[p++];
    return out;
}

// jgettext function returns a text value from a json object.
static string jgetText(const string& b, const string& key) {
    string pat = "\"" + key + "\"";
    size_t p = b.find(pat);
    if (p == string::npos) return "";
    p = b.find(':', p + pat.size());
    if (p == string::npos) return "";
    p++;
    while (p < b.size() && isspace((unsigned char)b[p])) p++;
    if (p >= b.size() || b[p] != '"') return "";
    string out; size_t q = p + 1;
    while (q < b.size() && b[q] != '"') {
        if (b[q] == '\\' && q + 1 < b.size()) {
            q++;
            char c = b[q];
            if (c == 'n') out += '\n';
            else if (c == 't') out += '\t';
            else if (c == 'r') { }
            else if (c == 'u' && q + 4 < b.size()) {
                int v = 0; istringstream iss(b.substr(q + 1, 4)); iss >> hex >> v;
                if (v < 128) out += (char)v; else out += '?';
                q += 4;
            }
            else out += c;
        }
        else out += b[q];
        q++;
    }
    return out;
}
static int jgetInt(const string& b, const string& k) { return atoi(jget(b, k).c_str()); }
static double jgetDbl(const string& b, const string& k) { return atof(jget(b, k).c_str()); }
// undofor function returns the undo stack for the selected student.
static UndoStack& undoFor(int sid) {
    if (!undoBins.count(sid)) undoBins[sid] = new UndoStack();
    return *undoBins[sid];
}



// session struct stores the identity and state for a signed-in student.
struct Session { string role; int sid; string username; string name; string by; };
static map<string, Session> g_sessions;


// evclient struct stores a connected client that receives live events.
struct EvClient { SOCKET s; string role; int sid; string token; deque<string> q; };
static vector<EvClient*> g_clients;

// activity struct stores one event shown in the admin activity feed.
struct Activity { long ts; string type; int sid; string text; };
static deque<Activity> g_acts;

// announcement struct stores a message sent from the admin to students.
struct Announcement { long ts; int target; string text; };
static deque<Announcement> g_anns;


// inboxmsg struct stores one message received from a student.
struct InboxMsg { long ts; int sid; string name; string text; };
static deque<InboxMsg> g_inbox;
static map<int, long> g_lastMsg;
static const char* INBOX_FILE = "inbox.log";

static const char* ACT_FILE = "activity.log";

// cleanfield function removes unwanted characters from an input field.
static string cleanField(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '\t' || s[i] == '\n' || s[i] == '\r') s[i] = ' ';
    return s;
}
// maketoken function creates the requested result from the available data.
static string makeToken() {
    static unsigned long counter = 0;
    ostringstream o;
    o << time(nullptr) << "|" << clock() << "|" << rand() << "|" << rand() << "|" << (++counter) << "|" << (long)(size_t)&o;
    return sha256(o.str()).substr(0, 40);
}
// getsession function returns the active session for the supplied token.
static bool getSession(const string& tok, Session& out) {
    if (tok.empty()) return false;
    Lock g;
    map<string, Session>::iterator it = g_sessions.find(tok);
    if (it == g_sessions.end()) return false;
    out = it->second;
    return true;
}
// evjson function converts a live event to json for browser clients.
static string evJson(long ts, const string& type, int sid, const string& text, const string& extra) {
    return "{\"type\":\"" + type + "\",\"ts\":" + S(ts) + ",\"sid\":" + S(sid)
        + ",\"text\":\"" + jesc(text) + "\"" + extra + "}";
}

// pushto function sends a live event to one connected client.
static void pushTo(const string& role, int sid, const string& json) {
    EvLock g;
    string frame = "data: " + json + "\n\n";
    for (size_t i = 0; i < g_clients.size(); i++)
        if (g_clients[i]->role == role && (sid < 0 || g_clients[i]->sid == sid))
            g_clients[i]->q.push_back(frame);
}
// isonline function checks whether the selected student has an active session.
static bool isOnline(int sid) {
    EvLock g;
    for (size_t i = 0; i < g_clients.size(); i++)
        if (g_clients[i]->role == "student" && g_clients[i]->sid == sid) return true;
    return false;
}
// onlinestudents function returns the students who currently have an active session.
static int onlineStudents() {
    EvLock g;
    set<int> ids;
    for (size_t i = 0; i < g_clients.size(); i++)
        if (g_clients[i]->role == "student") ids.insert(g_clients[i]->sid);
    return (int)ids.size();
}

// emitadmin function sends a live event to the connected admin console.
static void emitAdmin(const string& type, int sid, const string& text, const string& extra = "") {
    long ts = (long)time(nullptr);
    Activity a; a.ts = ts; a.type = type; a.sid = sid; a.text = cleanField(text);
    {
        EvLock g;
        g_acts.push_back(a);
        if (g_acts.size() > 100) g_acts.pop_front();
    }
    {
        ofstream f(ACT_FILE, ios::app);
        if (f) f << a.ts << '\t' << a.type << '\t' << a.sid << '\t' << a.text << '\n';
    }
    pushTo("admin", -1, evJson(ts, type, sid, text, extra));
}
// loadactivityfile function loads the saved or server data needed by the application.
static void loadActivityFile() {
    ifstream f(ACT_FILE);
    if (!f) return;
    string line;
    EvLock g;
    while (getline(f, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        size_t t1 = line.find('\t');
        size_t t2 = t1 == string::npos ? t1 : line.find('\t', t1 + 1);
        size_t t3 = t2 == string::npos ? t2 : line.find('\t', t2 + 1);
        if (t3 == string::npos) continue;
        Activity a;
        a.ts = atol(line.substr(0, t1).c_str());
        a.type = line.substr(t1 + 1, t2 - t1 - 1);
        a.sid = atoi(line.substr(t2 + 1, t3 - t2 - 1).c_str());
        a.text = line.substr(t3 + 1);
        g_acts.push_back(a);
        if (g_acts.size() > 100) g_acts.pop_front();
    }
}
// loadinboxfile function loads the saved or server data needed by the application.
static void loadInboxFile() {
    ifstream f(INBOX_FILE);
    if (!f) return;
    string line;
    EvLock g;
    while (getline(f, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        size_t t1 = line.find('\t');
        size_t t2 = t1 == string::npos ? t1 : line.find('\t', t1 + 1);
        size_t t3 = t2 == string::npos ? t2 : line.find('\t', t2 + 1);
        if (t3 == string::npos) continue;
        InboxMsg m;
        m.ts = atol(line.substr(0, t1).c_str());
        m.sid = atoi(line.substr(t1 + 1, t2 - t1 - 1).c_str());
        m.name = line.substr(t2 + 1, t3 - t2 - 1);
        m.text = line.substr(t3 + 1);
        g_inbox.push_back(m);
        if (g_inbox.size() > 200) g_inbox.pop_front();
    }
}

// validemailaddr function checks whether an e-mail address has an accepted format.
static bool validEmailAddr(const string& e) {
    size_t at = e.find('@');
    if (e.size() < 5 || e.size() > 120 || at == string::npos || at == 0 || at != e.rfind('@')) return false;
    if (e.find('.', at) == string::npos || e[e.size() - 1] == '.') return false;
    for (size_t i = 0; i < e.size(); i++) {
        unsigned char c = (unsigned char)e[i];
        if (!(isalnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-' || c == '@')) return false;
    }
    return true;
}
static string lowerStr(string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]); return s; }
// trimstr function removes extra spaces from the start and end of text.
static string trimStr(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

// queueadminemails function queues admin e-mails for delivery by the mail service.
static void queueAdminEmails(const vector<pair<string, string> >& targets, const string& subject, const string& message) {
    string body = message + "\n\n--\nAhmed\nWhatsApp: 0333 5808110\nEmail: shiekhahmer1234@gmail.com\nStudyPilot";
    detachTask([targets, subject, body] {
        MailLock ml;
        int ok = 0, bad = 0; string failed;
        for (size_t i = 0; i < targets.size(); i++) {
            if (sendStudyPilotEmail(targets[i].second, subject, body)) ok++;
            else { bad++; if (failed.size() < 120) failed += (failed.empty() ? "" : ", ") + targets[i].first; }
        }
        string who = targets.size() == 1 ? targets[0].first + " <" + targets[0].second + ">" : S(targets.size()) + " students";
        if (bad == 0) emitAdmin("email", 0, "Email sent to " + who + " - \"" + subject + "\"");
        else emitAdmin("email_failed", 0, "Email FAILED for " + (ok ? S(bad) + " of " + who + " (" + failed + ")" : who) + " - check Gmail settings / internet");
    });
}
static string errJson(const string& m) { return "{\"ok\":false,\"error\":\"" + jesc(m) + "\"}"; }
static string authErr() { return "{\"ok\":false,\"auth\":false,\"error\":\"Please log in again\"}"; }
// profiledone function checks whether the student has completed required profile details.
static bool profileDone(int sid) {
    Profile pf; pf.loadFromFile(sid);
    return !pf.getDegree().empty() || !pf.getUniversity().empty() || pf.getSemester() > 0;
}
// sessionjson function converts session details to a json response.
static string sessionJson(const string& token, const Session& se, const string& email, bool hasProfile) {
    return "{\"ok\":true,\"role\":\"" + se.role + "\",\"sid\":" + S(se.sid) + ",\"name\":\"" + jesc(se.name)
        + "\",\"username\":\"" + jesc(se.username) + "\",\"email\":\"" + jesc(email)
        + "\",\"hasProfile\":" + (hasProfile ? "true" : "false") + ",\"token\":\"" + token + "\"}";
}
// dropsessionsof function ends every active session belonging to the selected student.
static void dropSessionsOf(int sid) {
    Lock g;
    for (map<string, Session>::iterator it = g_sessions.begin(); it != g_sessions.end();) {
        if (it->second.role == "student" && (sid < 0 || it->second.sid == sid)) g_sessions.erase(it++);
        else ++it;
    }
}

// taskjson function converts task details to a json response.
static string taskJson(Task* t) {
    double u = 0, wk = 0, df = 0, cr = 0;
    t->getScoreParts(u, wk, df, cr);
    ostringstream o;
    o << "{\"id\":" << t->getId()
      << ",\"courseID\":\"" << jesc(t->getCourseID()) << "\""
      << ",\"title\":\"" << jesc(t->getTitle()) << "\""
      << ",\"deadline\":\"" << jesc(t->getDeadline()) << "\""
      << ",\"daysLeft\":" << t->getDaysLeft()
      << ",\"completed\":" << (t->getCompleted() ? "true" : "false")
      << ",\"remainingHours\":" << t->getRemainingHours()
      << ",\"estimatedHours\":" << t->getEstimatedHours()
      << ",\"difficulty\":" << t->getDifficulty()
      << ",\"creditHours\":" << t->getCreditHours()
      << ",\"score\":" << (t->getCompleted() ? 0.0 : t->getPriorityScore())
      << ",\"parts\":{\"urgency\":" << u << ",\"workload\":" << wk << ",\"difficulty\":" << df << ",\"credit\":" << cr << "}}";
    return o.str();
}

// higherpriority function checks whether one task should appear before another.
static bool higherPriority(Task* a, Task* b) {
    if (a->getPriorityScore() != b->getPriorityScore()) return a->getPriorityScore() > b->getPriorityScore();
    return a->getId() < b->getId();
}

// apidashboard function returns the student dashboard data needed by the page.
static string apiDashboard(int sid) {
    Lock g;
    Student* st = db.getStudentById(sid);
    if (!st) return "{\"ok\":false,\"error\":\"unknown student\"}";
    CourseList cl; cl.loadFromFile(sid);
    TaskList tl; tl.loadFromFile(sid);
    Profile pf; pf.loadFromFile(sid);
    vector<Course*> courses; cl.collectAll(courses);
    vector<Task*> tasks; tl.collectAll(tasks);
    vector<Task*> pending;
    int total = 0, done = 0, over = 0;
    int st1, st2, st3; double hDone = 0, hLeft = 0;
    tl.getStats(st1, st2, st3, hDone, hLeft);
    int minDays = 0; bool haveMin = false;
    for (size_t i = 0; i < tasks.size(); i++) {
        Task* t = tasks[i];
        total++;
        if (t->getCompleted()) { done++; continue; }
        int d = t->getDaysLeft();
        if (t->isOverdue()) over++;
        if (!t->isPriorityEligible()) continue;
        pending.push_back(t);
        if (!haveMin || d < minDays) { minDays = d; haveMin = true; }
    }
    sort(pending.begin(), pending.end(), higherPriority);
    UndoStack& us = undoFor(sid);
    Task* utop = us.peek();
    ostringstream o;
    o << "{\"ok\":true,"
      << "\"student\":{\"sid\":" << sid << ",\"name\":\"" << jesc(st->getName())
      << "\",\"username\":\"" << jesc(st->getUsername()) << "\",\"email\":\"" << jesc(st->getEmail()) << "\"},"
      << "\"profile\":{\"degree\":\"" << jesc(pf.getDegree()) << "\",\"university\":\"" << jesc(pf.getUniversity())
      << "\",\"semester\":" << pf.getSemester() << "},"
      << "\"stats\":{\"total\":" << total << ",\"done\":" << done << ",\"pending\":" << (total - done)
      << ",\"overdue\":" << over << ",\"hoursDone\":" << hDone << ",\"hoursLeft\":" << hLeft << "},"
      << "\"undo\":{\"count\":" << us.count() << ",\"top\":" << (utop ? ("\"" + jesc(utop->getTitle()) + "\"") : string("null")) << ",\"items\":[";
    for (int i = us.count() - 1; i >= 0; i--) {
        Task* d = us.at(i);
        if (!d) continue;
        if (i != us.count() - 1) o << ",";
        o << "{\"id\":" << d->getId() << ",\"courseID\":\"" << jesc(d->getCourseID()) << "\",\"title\":\"" << jesc(d->getTitle()) << "\"}";
    }
    o << "]},"
      << "\"recommendation\":" << (pending.empty() ? string("null") : taskJson(pending[0])) << ",\"next\":[";
    for (size_t i = 1; i < pending.size() && i <= 3; i++) {
        if (i > 1) o << ",";
        o << taskJson(pending[i]);
    }
    o << "],\"nearestDays\":" << (haveMin ? S(minDays) : string("null")) << ",\"courses\":[";
    for (size_t i = 0; i < courses.size(); i++) {
        if (i) o << ",";
        o << "{\"id\":\"" << jesc(courses[i]->getId()) << "\",\"name\":\"" << jesc(courses[i]->getName())
          << "\",\"credits\":" << courses[i]->getCreditHours() << ",\"difficulty\":" << courses[i]->getDifficulty() << "}";
    }
    o << "],\"tasks\":[";
    for (size_t i = 0; i < tasks.size(); i++) {
        if (i) o << ",";
        o << taskJson(tasks[i]);
    }
    o << "]}";
    return o.str();
}

// apiadminstats function returns summary counts for the admin dashboard.
static string apiAdminStats() {
    Lock g;
    vector<Student*> all; db.collectStudents(all);
    int tasks = 0, done = 0, courses = 0;
    for (size_t i = 0; i < all.size(); i++) {
        int sid = all[i]->getStudentId();
        TaskList tl; tl.loadFromFile(sid);
        int a, b, c; double h1, h2;
        tl.getStats(a, b, c, h1, h2);
        tasks += a; done += b;
        CourseList cl; cl.loadFromFile(sid);
        vector<Course*> cs; cl.collectAll(cs);
        courses += (int)cs.size();
    }
    return "{\"ok\":true,\"students\":" + S(all.size()) + ",\"online\":" + S(onlineStudents()) + ",\"admins\":3,\"tasks\":" + S(tasks)
        + ",\"done\":" + S(done) + ",\"courses\":" + S(courses) + "}";
}

// suggestnames function returns username suggestions for a new student account.
static vector<string> suggestNames(const string& name) {
    vector<string> words;
    stringstream ss(name);
    string w;
    while (ss >> w) {
        string clean;
        for (char c : w) if (isalnum((unsigned char)c)) clean += (char)tolower((unsigned char)c);
        if (!clean.empty()) words.push_back(clean);
    }
    if (words.empty()) words.push_back("student");
    string first = words.front(), last = words.back(), initials;
    for (size_t i = 0; i < words.size(); i++) initials += words[i][0];
    vector<string> bases;
    if (words.size() >= 2) {
        bases.push_back(first + "." + last);
        bases.push_back(first + last);
        bases.push_back(initials + last);
        bases.push_back(last + "." + first);
    } else {
        bases.push_back(first);
        bases.push_back(first + ".student");
    }
    vector<string> out;
    for (size_t i = 0; i < bases.size() && out.size() < 3; i++)
        if (bases[i].size() >= 4 && !db.studentExists(bases[i])) out.push_back(bases[i]);
    int tries = 0;
    while (out.size() < 3 && tries < 200) {
        tries++;
        string cand = bases[tries % bases.size()] + S(1 + rand() % 999);
        if (!db.studentExists(cand)) out.push_back(cand);
    }
    return out;
}

// studentrowjson function converts a student summary to a json response.
static string studentRowJson(Student* s) {
    int sid = s->getStudentId();
    TaskList tl; tl.loadFromFile(sid);
    int a = 0, b = 0, c = 0; double h1 = 0, h2 = 0;
    tl.getStats(a, b, c, h1, h2);
    CourseList cl; cl.loadFromFile(sid);
    vector<Course*> cs; cl.collectAll(cs);
    Profile pf; pf.loadFromFile(sid);
    ostringstream o;
    o << "{\"sid\":" << sid << ",\"name\":\"" << jesc(s->getName()) << "\",\"username\":\"" << jesc(s->getUsername())
      << "\",\"email\":\"" << jesc(s->getEmail()) << "\",\"online\":" << (isOnline(sid) ? "true" : "false")
      << ",\"tasks\":" << a << ",\"done\":" << b << ",\"courses\":" << cs.size()
      << ",\"degree\":\"" << jesc(pf.getDegree()) << "\",\"university\":\"" << jesc(pf.getUniversity())
      << "\",\"semester\":" << pf.getSemester() << "}";
    return o.str();
}


static string who(const Session& se) { return se.by.empty() ? se.name : se.by + " (for " + se.name + ")"; }
// studentroute function handles requests that change student tasks and profile data.
static string studentRoute(const string& path, const string& query, const string& body, const Session& se) {
    int sid = se.sid;
    if (path == "/api/dashboard") return apiDashboard(sid);
    if (path == "/api/announcements") {
        EvLock g;
        ostringstream o; o << "{\"ok\":true,\"items\":[";
        bool first = true;
        for (size_t i = 0; i < g_anns.size(); i++) {
            if (g_anns[i].target != 0 && g_anns[i].target != sid) continue;
            if (!first) o << ",";
            first = false;
            o << "{\"ts\":" << g_anns[i].ts << ",\"text\":\"" << jesc(g_anns[i].text) << "\",\"direct\":" << (g_anns[i].target != 0 ? "true" : "false") << "}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/api/message/send") {
        string msg = trimStr(jgetText(body, "message"));
        if (msg.empty() || msg.size() > 500) return errJson("Message must be 1-500 characters");
        long ts = (long)time(nullptr);
        {
            EvLock g;
            map<int, long>::iterator it = g_lastMsg.find(sid);
            if (it != g_lastMsg.end() && ts - it->second < 5) return errJson("Please wait a few seconds before sending another message");
            g_lastMsg[sid] = ts;
            InboxMsg m; m.ts = ts; m.sid = sid; m.name = se.name; m.text = cleanField(msg);
            g_inbox.push_back(m);
            if (g_inbox.size() > 200) g_inbox.pop_front();
            ofstream f(INBOX_FILE, ios::app);
            if (f) f << m.ts << '\t' << m.sid << '\t' << cleanField(m.name) << '\t' << m.text << '\n';
        }
        emitAdmin("message", sid, who(se) + " sent you a message: " + msg,
            ",\"name\":\"" + jesc(se.name) + "\",\"msg\":\"" + jesc(cleanField(msg)) + "\"");
        return "{\"ok\":true}";
    }
    if (path == "/api/profile/set") {
        int sem = jgetInt(body, "semester");
        if (sem < 1 || sem > 8) return errJson("Semester must be 1-8");
        {
            Lock g;
            Profile pf; pf.loadFromFile(sid);
            pf.setDegree(jget(body, "degree"));
            pf.setUniversity(jget(body, "university"));
            pf.setSemester(sem);
            pf.saveToFile(sid);
        }
        emitAdmin("profile", sid, who(se) + " saved their profile (" + jget(body, "degree") + ", semester " + S(sem) + ")");
        return "{\"ok\":true}";
    }
    if (path == "/api/course/add") {
        string cid = jget(body, "id");
        bool ok;
        {
            Lock g;
            CourseList cl; cl.loadFromFile(sid);
            ok = cl.insertCourse(cid, jget(body, "name"), jgetInt(body, "credits"), jgetInt(body, "difficulty"));
            cl.saveToFile(sid);
        }
        if (ok) emitAdmin("course", sid, who(se) + " added course " + cid);
        return ok ? "{\"ok\":true}" : errJson("Course ID already exists");
    }
    if (path == "/api/task/add") {
        string courseID = jget(body, "courseID"), title = jget(body, "title"), deadline = jget(body, "deadline");
        double hours = jgetDbl(body, "hours");
        int diff = jgetInt(body, "difficulty");
        if (!isValidDate(deadline)) return errJson("Deadline must be real YYYY-MM-DD");
        if (hours <= 0) return errJson("Hours must be > 0");
        int newId = 0; string email, uname;
        {
            Lock g;
            CourseList cl; cl.loadFromFile(sid);
            if (!cl.searchCourse(courseID)) return errJson("Course not found");
            string canon = cl.getCanonicalId(courseID);
            int credits = cl.getCourseCreditHours(canon);
            TaskList tl; tl.loadFromFile(sid);
            newId = tl.insertTask(canon, title, deadline, hours, diff, credits);
            tl.saveToFile(sid);
            Student* st = db.getStudentById(sid);
            if (st) { email = st->getEmail(); uname = st->getUsername(); }
        }
        emitAdmin("task", sid, who(se) + " added task \"" + title + "\" (" + courseID + ", due " + deadline + ")");
        if (!email.empty())
            detachTask([sid, uname, email, newId] {
                Lock g;
                TaskList tl; tl.loadFromFile(sid);
                Task* t = tl.findById(newId);
                if (!t) return;
                t->calculatePriorityScore();
                NewTaskInfo info;
                info.taskId = newId; info.courseID = t->getCourseID(); info.title = t->getTitle();
                info.deadline = t->getDeadline(); info.estimatedHours = t->getEstimatedHours();
                info.difficulty = t->getDifficulty(); info.creditHours = t->getCreditHours();
                info.daysLeft = t->getDaysLeft(); info.priorityScore = t->getPriorityScore();
                sendTaskAddedEmail(uname, email, info);
            });
        return "{\"ok\":true,\"id\":" + S(newId) + "}";
    }
    if (path == "/api/task/complete") {
        int id = jgetInt(body, "id");
        string email, uname, title;
        {
            Lock g;
            TaskList tl; tl.loadFromFile(sid);
            Task* t = tl.findById(id);
            if (!t) return errJson("Task not found");
            if (t->isOverdue())
                return errJson("Overdue tasks cannot be marked as done");
            title = t->getTitle();
            tl.markAsCompleted(id);
            tl.saveToFile(sid);
            Student* st = db.getStudentById(sid);
            if (st) { email = st->getEmail(); uname = st->getUsername(); }
        }
        emitAdmin("done", sid, who(se) + " completed \"" + title + "\"");
        if (!email.empty())
            detachTask([sid, uname, email, id] {
                Lock g;
                TaskList tl; tl.loadFromFile(sid);
                Task* t = tl.findById(id);
                if (!t) return;
                CompletionInfo info;
                info.courseID = t->getCourseID(); info.title = t->getTitle(); info.deadline = t->getDeadline();
                info.estimatedHours = t->getEstimatedHours(); info.difficulty = t->getDifficulty();
                info.creditHours = t->getCreditHours();
                tl.getStats(info.totalTasks, info.completedTasks, info.pendingTasks, info.hoursDone, info.hoursLeft);
                sendTaskCompletionEmail(uname, email, info);
            });
        return "{\"ok\":true}";
    }
    if (path == "/api/task/deadline") {
        int id = jgetInt(body, "id");
        string deadline = jget(body, "deadline");
        if (!isValidDate(deadline)) return errJson("Deadline must be real YYYY-MM-DD");
        string email, uname, title, courseID, oldDeadline;
        {
            Lock g;
            TaskList tl; tl.loadFromFile(sid);
            Task* t = tl.findById(id);
            if (!t) return errJson("Task not found");
            if (t->getCompleted()) return errJson("Completed task deadlines cannot be changed");
            oldDeadline = t->getDeadline();
            if (!isValidDate(oldDeadline)) return errJson("Current task deadline is invalid and cannot be extended");
            if (deadline <= oldDeadline) return errJson("New deadline must be after the current deadline");
            title = t->getTitle();
            courseID = t->getCourseID();
            t->setDeadline(deadline);
            tl.saveToFile(sid);
            Student* st = db.getStudentById(sid);
            if (st) { email = st->getEmail(); uname = st->getUsername(); }
        }
        emitAdmin("task_deadline", sid, who(se) + " changed deadline for \"" + title + "\" from " + oldDeadline + " to " + deadline);
        if (!email.empty())
            detachTask([uname, email, title, courseID, oldDeadline, deadline] {
                DeadlineChangedInfo info;
                info.title = title; info.courseID = courseID;
                info.oldDeadline = oldDeadline; info.newDeadline = deadline;
                sendDeadlineChangedEmail(uname, email, info);
            });
        return "{\"ok\":true}";
    }
    if (path == "/api/task/delete") {
        Lock g;
        TaskList tl; tl.loadFromFile(sid);
        tl.deleteTask(jgetInt(body, "id"), undoFor(sid));
        tl.saveToFile(sid);
        return "{\"ok\":true}";
    }
    if (path == "/api/task/undo") {
        Lock g;
        TaskList tl; tl.loadFromFile(sid);
        Task* t = undoFor(sid).pop();
        if (!t) return errJson("Nothing to undo");
        tl.restoreTask(t);
        tl.saveToFile(sid);
        return "{\"ok\":true}";
    }
    if (path == "/api/search") {
        string qq = qget(query, "q");
        Lock g;
        TaskList tl; tl.loadFromFile(sid);
        Trie trie; tl.buildTrie(trie);
        vector<int> res = trie.searchPrefix(qq);
        ostringstream o; o << "{\"ok\":true,\"results\":[";
        bool first = true;
        for (size_t i = 0; i < res.size(); i++) {
            Task* t = tl.findById(res[i]);
            if (!t) continue;
            if (!first) o << ",";
            first = false;
            o << "{\"id\":" << t->getId() << ",\"title\":\"" << jesc(t->getTitle())
              << "\",\"courseID\":\"" << jesc(t->getCourseID()) << "\"}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/api/email/priority") {
        string uname, email; vector<EmailTaskInfo> tasks;
        {
            Lock g;
            Student* st = db.getStudentById(sid);
            if (!st) return errJson("unknown student");
            uname = st->getUsername(); email = st->getEmail();
            TaskList tl; tl.loadFromFile(sid);
            tl.getPriorityEmailTasks(tasks);
        }
        if (tasks.empty()) return errJson("No non-overdue pending tasks to prioritize");
        sort(tasks.begin(), tasks.end(), [](const EmailTaskInfo& a, const EmailTaskInfo& b) { return a.priorityScore > b.priorityScore; });
        detachTask([uname, email, tasks] { sendPriorityListEmail(uname, email, tasks); });
        return "{\"ok\":true,\"count\":" + S(tasks.size()) + "}";
    }
    if (path == "/api/email/reminders") {
        string uname, email;
        {
            Lock g;
            Student* st = db.getStudentById(sid);
            if (!st) return errJson("unknown student");
            uname = st->getUsername(); email = st->getEmail();
        }
        detachTask([sid, uname, email] {
            Lock g;
            TaskList tl; tl.loadFromFile(sid);
            checkAndSendReminders(sid, uname, email, tl, true);
        });
        return "{\"ok\":true}";
    }
    return errJson("unknown route");
}

#define FORGOT_NOTIFY(sid,text) emitAdmin("password_reset",(sid),(text))





#ifndef SP_SHOW_OTP_IN_CONSOLE
#define SP_SHOW_OTP_IN_CONSOLE 1
#endif
static const int  FP_OTP_TTL      = 60;
static const int  FP_RESET_TTL    = 300;
static const int  FP_MAX_ATTEMPTS = 5;
static const int  FP_MAX_SENDS    = 5;
static const long FP_SEND_WINDOW  = 900;

// resetrec struct stores the one-time code and expiry used during password reset.
struct ResetRec {
    int sid; string otpHash, salt;
    long expires, sentAt, windowStart; int sends, attempts;
    bool verified; string resetToken; long resetExpires;
};
static map<string, ResetRec> g_resets;

// fptrim function removes extra spaces from password reset input.
static string fpTrim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}
static string fpLower(string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]); return s; }
// fpmask function hides part of an e-mail address before it is displayed.
static string fpMask(const string& e) {
    size_t at = e.find('@'), dot = e.rfind('.');
    if (at == string::npos || at < 1) return "your e-mail";
    string dom = e.substr(at + 1, 1) + "***";
    if (dot != string::npos && dot > at) dom += e.substr(dot);
    return e.substr(0, 1) + "***@" + dom;
}
// fpmakeotp function creates a one-time code for password reset.
static string fpMakeOtp() {
    string h = sha256(makeToken() + S(rand()) + S((long)clock()));
    unsigned long v = strtoul(h.substr(0, 8).c_str(), nullptr, 16);
    char buf[16]; snprintf(buf, sizeof buf, "%06lu", v % 1000000UL);
    return string(buf);
}
// fppasswordok function checks whether the replacement password meets account rules.
static bool fpPasswordOk(const string& p) {
    if (p.length() < 8) return false;
    bool up = false, lo = false, di = false, sy = false;
    for (size_t i = 0; i < p.size(); i++) {
        char c = p[i];
        if (isupper((unsigned char)c)) up = true; else if (islower((unsigned char)c)) lo = true;
        else if (isdigit((unsigned char)c)) di = true; else sy = true;
    }
    return up && lo && di && sy;
}
// fpfindstudent function finds the student who matches the password reset details.
static Student* fpFindStudent(const string& username) {
    vector<Student*> all; db.collectStudents(all);
    for (size_t i = 0; i < all.size(); i++) if (all[i]->getUsername() == username) return all[i];
    return nullptr;
}
// fperr function builds a clear error response for a password reset request.
static string fpErr(const string& m, const string& extra = "") {
    return "{\"ok\":false,\"error\":\"" + jesc(m) + "\"" + extra + "}";
}

// forgotroute function handles password reset steps and validates each request.
static string forgotRoute(const string& path, const string& body) {
    long now = (long)time(nullptr);
    string u = fpTrim(jget(body, "username"));


    if (path == "/api/forgot/start") {
        string em = fpLower(fpTrim(jget(body, "email")));
        if (u.empty() || em.find('@') == string::npos) return fpErr("Enter your username and the e-mail you registered with");
        string otp, toEmail, name;
        {
            Lock g;
            for (map<string, ResetRec>::iterator it = g_resets.begin(); it != g_resets.end();)
                if (it->second.expires + 900 < now && it->second.resetExpires + 900 < now) g_resets.erase(it++); else ++it;
            Student* me = fpFindStudent(u);
            if (!me || fpLower(fpTrim(me->getEmail())) != em) return fpErr("No account matches that username and e-mail");
            ResetRec& r = g_resets[u];
            if (r.sid != me->getStudentId()) { r = ResetRec(); r.sid = me->getStudentId(); r.expires = r.sentAt = r.windowStart = r.resetExpires = 0; r.sends = r.attempts = 0; r.verified = false; }
            if (r.expires > now && !r.verified)
                return fpErr("Please wait " + S(r.expires - now) + "s - you can resend when the timer ends", ",\"wait\":" + S(r.expires - now));
            if (now - r.windowStart > FP_SEND_WINDOW) { r.windowStart = now; r.sends = 0; }
            if (r.sends >= FP_MAX_SENDS) return fpErr("Too many OTP requests. Please try again in a few minutes.");
            otp = fpMakeOtp();
            r.salt = makeToken().substr(0, 10);
            r.otpHash = sha256(r.salt + otp);
            r.sentAt = now; r.expires = now + FP_OTP_TTL; r.attempts = 0; r.sends++;
            r.verified = false; r.resetToken.clear(); r.resetExpires = 0;
            toEmail = me->getEmail(); name = me->getName();
        }
#if SP_SHOW_OTP_IN_CONSOLE
        cout << "[OTP] " << u << " -> " << otp << "  (valid " << FP_OTP_TTL << "s)" << endl;
#endif
        string subject = "StudyPilot password reset code: " + otp;
        string msg = "Hi " + name + ",\n\nYour StudyPilot password reset code is:\n\n        " + otp +
                     "\n\nIt expires in " + S(FP_OTP_TTL) + " seconds. If it expires, press \"Resend\" on the website to get a new one.\n\n"
                     "If you did not ask for this, ignore this e-mail - your password has NOT been changed.\n\n- StudyPilot";
        detachTask([toEmail, subject, msg] { sendStudyPilotEmail(toEmail, subject, msg); });
        return "{\"ok\":true,\"expiresIn\":" + S(FP_OTP_TTL) + ",\"email\":\"" + jesc(fpMask(toEmail)) + "\"}";
    }


    if (path == "/api/forgot/verify") {
        string otp = fpTrim(jget(body, "otp"));
        Lock g;
        map<string, ResetRec>::iterator it = g_resets.find(u);
        if (it == g_resets.end() || it->second.otpHash.empty()) return fpErr("No active OTP. Please request a new one.", ",\"expired\":true");
        ResetRec& r = it->second;
        if (now > r.expires) return fpErr("This OTP has expired. Press Resend to get a new one.", ",\"expired\":true");
        if (r.attempts >= FP_MAX_ATTEMPTS) { r.expires = 0; return fpErr("Too many wrong attempts. Press Resend to get a new OTP.", ",\"expired\":true"); }
        if (otp.size() != 6 || sha256(r.salt + otp) != r.otpHash) {
            r.attempts++;
            int left = FP_MAX_ATTEMPTS - r.attempts;
            if (left <= 0) { r.expires = 0; return fpErr("Too many wrong attempts. Press Resend to get a new OTP.", ",\"expired\":true"); }
            return fpErr("Wrong OTP - " + S(left) + " attempt" + (left == 1 ? "" : "s") + " left");
        }
        r.verified = true; r.otpHash.clear();
        r.resetToken = makeToken(); r.resetExpires = now + FP_RESET_TTL;
        return "{\"ok\":true,\"resetToken\":\"" + r.resetToken + "\",\"expiresIn\":" + S(FP_RESET_TTL) + "}";
    }


    if (path == "/api/forgot/reset") {
        string tok = jget(body, "resetToken"), pw = jget(body, "password");
        string email, name; int sid = 0;
        {
            Lock g;
            map<string, ResetRec>::iterator it = g_resets.find(u);
            if (it == g_resets.end() || !it->second.verified || tok.empty() || tok != it->second.resetToken || now > it->second.resetExpires)
                return fpErr("Your reset session expired. Please start again.", ",\"restart\":true");
            if (!fpPasswordOk(pw)) return fpErr("Password needs 8+ characters with upper, lower, number and symbol");
            Student* st = db.getStudentById(it->second.sid);
            if (!st) return fpErr("Account not found", ",\"restart\":true");
            if (verifyPassword(pw, st->getPassword())) return fpErr("Please choose a password different from your old one");
            st->setPassword(encryptPassword(pw));
            db.saveToFile();
            sid = st->getStudentId(); email = st->getEmail(); name = st->getName();
            g_resets.erase(it);
            dropSessionsOf(sid);
        }
        FORGOT_NOTIFY(sid, name + " (@" + u + ") reset their password with an e-mail OTP");
        string subject = "Your StudyPilot password was changed";
        string msg = "Hi " + name + ",\n\nYour StudyPilot password was just changed using the Forgot Password option.\n"
                     "If this was you, no action is needed.\nIf it was NOT you, reset your password again right away.\n\n- StudyPilot";
        detachTask([email, subject, msg] { sendStudyPilotEmail(email, subject, msg); });
        return "{\"ok\":true}";
    }
    return fpErr("unknown route");
}

// apiroute function routes the api request to the matching operation.
static string apiRoute(const string& method, const string& fullPath, const string& body, const string& headerToken) {
    (void)method;
    string path = fullPath, query;
    size_t q = path.find('?');
    if (q != string::npos) { query = path.substr(q + 1); path = path.substr(0, q); }
    string token = headerToken.empty() ? qget(query, "token") : headerToken;


    if (path == "/api/login") {
        string u = jget(body, "username"), p = jget(body, "password");
        Lock g;
        Student* st = db.loginStudent(u, p);
        if (!st) return errJson("Invalid credentials");
        Session se; se.role = "student"; se.sid = st->getStudentId(); se.username = st->getUsername(); se.name = st->getName();
        string email = st->getEmail();
        db.logout();
        string tok = makeToken();
        g_sessions[tok] = se;
        string r = sessionJson(tok, se, email, profileDone(se.sid));
        emitAdmin("login", se.sid, se.name + " (@" + se.username + ") logged in");
        return r;
    }
    if (path == "/api/register") {
        string name = jget(body, "name"), u = jget(body, "username"), p = jget(body, "password"), em = jget(body, "email");
        if (name.empty() || u.length() < 3 || p.length() < 8 || em.find('@') == string::npos)
            return errJson("Name, username(3+), password(8+), valid email required");
        bool up = false, lo = false, di = false, sy = false;
        for (size_t i = 0; i < p.size(); i++) {
            char c = p[i];
            if (isupper((unsigned char)c)) up = true; else if (islower((unsigned char)c)) lo = true; else if (isdigit((unsigned char)c)) di = true; else sy = true;
        }
        if (!(up && lo && di && sy)) return errJson("Password needs upper, lower, number and symbol");
        string out;
        {
            Lock g;
            if (!db.registerStudent(name, u, p, em, "student")) return errJson("Username or email already taken");
            vector<Student*> all; db.collectStudents(all);
            Student* me = nullptr;
            for (size_t i = 0; i < all.size(); i++) if (all[i]->getUsername() == u) { me = all[i]; break; }
            if (!me) return "{\"ok\":true}";
            Session se; se.role = "student"; se.sid = me->getStudentId(); se.username = me->getUsername(); se.name = me->getName();
            string tok = makeToken();
            g_sessions[tok] = se;
            out = sessionJson(tok, se, me->getEmail(), false);

            emitAdmin("student_registered", se.sid, se.name + " just registered (@" + se.username + ")",
                ",\"name\":\"" + jesc(se.name) + "\",\"username\":\"" + jesc(se.username) + "\",\"email\":\"" + jesc(me->getEmail()) + "\"");
        }
        detachTask([name, em] { sendWelcomeEmail(name, em); });
        return out;
    }
    if (path == "/api/suggest") {
        string name = qget(query, "name");
        Lock g;
        vector<string> s = suggestNames(name);
        ostringstream o; o << "{\"ok\":true,\"suggestions\":[";
        for (size_t i = 0; i < s.size(); i++) { if (i) o << ","; o << "\"" << jesc(s[i]) << "\""; }
        o << "]}";
        return o.str();
    }

    if (path.rfind("/api/forgot/", 0) == 0) return forgotRoute(path, body);


    Session se;
    if (!getSession(token, se)) return authErr();

    if (path == "/api/me") {
        Lock g;
        string email; bool hp = true;
        if (se.role == "student") {
            Student* st = db.getStudentById(se.sid);
            if (!st) return authErr();
            email = st->getEmail();
            hp = profileDone(se.sid);
        }
        return sessionJson(token, se, email, hp);
    }
    if (path == "/api/logout") {
        Lock g;
        g_sessions.erase(token);
        return "{\"ok\":true}";
    }

    if (se.role != "student") return errJson("Student access only");
    return studentRoute(path, query, body, se);
}



static string g_linkKey;
// loadlinkcfg function loads the saved or server data needed by the application.
static void loadLinkCfg() {
    ifstream f("link.cfg");
    string line;
    while (f && getline(f, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line.rfind("key=", 0) == 0) g_linkKey = trimStr(line.substr(4));
    }
    if (g_linkKey.size() < 8) { g_linkKey.clear(); cout << "[LINK] link.cfg missing or key too short -> admin link DISABLED" << endl; }
    else cout << "[LINK] admin link enabled (key loaded from link.cfg)" << endl;
}
// actallowed function checks whether the requested admin action is permitted.
static bool actAllowed(const string& p) {
    static const char* ok[] = { "/api/profile/set", "/api/course/add", "/api/task/add", "/api/task/complete", "/api/task/deadline", "/api/task/delete",
                                "/api/task/undo", "/api/email/priority", "/api/email/reminders" };
    for (size_t i = 0; i < sizeof(ok) / sizeof(ok[0]); i++) if (p == ok[i]) return true;
    return false;
}
// internalroute function handles requests exchanged between the connected services.
static string internalRoute(const string& fullPath, const string& body) {
    string path = fullPath, query;
    size_t q = path.find('?');
    if (q != string::npos) { query = path.substr(q + 1); path = path.substr(0, q); }

    if (path == "/internal/ping") return "{\"ok\":true,\"server\":\"user\"}";
    if (path == "/internal/stats") return apiAdminStats();
    if (path == "/internal/students") {
        Lock g;
        vector<Student*> all; db.collectStudents(all);
        ostringstream o; o << "{\"ok\":true,\"total\":" << all.size() << ",\"students\":[";
        for (size_t i = 0; i < all.size(); i++) { if (i) o << ","; o << studentRowJson(all[i]); }
        o << "]}";
        return o.str();
    }
    if (path == "/internal/student") {
        int target = atoi(qget(query, "sid").c_str());
        return apiDashboard(target);
    }
    if (path == "/internal/act") {
        int target = atoi(qget(query, "sid").c_str());
        string p = qget(query, "p");
        if (!actAllowed(p)) return errJson("This action is not allowed for the admin");
        Session se; se.role = "student"; se.sid = target; se.by = "Admin";
        {
            Lock g;
            Student* st = db.getStudentById(target);
            if (!st) return errJson("Student not found");
            se.username = st->getUsername(); se.name = st->getName();
        }
        return studentRoute(p, "", body, se);
    }
    if (path == "/internal/activity") {
        EvLock g;
        ostringstream o; o << "{\"ok\":true,\"items\":[";
        size_t start = g_acts.size() > 50 ? g_acts.size() - 50 : 0;
        for (size_t i = start; i < g_acts.size(); i++) {
            if (i > start) o << ",";
            o << "{\"type\":\"" << g_acts[i].type << "\",\"ts\":" << g_acts[i].ts << ",\"sid\":" << g_acts[i].sid
              << ",\"text\":\"" << jesc(g_acts[i].text) << "\"}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/internal/inbox") {
        EvLock g;
        ostringstream o; o << "{\"ok\":true,\"items\":[";
        for (size_t i = 0; i < g_inbox.size(); i++) {
            if (i) o << ",";
            o << "{\"ts\":" << g_inbox[i].ts << ",\"sid\":" << g_inbox[i].sid << ",\"name\":\"" << jesc(g_inbox[i].name)
              << "\",\"text\":\"" << jesc(g_inbox[i].text) << "\"}";
        }
        o << "]}";
        return o.str();
    }
    if (path == "/internal/log") {
        string type = jget(body, "type"), text = jgetText(body, "text");
        if (type != "email" && type != "email_failed") return errJson("bad type");
        emitAdmin(type, 0, text);
        return "{\"ok\":true}";
    }
    if (path == "/internal/announce") {
        string msg = jgetText(body, "message");
        int target = jgetInt(body, "target");
        if (msg.empty() || msg.size() > 300) return errJson("Message must be 1-300 characters");
        long ts = (long)time(nullptr);
        {
            EvLock g;
            Announcement a; a.ts = ts; a.target = target; a.text = msg;
            g_anns.push_back(a);
            if (g_anns.size() > 30) g_anns.pop_front();
        }
        string js = evJson(ts, "announcement", target, msg, ",\"from\":\"Admin\",\"target\":" + S(target));
        if (target > 0) pushTo("student", target, js); else pushTo("student", -1, js);
        emitAdmin("announcement", target, string("Admin sent a message to ") + (target > 0 ? "student #" + S(target) : string("all students")) + ": " + msg);
        return "{\"ok\":true}";
    }
    if (path == "/internal/student/delete") {
        int target = jgetInt(body, "target");
        string nm;
        {
            Lock g;
            Student* st = db.getStudentById(target);
            if (st) nm = st->getName();
            if (!db.deleteStudent(target)) return errJson("Not found");
        }
        dropSessionsOf(target);
        pushTo("student", target, evJson((long)time(nullptr), "kicked", target, "Your account was removed by the admin", ""));
        emitAdmin("student_deleted", target, "Student " + nm + " (#" + S(target) + ") was deleted", ",\"target\":" + S(target));
        return "{\"ok\":true}";
    }
    if (path == "/internal/student/deleteall") {
        if (jget(body, "confirm") != "DELETE ALL") return errJson("Confirmation mismatch");
        int n;
        { Lock g; n = db.deleteAllStudents(); }
        dropSessionsOf(-1);
        pushTo("student", -1, evJson((long)time(nullptr), "kicked", 0, "All accounts were removed by the admin", ""));
        emitAdmin("student_deleted", 0, "All students were deleted (" + S(n) + ")", ",\"target\":0");
        return "{\"ok\":true,\"removed\":" + S(n) + "}";
    }
    return errJson("unknown internal route");
}

// endswith function checks whether text ends with the supplied suffix.
static bool endsWith(const string& s, const string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}
// sendallok function sends the requested message to its intended recipient.
static bool sendAllOk(SOCKET s, const string& d) {
    int flags = 0;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif
    size_t sent = 0;
    while (sent < d.size()) {
        int n = (int)::send(s, d.c_str() + sent, (int)(d.size() - sent), flags);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}
static void sendAll(SOCKET s, const string& d) { sendAllOk(s, d); }
static string g_front = "frontend/";

// findfrontend function locates the folder that contains the browser pages.
static void findFrontend() {
    const char* cands[] = { "frontend/", "../frontend/", "../../frontend/", "../Project cli/frontend/" };
    for (size_t i = 0; i < sizeof(cands) / sizeof(cands[0]); i++) {
        ifstream f((string(cands[i]) + "index.html").c_str(), ios::binary);
        if (f) { g_front = cands[i]; return; }
    }
}

// servefile function returns the requested page or static file to the browser.
static bool serveFile(SOCKET s, const string& rawPath) {
    string path = rawPath;
    size_t qm = path.find('?');
    if (qm != string::npos) path = path.substr(0, qm);
    string rel = (path == "/") ? "index.html" : path.substr(1);
    if (rel.find("..") != string::npos) return false;
    string base = g_front;
    ifstream f((base + rel).c_str(), ios::binary);
    if (!f) return false;
    stringstream ss; ss << f.rdbuf();
    string body = ss.str();
    string ct = "text/plain";
    if (endsWith(rel, ".html")) ct = "text/html";
    else if (endsWith(rel, ".css")) ct = "text/css";
    else if (endsWith(rel, ".js")) ct = "application/javascript";
    else if (endsWith(rel, ".png")) ct = "image/png";
    else if (endsWith(rel, ".gif")) ct = "image/gif";
    else if (endsWith(rel, ".svg")) ct = "image/svg+xml";
    sendAll(s, "HTTP/1.1 200 OK\r\nContent-Type: " + ct + "; charset=utf-8\r\nCache-Control: no-cache\r\nContent-Length: "
        + S(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
    return true;
}
// recvrequest function reads an http request from a connected browser.
static string recvRequest(SOCKET s) {
    string req; char buf[4096];
    size_t headEnd = string::npos;
    while (headEnd == string::npos) {
        int n = (int)::recv(s, buf, sizeof(buf), 0);
        if (n <= 0) return req;
        req.append(buf, n);
        headEnd = req.find("\r\n\r\n");
        if (req.size() > 2 * 1024 * 1024) break;
    }
    if (headEnd == string::npos) return req;
    int need = 0;
    size_t cl = req.find("Content-Length:");
    if (cl != string::npos) need = atoi(req.c_str() + cl + 15);
    string body = req.substr(headEnd + 4);
    while ((int)body.size() < need) {
        int n = (int)::recv(s, buf, sizeof(buf), 0);
        if (n <= 0) break;
        body.append(buf, n);
    }
    return req.substr(0, headEnd + 4) + body;
}
// headerget function returns a named value from the http request headers.
static string headerGet(const string& req, const string& name) {
    size_t he = req.find("\r\n\r\n");
    string head = req.substr(0, he == string::npos ? req.size() : he);
    string low = head;
    for (size_t i = 0; i < low.size(); i++) low[i] = (char)tolower((unsigned char)low[i]);
    string key = "\r\n";
    for (size_t i = 0; i < name.size(); i++) key += (char)tolower((unsigned char)name[i]);
    key += ":";
    size_t p = low.find(key);
    if (p == string::npos) return "";
    p += key.size();
    size_t e = head.find("\r\n", p);
    string v = head.substr(p, e == string::npos ? string::npos : e - p);
    size_t a = v.find_first_not_of(" \t");
    size_t z = v.find_last_not_of(" \t");
    return a == string::npos ? "" : v.substr(a, z - a + 1);
}



// serveevents function streams live server events to the connected browser.
static void serveEvents(SOCKET s, const string& token, bool link = false) {
    Session se;
    if (link) { se.role = "admin"; se.sid = 0; se.username = "link"; se.name = "Admin"; }
    else if (!getSession(token, se)) {
        string j = authErr();
        sendAll(s, string("HTTP/1.1 401 Unauthorized\r\nContent-Type: application/json\r\n") + "Content-Length: " + S(j.size()) + "\r\nConnection: close\r\n\r\n" + j);
        closesocket(s);
        return;
    }
    if (!sendAllOk(s, "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream; charset=utf-8\r\nCache-Control: no-cache\r\nConnection: keep-alive\r\nX-Accel-Buffering: no\r\n\r\nretry: 3000\n\n")) {
        closesocket(s);
        return;
    }
    EvClient* c = new EvClient();
    c->s = s; c->role = se.role; c->sid = se.sid; c->token = token;
    bool firstForSid = false;
    {
        EvLock g;
        bool had = false;
        for (size_t i = 0; i < g_clients.size(); i++)
            if (g_clients[i]->role == c->role && g_clients[i]->sid == c->sid) had = true;
        firstForSid = !had;
        g_clients.push_back(c);
        c->q.push_back("data: {\"type\":\"hello\",\"role\":\"" + se.role + "\"}\n\n");
    }
    if (se.role == "student" && firstForSid)
        pushTo("admin", -1, evJson((long)time(nullptr), "presence", se.sid, se.name + " is online", ",\"online\":true"));

    bool ok = true;
    int idle = 0, sinceCheck = 0;
    while (ok) {
        string out;
        {
            EvLock g;
            while (!c->q.empty()) { out += c->q.front(); c->q.pop_front(); }
        }
        if (!out.empty()) { idle = 0; ok = sendAllOk(s, out); }
        else if (idle >= 15000) { idle = 0; ok = sendAllOk(s, ": ping\n\n"); }
        if (ok && sinceCheck >= 3000) {
            sinceCheck = 0;
            Session tmp;
            if (!link && !getSession(token, tmp)) {
                string last;
                { EvLock g; while (!c->q.empty()) { last += c->q.front(); c->q.pop_front(); } }
                if (!last.empty()) sendAllOk(s, last);
                break;
            }
        }
        sleepMs(300);
        idle += 300; sinceCheck += 300;
    }
    bool lastForSid = true;
    {
        EvLock g;
        for (vector<EvClient*>::iterator it = g_clients.begin(); it != g_clients.end(); ++it)
            if (*it == c) { g_clients.erase(it); break; }
        for (size_t i = 0; i < g_clients.size(); i++)
            if (g_clients[i]->role == c->role && g_clients[i]->sid == c->sid) lastForSid = false;
    }
    if (se.role == "student" && lastForSid)
        pushTo("admin", -1, evJson((long)time(nullptr), "presence", se.sid, se.name + " went offline", ",\"online\":false"));
    delete c;
    closesocket(s);
}

// handleclient function reads a client request and sends the matching response.
static void handleClient(SOCKET s) {
    string req = recvRequest(s);
    if (!req.empty()) {
        istringstream ls(req);
        string method, path, ver;
        ls >> method >> path >> ver;
        if (path.rfind("/internal/", 0) == 0) {
            string q;
            size_t qm = path.find('?');
            if (qm != string::npos) q = path.substr(qm + 1);
            string key = headerGet(req, "X-Link-Key");
            if (key.empty()) key = qget(q, "key");
            if (g_linkKey.empty() || key != g_linkKey) {
                string j = errJson("Forbidden");
                sendAll(s, "HTTP/1.1 403 Forbidden\r\nContent-Type: application/json\r\nContent-Length: " + S(j.size()) + "\r\nConnection: close\r\n\r\n" + j);
                closesocket(s);
                return;
            }
            if (path.rfind("/internal/events", 0) == 0) { serveEvents(s, "", true); return; }
            string body;
            size_t b = req.find("\r\n\r\n");
            if (b != string::npos) body = req.substr(b + 4);
            string json = internalRoute(path, body);
            sendAll(s, "HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\nCache-Control: no-store\r\nContent-Length: " + S(json.size()) + "\r\nConnection: close\r\n\r\n" + json);
            closesocket(s);
            return;
        }
        if (path.rfind("/api/events", 0) == 0) {
            string q;
            size_t qm = path.find('?');
            if (qm != string::npos) q = path.substr(qm + 1);
            serveEvents(s, qget(q, "token"));
            return;
        }
        if (path.rfind("/api/", 0) == 0) {
            string body;
            size_t b = req.find("\r\n\r\n");
            if (b != string::npos) body = req.substr(b + 4);
            string json = apiRoute(method, path, body, headerGet(req, "X-Token"));
            sendAll(s, string("HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\nCache-Control: no-store\r\n") + "Content-Length: "
                + S(json.size()) + "\r\nConnection: close\r\n\r\n" + json);
        }
        else if (!serveFile(s, path)) {
            string nf = "Not found";
            sendAll(s, "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nContent-Length: " + S(nf.size()) + "\r\nConnection: close\r\n\r\n" + nf);
        }
    }
    closesocket(s);
}

// runwebserver function starts the requested service operation.
void runWebServer(int port) {
    ensureLockInit();
    findFrontend();
    loadLinkCfg();
    srand((unsigned)time(nullptr));
    loadActivityFile();
    loadInboxFile();
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#endif
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { cout << "[WEB] Winsock fail" << endl; return; }
#endif
    SOCKET srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) { cout << "[WEB] Socket fail" << endl; return; }
#ifndef _WIN32
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);
    if (::bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) { cout << "[WEB] Port " << port << " busy" << endl; return; }
    ::listen(srv, 64);
    cout << "=============================================\n";
    cout << "  StudyPilot USER server (students)\n";
    cout << "  Student site : http://localhost:" << port << "/\n";
    cout << "  Frontend dir : " << g_front << "\n";
    cout << "  Admin link   : same port, /internal/* (needs key from link.cfg)\n";
    cout << "  Press Ctrl+C to stop\n";
    cout << "=============================================" << endl;
#ifdef _WIN32
    system(("start \"\" http://localhost:" + S(port)).c_str());
#endif
    while (true) {
        SOCKET c = ::accept(srv, nullptr, nullptr);
        if (c == INVALID_SOCKET) continue;
        detachTask([c] { handleClient(c); });
    }
}