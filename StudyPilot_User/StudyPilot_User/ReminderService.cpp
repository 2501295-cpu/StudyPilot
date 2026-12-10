#define _CRT_SECURE_NO_WARNINGS
#include "ReminderService.h"
#include "EmailSender.h"
#include "CsvUtils.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <ctime>
using namespace std;

// date function
static string todayString() {
    time_t now = time(nullptr);
    tm* lt = localtime(&now);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", lt);
    return string(buf);
}

static string logFileName(int studentId) {
    return "reminders_student_" + to_string(studentId) + ".log";
}

// Task ki unique key (course + title + deadline)
static string taskKey(const EmailTaskInfo& t) {
    return t.courseID + "|" + t.title + "|" + t.deadline;
}

static bool endsWith(const string& s, const string& suffix) {
    if (s.size() < suffix.size()) {
        return false;
    }
    return s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// sent check
static bool wasSentToday(int studentId, const string& key, const string& today) {
    ifstream file(logFileName(studentId));
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line == key + "|" + today) {
            return true;
        }
    }
    return false;
}

// Reminder bhej di -> log mein likho.
// Sirf AAJ ki entries rakhte hain (file khud clean hoti rehti hai).
static void markSentToday(int studentId, const string& key, const string& today) {
    vector<string> keep;
    string suffix = "|" + today;
    ifstream in(logFileName(studentId));
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (endsWith(line, suffix)) {
            keep.push_back(line);
        }
    }
    in.close();
    keep.push_back(key + suffix);
    ofstream out(logFileName(studentId));
    for (const auto& l : keep) {
        out << l << "\n";
    }
}

// per-student automatic check
int checkAndSendReminders(int studentId, const string& username, const string& email, TaskList& taskList, bool verbose) {
    vector<EmailTaskInfo> all;
    taskList.getEmailTasks(all);
    string today = todayString();
    vector<EmailTaskInfo> urgent;
    for (const auto& t : all) {
        if (t.daysLeft == -9999) {
            continue;    // invalid date -> skip
        }
        if (t.daysLeft > REMINDER_DAYS) {
            continue;    // abhi door hai
        }
        if (wasSentToday(studentId, taskKey(t), today)) {
            continue;    // aaj ki reminder already gayi
        }
        urgent.push_back(t);
    }
    if (urgent.empty()) {
        if (verbose) {
            cout << "[AUTO-CHECK] No new urgent deadlines (within " << REMINDER_DAYS << " days)." << endl;
        }
        return 0;
    }
    // Sabse urgent pehle
    sort(urgent.begin(), urgent.end(), [](const EmailTaskInfo& a, const EmailTaskInfo& b) {
        return a.daysLeft < b.daysLeft;
        });
    cout << "\n[AUTO-REMINDER] " << urgent.size() << " task(s) due soon/overdue!" << endl;
    cout << "[AUTO-REMINDER] Sending email to " << email << " ..." << endl;
    if (sendDeadlineReminderEmail(username, email, urgent)) {
        for (const auto& t : urgent) {
            markSentToday(studentId, taskKey(t), today);
        }
        cout << "[AUTO-REMINDER] Email sent automatically!" << endl;
        cout << "                (In tasks ki next reminder kal jayegi, agar pending rahe)" << endl;
        return 1;
    }
    cout << "[AUTO-REMINDER] Email failed - next check par dobara try hogi." << endl;
    return 0;
}

// reminder scan
int runGlobalReminderScan() {
    ifstream file("students.csv");
    if (!file.is_open()) {
        cout << "[SCAN] students.csv not found!" << endl;
        return 0;
    }
    string line;
    getline(file, line);    // header skip
    int emailsSent = 0;
    int studentsScanned = 0;
    cout << "=== StudyPilot Automatic Reminder Scan ===" << endl;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        vector<string> f = splitLine(line);
        if (f.size() != 5) {
            continue;
        }
        int id;
        if (!toIntSafe(f[0], id) || id <= 0) {
            continue;
        }
        string username = f[2];
        string email = f[4];
        if (email.empty()) {
            continue;
        }
        TaskList tl;
        tl.loadFromFile(id);
        ++studentsScanned;
        cout << "[SCAN] " << username << " ... " << flush;
        int sent = checkAndSendReminders(id, username, email, tl, false);
        emailsSent += sent;
        if (sent == 0) {
            cout << "no new reminders" << endl;
        }
        // tl ka destructor tasks free kar deta hai - no leak
    }
    cout << "=== Done: " << studentsScanned << " student(s) scanned, "
        << emailsSent << " email(s) sent ===" << endl;
    return emailsSent;
}