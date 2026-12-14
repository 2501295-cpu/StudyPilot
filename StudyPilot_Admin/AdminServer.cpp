// adminserver implementation accepts admin connections and handles api requests.









#define _CRT_SECURE_NO_WARNINGS
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#endif
#include "AdminServer.h"
#include "AdminMailer.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <pthread.h>
#include <csignal>
#endif
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <deque>
#include <functional>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <ctime>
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
static string S(T v) { ostringstream o; o << v; return o.str(); }


#ifdef _WIN32
// mtx struct stores a mutex used to protect shared server data.
struct Mtx {
    CRITICAL_SECTION cs;
    Mtx() { InitializeCriticalSection(&cs); }
    void lock() { EnterCriticalSection(&cs); }
    void unlock() { LeaveCriticalSection(&cs); }
};
static void sleepMs(int ms) { Sleep(ms); }
static DWORD WINAPI taskThunk(LPVOID p) { function<void()>* j = static_cast<function<void()>*>(p); (*j)(); delete j; return 0; }
// detachtask function starts the supplied work on a separate worker thread.
static void detachTask(function<void()> job) {
    function<void()>* h = new function<void()>(job);
    HANDLE t = CreateThread(nullptr, 0, taskThunk, h, 0, nullptr);
    if (t) CloseHandle(t); else delete h;
}
#else
// mtx struct stores a mutex used to protect shared server data.
struct Mtx {
    pthread_mutex_t m;
    Mtx() { pthread_mutex_init(&m, nullptr); }
    void lock() { pthread_mutex_lock(&m); }
    void unlock() { pthread_mutex_unlock(&m); }
};
static void sleepMs(int ms) { usleep(ms * 1000); }
static void* taskThunk(void* p) { function<void()>* j = static_cast<function<void()>*>(p); (*j)(); delete j; return nullptr; }
// detachtask function starts the supplied work on a separate worker thread.
static void detachTask(function<void()> job) {
    function<void()>* h = new function<void()>(job);
    pthread_t th;
    if (pthread_create(&th, nullptr, taskThunk, h) == 0) pthread_detach(th); else delete h;
}
#endif
// guard struct releases the shared lock when the guarded operation ends.
struct Guard { Mtx& m; explicit Guard(Mtx& x) : m(x) { m.lock(); } ~Guard() { m.unlock(); } };
static Mtx g_stateMx;
static Mtx g_evMx;
static Mtx g_mailMx;


