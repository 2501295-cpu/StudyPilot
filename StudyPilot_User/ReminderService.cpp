// reminderservice implementation checks deadlines and sends reminders.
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


// todaystring function returns today date in the format used by reminder records.
static string todayString() {
    time_t now = time(nullptr);
    tm* lt = localtime(&now);
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", lt);
    return string(buf);
}

// logfilename function returns the file used to store reminder history.
static string logFileName(int studentId) {
    return "reminders_student_" + to_string(studentId) + ".log";
}


// taskkey function creates a stable key for identifying a task.
static string taskKey(const EmailTaskInfo& t) {
    return t.courseID + "|" + t.title + "|" + t.deadline;
}

// endswith function checks whether text ends with the supplied suffix.
static bool endsWith(const string& s, const string& suffix) {
    if (s.size() < suffix.size()) {
        return false;
    }
    return s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}


// wassenttoday function checks whether a reminder was already sent today.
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



// marksenttoday function records that a reminder was sent today.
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


// checkandsendreminders function finds due tasks and sends reminders that are still needed.
int checkAndSendReminders(int studentId, const string& username, const string& email, TaskList& taskList, bool verbose) {
    vector<EmailTaskInfo> all;
    taskList.getEmailTasks(all);
    string today = todayString();
    vector<EmailTaskInfo> urgent;
    for (const auto& t : all) {
        if (t.daysLeft == -9999) {
            continue;
        }
        if (t.daysLeft > REMINDER_DAYS) {
            continue;
        }
        if (wasSentToday(studentId, taskKey(t), today)) {
            continue;
        }
        urgent.push_back(t);
    }
    if (urgent.empty()) {
        if (verbose) {
            cout << "[AUTO-CHECK] No new urgent deadlines (within " << REMINDER_DAYS << " days)." << endl;
        }
        return 0;
    }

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


// runglobalreminderscan function starts the requested service operation.
int runGlobalReminderScan() {
    ifstream file("students.csv");
    if (!file.is_open()) {
        cout << "[SCAN] students.csv not found!" << endl;
        return 0;
    }
    string line;
    getline(file, line);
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

    }
    cout << "=== Done: " << studentsScanned << " student(s) scanned, "
        << emailsSent << " email(s) sent ===" << endl;
    return emailsSent;
}