// jesc function escapes text so it can be safely included in json.
static string jesc(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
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
        else if (c == '%' && i + 2 < s.size()) { int v = 0; istringstream iss(s.substr(i + 1, 2)); iss >> hex >> v; o += (char)v; i += 2; }
        else o += c;
    }
    return o;
}
// urlencode function encodes text so it can be safely placed in a url.
static string urlEncode(const string& s) {
    static const char* hx = "0123456789ABCDEF";
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = (unsigned char)s[i];
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
        else { o += '%'; o += hx[c >> 4]; o += hx[c & 15]; }
    }
    return o;
}
// qget function returns a named value from the url query string.
static string qget(const string& q, const string& key) {
    size_t pos = 0;
    while (pos < q.size()) {
        size_t amp = q.find('&', pos);
        if (amp == string::npos) amp = q.size();
        string pr = q.substr(pos, amp - pos);
        size_t eq = pr.find('=');
        if (eq != string::npos && pr.substr(0, eq) == key) return urlDecode(pr.substr(eq + 1));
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
            else if (c == 'r') {}
            else if (c == 'u' && q + 4 < b.size()) { int v = 0; istringstream iss(b.substr(q + 1, 4)); iss >> hex >> v; out += (v < 128 ? (char)v : '?'); q += 4; }
            else out += c;
        }
        else out += b[q];
        q++;
    }
    return out;
}
static string errJson(const string& m) { return "{\"ok\":false,\"error\":\"" + jesc(m) + "\"}"; }
static string authErr() { return "{\"ok\":false,\"auth\":false,\"error\":\"Please log in again\"}"; }
static string lowerStr(string s) { for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]); return s; }
// trimstr function removes extra spaces from the start and end of text.
static string trimStr(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}
// cleanfield function removes unwanted characters from an input field.
static string cleanField(string s) {
    for (size_t i = 0; i < s.size(); i++) if (s[i] == '\t' || s[i] == '\n' || s[i] == '\r') s[i] = ' ';
    return s;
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
// maketoken function creates the requested result from the available data.
static string makeToken() {
    static unsigned long counter = 0;
    ostringstream o;
    o << time(nullptr) << "|" << clock() << "|" << rand() << "|" << rand() << "|" << (++counter) << "|" << (long)(size_t)&o;
    return sha256(o.str()).substr(0, 40);
}


// isadmincred function checks whether the supplied username and password belong to an admin.
static bool isAdminCred(const string& u, const string& p) {
    return (u == "AS" && p == "as@123") || (u == "ar" && p == "ar@123") || (u == "SQ" && p == "SQ@123");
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
// setrecvtimeout function updates the related value or status.
static void setRecvTimeout(SOCKET s, int ms) {
#ifdef _WIN32
    DWORD t = (DWORD)ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&t, sizeof(t));
#else
// timeval struct groups the values needed to represent the related data.
    struct timeval tv; tv.tv_sec = ms / 1000; tv.tv_usec = (ms % 1000) * 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}


static string g_userHost = "127.0.0.1";
static int g_userPort = 8081;
static string g_linkKey;
static bool g_linkUp = false;

// loadlinkcfg function loads the saved or server data needed by the application.
static void loadLinkCfg() {
    ifstream f("link.cfg");
    string line;
    while (f && getline(f, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        line = trimStr(line);
        if (line.rfind("key=", 0) == 0) g_linkKey = trimStr(line.substr(4));
        else if (line.rfind("host=", 0) == 0) g_userHost = trimStr(line.substr(5));
        else if (line.rfind("port=", 0) == 0) { int p = atoi(line.substr(5).c_str()); if (p > 0 && p < 65536) g_userPort = p; }
    }
    if (g_linkKey.size() < 8) cout << "[LINK] link.cfg missing or key too short - the User program will refuse this admin" << endl;
    cout << "[LINK] user server = " << g_userHost << ":" << g_userPort << endl;
}
// dialuser function opens a network connection to the student service.
static SOCKET dialUser() {
// addrinfo struct groups the values needed to represent the related data.
    struct addrinfo hints, *res = nullptr;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(g_userHost.c_str(), S(g_userPort).c_str(), &hints, &res) != 0 || !res) return INVALID_SOCKET;
    SOCKET s = ::socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == INVALID_SOCKET) { freeaddrinfo(res); return INVALID_SOCKET; }
    if (::connect(s, res->ai_addr, (int)res->ai_addrlen) != 0) { closesocket(s); freeaddrinfo(res); return INVALID_SOCKET; }
    freeaddrinfo(res);
    return s;
}

// linkcall function sends a request through the connection to the student service.
static bool linkCall(const string& path, const string& body, string& out) {
    out.clear();
    SOCKET s = dialUser();
    if (s == INVALID_SOCKET) return false;
    setRecvTimeout(s, 12000);
    string req = string(body.empty() ? "GET " : "POST ") + path + " HTTP/1.1\r\nHost: user\r\nX-Link-Key: " + g_linkKey +
        "\r\nContent-Type: application/json\r\nContent-Length: " + S(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    if (!sendAllOk(s, req)) { closesocket(s); return false; }
    string raw; char buf[8192];
    while (true) {
        int n = (int)::recv(s, buf, sizeof(buf), 0);
        if (n <= 0) break;
        raw.append(buf, n);
    }
    closesocket(s);
    size_t he = raw.find("\r\n\r\n");
    if (he == string::npos) return false;
    out = raw.substr(he + 4);
    if (raw.compare(0, 12, "HTTP/1.1 200") != 0) {
        if (raw.find(" 403 ") != string::npos && raw.find(" 403 ") < he) out = errJson("Link key rejected by the User program - key in link.cfg must match on both sides");
        else out = errJson("Student server returned an error");
    }
    return true;
}
// linkorerror function returns the service response or a clear connection error.
static string linkOrError(const string& path, const string& body = "") {
    string out;
    if (!linkCall(path, body, out)) return errJson("Student server is not connected. Start the User program (StudyPilot_User).");
    return out;
}


// adminsession struct groups the values needed to represent the related data.
struct AdminSession { string username; };
static map<string, AdminSession> g_sessions;
// evclient struct stores a connected client that receives live events.
struct EvClient { SOCKET s; string token; deque<string> q; };
static vector<EvClient*> g_clients;

// getsession function returns the active session for the supplied token.
static bool getSession(const string& tok, AdminSession& out) {
    if (tok.empty()) return false;
    Guard g(g_stateMx);
    map<string, AdminSession>::iterator it = g_sessions.find(tok);
    if (it == g_sessions.end()) return false;
    out = it->second;
    return true;
}
// pushall function sends a live event to every connected admin client.
static void pushAll(const string& json) {
    Guard g(g_evMx);
    string frame = "data: " + json + "\n\n";
    for (size_t i = 0; i < g_clients.size(); i++) g_clients[i]->q.push_back(frame);
}
static string linkEvent(bool up) { return "{\"type\":\"link\",\"ts\":" + S((long)time(nullptr)) + ",\"online\":" + (up ? "true" : "false") + "}"; }
// setlink function updates the related value or status.
static void setLink(bool up) {
    bool changed;
    { Guard g(g_evMx); changed = (g_linkUp != up); g_linkUp = up; }
    if (changed) {
        cout << (up ? "[LINK] connected to the User program" : "[LINK] lost connection to the User program (retrying...)") << endl;
        pushAll(linkEvent(up));
    }
}
static bool isLinkUp() { Guard g(g_evMx); return g_linkUp; }


// bridgeloop function forwards messages between the admin and student services.
static void bridgeLoop() {
    while (true) {
        SOCKET s = dialUser();
        if (s != INVALID_SOCKET) {
            string req = "GET /internal/events HTTP/1.1\r\nHost: user\r\nX-Link-Key: " + g_linkKey + "\r\nAccept: text/event-stream\r\nConnection: keep-alive\r\n\r\n";
            if (sendAllOk(s, req)) {
                setRecvTimeout(s, 45000);
                string buf; char tmp[4096]; bool header = false;
                while (true) {
                    int n = (int)::recv(s, tmp, sizeof(tmp), 0);
                    if (n <= 0) break;
                    buf.append(tmp, n);
                    if (!header) {
                        size_t he = buf.find("\r\n\r\n");
                        if (he == string::npos) continue;
                        if (buf.compare(0, 12, "HTTP/1.1 200") != 0) break;
                        header = true;
                        buf.erase(0, he + 4);
                        setLink(true);
                    }
                    size_t p;
                    while ((p = buf.find("\n\n")) != string::npos) {
                        string frame = buf.substr(0, p);
                        buf.erase(0, p + 2);
                        istringstream ls(frame);
                        string line;
                        while (getline(ls, line))
                            if (line.rfind("data: ", 0) == 0) pushAll(line.substr(6));
                    }
                }
            }
            closesocket(s);
        }
        setLink(false);
        sleepMs(3000);
    }
}

// adminlog function writes an admin server event to the log.
static void adminLog(const string& type, const string& text) {
    string out;
    string body = "{\"type\":\"" + type + "\",\"text\":\"" + jesc(cleanField(text)) + "\"}";
    if (!linkCall("/internal/log", body, out))
        pushAll("{\"type\":\"" + type + "\",\"ts\":" + S((long)time(nullptr)) + ",\"sid\":0,\"text\":\"" + jesc(cleanField(text)) + "\"}");
}


// studentlite struct stores the student fields needed by the admin page.
struct StudentLite { int sid; string name, username, email; };
// parsestudents function reads student summaries from the service response.
static vector<StudentLite> parseStudents(const string& j) {
    vector<StudentLite> v;
    const string key = "{\"sid\":";
    size_t pos = 0;
    while ((pos = j.find(key, pos)) != string::npos) {
        size_t next = j.find(key, pos + key.size());
        string chunk = next == string::npos ? j.substr(pos) : j.substr(pos, next - pos);
        StudentLite s;
        s.sid = atoi(jget(chunk, "sid").c_str());
        s.name = jgetText(chunk, "name"); s.username = jgetText(chunk, "username"); s.email = jgetText(chunk, "email");
        v.push_back(s);
        pos += key.size();
    }
    return v;
}
// queueadminemails function queues admin e-mails for delivery by the mail service.
static void queueAdminEmails(const vector<pair<string, string> >& targets, const string& subject, const string& message) {
    string body = message + "\n\n--\nAhmed\nWhatsApp: 0333 5808110\nEmail: shiekhahmer1234@gmail.com\nStudyPilot";
    detachTask([targets, subject, body] {
        Guard g(g_mailMx);
        int ok = 0, bad = 0; string failed;
        for (size_t i = 0; i < targets.size(); i++) {
            if (sendAdminEmail(targets[i].second, subject, body)) ok++;
            else { bad++; if (failed.size() < 120) failed += (failed.empty() ? "" : ", ") + targets[i].first; }
        }
        string who = targets.size() == 1 ? targets[0].first + " <" + targets[0].second + ">" : S(targets.size()) + " students";
        if (bad == 0) adminLog("email", "Email sent to " + who + " - \"" + subject + "\"");
        else adminLog("email_failed", "Email FAILED for " + (ok ? S(bad) + " of " + who + " (" + failed + ")" : who) + " - check Gmail settings / internet");
    });
}
// apiemail function handles the related api request and prepares its response.
static string apiEmail(const string& body) {
    string to = trimStr(jgetText(body, "to"));
    string subject = cleanField(trimStr(jgetText(body, "subject")));
    string message = jgetText(body, "message");
    if (to.empty()) return errJson("Type a student name, username or e-mail (or ALL)");
    if (subject.empty() || subject.size() > 150) return errJson("Subject must be 1-150 characters");
    if (trimStr(message).empty() || message.size() > 5000) return errJson("Message must be 1-5000 characters");
    string tl = lowerStr(to);
    bool rawAddress = (tl != "all" && to.find('@') != string::npos);

    vector<StudentLite> all;
    string listJson;
    bool haveList = linkCall("/internal/students", "", listJson);
    if (haveList) all = parseStudents(listJson);
    if (!haveList && !rawAddress) return errJson("Student server is not connected - cannot look up students. (You can still type a full e-mail address.)");

    vector<pair<string, string> > targets;
    int skipped = 0;
    if (tl == "all") {
        for (size_t i = 0; i < all.size(); i++) {
            if (validEmailAddr(all[i].email)) targets.push_back(make_pair(all[i].name, all[i].email)); else skipped++;
        }
        if (targets.empty()) return errJson("No student has a valid e-mail");
    }
    else if (rawAddress) {
        if (!validEmailAddr(to)) return errJson("That e-mail address looks invalid");
        string label = to;
        for (size_t i = 0; i < all.size(); i++) if (lowerStr(all[i].email) == tl) { label = all[i].name; break; }
        targets.push_back(make_pair(label, to));
    }
    else {
        string key = tl;
        if (key[0] == '#') key = key.substr(1);
        int hit = -1, nameHits = 0, nameHit = -1;
        for (size_t i = 0; i < all.size(); i++) {
            if (lowerStr(all[i].username) == key || S(all[i].sid) == key) { hit = (int)i; break; }
            string nm = lowerStr(all[i].name);
            if (nm == key) { hit = (int)i; break; }
            if (nm.find(key) != string::npos) { nameHits++; nameHit = (int)i; }
        }
        if (hit < 0 && nameHits == 1) hit = nameHit;
        if (hit < 0 && nameHits > 1) return errJson("More than one student matches - type the username or e-mail");
        if (hit < 0) return errJson("No student matches \"" + to + "\"");
        if (!validEmailAddr(all[hit].email)) return errJson(all[hit].name + " has no valid e-mail saved");
        targets.push_back(make_pair(all[hit].name, all[hit].email));
    }
    queueAdminEmails(targets, subject, message);
    return "{\"ok\":true,\"count\":" + S(targets.size()) + ",\"skipped\":" + S(skipped) + "}";
}


// apiroute function routes the api request to the matching operation.
static string apiRoute(const string& fullPath, const string& body, const string& headerToken) {
    string path = fullPath, query;
    size_t q = path.find('?');
    if (q != string::npos) { query = path.substr(q + 1); path = path.substr(0, q); }
    string token = headerToken.empty() ? qget(query, "token") : headerToken;

    if (path == "/api/login") {
        string u = jget(body, "username"), p = jget(body, "password");
        if (!isAdminCred(u, p)) { sleepMs(700); return errJson("Invalid admin credentials"); }
        AdminSession se; se.username = u;
        string tok = makeToken();
        { Guard g(g_stateMx); g_sessions[tok] = se; }
        return "{\"ok\":true,\"role\":\"admin\",\"sid\":0,\"name\":\"Admin\",\"username\":\"" + jesc(u) + "\",\"email\":\"\",\"hasProfile\":true,\"token\":\"" + tok + "\"}";
    }
    AdminSession se;
    if (!getSession(token, se)) return authErr();

    if (path == "/api/me")
        return "{\"ok\":true,\"role\":\"admin\",\"sid\":0,\"name\":\"Admin\",\"username\":\"" + jesc(se.username) + "\",\"email\":\"\",\"hasProfile\":true,\"link\":" + (isLinkUp() ? "true" : "false") + ",\"token\":\"" + token + "\"}";
    if (path == "/api/logout") { Guard g(g_stateMx); g_sessions.erase(token); return "{\"ok\":true}"; }

    if (path == "/api/admin/stats") {
        string r = linkOrError("/internal/stats");
        if (r.size() > 1 && r[r.size() - 1] == '}' && r.find("\"ok\":true") != string::npos)
            r = r.substr(0, r.size() - 1) + ",\"link\":true}";
        return r;
    }
    if (path == "/api/students") return linkOrError("/internal/students");
    if (path == "/api/admin/student") return linkOrError("/internal/student?sid=" + urlEncode(qget(query, "target")));
    if (path == "/api/admin/activity") return linkOrError("/internal/activity");
    if (path == "/api/admin/inbox") return linkOrError("/internal/inbox");
    if (path == "/api/admin/announce") {
        string msg = jgetText(body, "message");
        int target = atoi(jget(body, "target").c_str());
        return linkOrError("/internal/announce", "{\"message\":\"" + jesc(msg) + "\",\"target\":" + S(target) + "}");
    }
    if (path == "/api/student/delete") return linkOrError("/internal/student/delete", body.empty() ? "{}" : body);
    if (path == "/api/student/deleteall") return linkOrError("/internal/student/deleteall", body.empty() ? "{}" : body);
    if (path == "/api/admin/act") {
        string target = qget(query, "target"), p = qget(query, "p");
        if (p.rfind("/api/", 0) != 0) return errJson("bad action");
        return linkOrError("/internal/act?sid=" + urlEncode(target) + "&p=" + urlEncode(p), body.empty() ? "{}" : body);
    }
    if (path == "/api/admin/email") return apiEmail(body);
    return errJson("unknown route");
}


static string g_front = "frontend/";
static bool endsWith(const string& s, const string& suf) { return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0; }
// findfrontend function locates the folder that contains the browser pages.
static void findFrontend() {
    const char* cands[] = { "frontend/", "../frontend/", "../StudyPilot_Admin/frontend/" };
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
    ifstream f((g_front + rel).c_str(), ios::binary);
    if (!f) return false;
    stringstream ss; ss << f.rdbuf();
    string body = ss.str(), ct = "text/plain";
    if (endsWith(rel, ".html")) ct = "text/html";
    else if (endsWith(rel, ".css")) ct = "text/css";
    else if (endsWith(rel, ".js")) ct = "application/javascript";
    else if (endsWith(rel, ".png")) ct = "image/png";
    else if (endsWith(rel, ".svg")) ct = "image/svg+xml";
    sendAll(s, "HTTP/1.1 200 OK\r\nContent-Type: " + ct + "; charset=utf-8\r\nCache-Control: no-cache\r\nContent-Length: " + S(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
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
    string low = lowerStr(head);
    string key = "\r\n" + lowerStr(name) + ":";
    size_t p = low.find(key);
    if (p == string::npos) return "";
    p += key.size();
    size_t e = head.find("\r\n", p);
    string v = head.substr(p, e == string::npos ? string::npos : e - p);
    size_t a = v.find_first_not_of(" \t"), z = v.find_last_not_of(" \t");
    return a == string::npos ? "" : v.substr(a, z - a + 1);
}

// serveevents function streams live server events to the connected browser.
static void serveEvents(SOCKET s, const string& token) {
    AdminSession se;
    if (!getSession(token, se)) {
        string j = authErr();
        sendAll(s, "HTTP/1.1 401 Unauthorized\r\nContent-Type: application/json\r\nContent-Length: " + S(j.size()) + "\r\nConnection: close\r\n\r\n" + j);
        closesocket(s);
        return;
    }
    if (!sendAllOk(s, "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream; charset=utf-8\r\nCache-Control: no-cache\r\nConnection: keep-alive\r\nX-Accel-Buffering: no\r\n\r\nretry: 3000\n\n")) {
        closesocket(s);
        return;
    }
    EvClient* c = new EvClient();
    c->s = s; c->token = token;
    {
        Guard g(g_evMx);
        g_clients.push_back(c);
        c->q.push_back("data: {\"type\":\"hello\",\"role\":\"admin\",\"link\":" + string(g_linkUp ? "true" : "false") + "}\n\n");
    }
    bool ok = true; int idle = 0, sinceCheck = 0;
    while (ok) {
        string out;
        { Guard g(g_evMx); while (!c->q.empty()) { out += c->q.front(); c->q.pop_front(); } }
        if (!out.empty()) { idle = 0; ok = sendAllOk(s, out); }
        else if (idle >= 15000) { idle = 0; ok = sendAllOk(s, ": ping\n\n"); }
        if (ok && sinceCheck >= 3000) {
            sinceCheck = 0;
            AdminSession tmp;
            if (!getSession(token, tmp)) break;
        }
        sleepMs(300);
        idle += 300; sinceCheck += 300;
    }
    {
        Guard g(g_evMx);
        for (vector<EvClient*>::iterator it = g_clients.begin(); it != g_clients.end(); ++it)
            if (*it == c) { g_clients.erase(it); break; }
    }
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
            string json = apiRoute(path, body, headerGet(req, "X-Token"));
            sendAll(s, "HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\nCache-Control: no-store\r\nContent-Length: " + S(json.size()) + "\r\nConnection: close\r\n\r\n" + json);
        }
        else if (!serveFile(s, path)) {
            string nf = "Not found";
            sendAll(s, "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nContent-Length: " + S(nf.size()) + "\r\nConnection: close\r\n\r\n" + nf);
        }
    }
    closesocket(s);
}

// runadminserver function starts the requested service operation.
void runAdminServer(int port) {
    findFrontend();
    loadLinkCfg();
    srand((unsigned)time(nullptr));
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#endif
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { cout << "[ADMIN] Winsock fail" << endl; return; }
#endif
    SOCKET srv = ::socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) { cout << "[ADMIN] Socket fail" << endl; return; }
#ifndef _WIN32
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);
    if (::bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) { cout << "[ADMIN] Port " << port << " busy" << endl; return; }
    ::listen(srv, 64);
    cout << "=============================================\n";
    cout << "  StudyPilot ADMIN program\n";
    cout << "  Admin site   : http://localhost:" << port << "/\n";
    cout << "  Frontend dir : " << g_front << "\n";
    cout << "  Student side : " << g_userHost << ":" << g_userPort << "  (start StudyPilot_User too)\n";
    cout << "  Press Ctrl+C to stop\n";
    cout << "=============================================" << endl;
    detachTask([] { bridgeLoop(); });
#ifdef _WIN32
    system(("start \"\" http://localhost:" + S(port)).c_str());
#endif
    while (true) {
        SOCKET c = ::accept(srv, nullptr, nullptr);
        if (c == INVALID_SOCKET) continue;
        detachTask([c] { handleClient(c); });
    }
}