// emailsender implementation builds and sends study task e-mails.
#define _CRT_SECURE_NO_WARNINGS
#include "EmailSender.h"
#include <iostream>
#include "ctime"
#include <iomanip>
#include <sstream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cmath>
using namespace std;

static const string GMAIL_USER = "shiekhahmer1234@gmail.com";
static const string GMAIL_APP_PASS = "rhgr hszp ynkg hgdn";
static const string APP_NAME = "StudyPilot";

// psescape function escapes text before passing it to the mail command.
static string psEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '\'') {
            out += "''";
        }
        else {
            out += c;
        }
    }
    return out;
}

// fit function shortens text with an ellipsis so it fits the output column.
static string fit(const string& s, int width) {
    if (static_cast<int>(s.size()) <= width) {
        return s;
    }
    if (width <= 3) {
        return s.substr(0, width);
    }
    return s.substr(0, width - 3) + "...";
}

// statustext function turns a task status into readable text.
static string statusText(int daysLeft) {
    if (daysLeft == -9999) {
        return "invalid date";
    }
    if (daysLeft < 0) {
        return "OVERDUE " + to_string(-daysLeft) + "d";
    }
    if (daysLeft == 0) {
        return "DUE TODAY";
    }
    return to_string(daysLeft) + " day(s) left";
}

// buildwelcomebody function creates the requested result from the available data.
static string buildWelcomeBody(const string& username) {
    ostringstream oss;
    oss << "=================================================\n";
    oss << "         Welcome to " << APP_NAME << "!\n";
    oss << "=================================================\n\n";
    oss << "Hello " << username << ",\n\n";
    oss << "Your student account has been created successfully.\n\n";
    oss << "What you can do with StudyPilot:\n";
    oss << "  - Add your semester courses\n";
    oss << "  - Track assignments, quizzes and exams\n";
    oss << "  - Priority-wise task ranking (smart score)\n";
    oss << "  - Search tasks by title prefix (Trie)\n";
    oss << "  - Progress dashboard with completion bars\n";
    oss << "  - Undo accidentally deleted tasks\n";
    oss << "  - Email yourself reminders and priority lists\n\n";
    oss << "Your courses and tasks are saved privately under\n";
    oss << "your own account - no other student can see them.\n\n";
    oss << "Happy Studying!\n";
    oss << "- The " << APP_NAME << " Team\n";
    oss << "=================================================\n";
    return oss.str();
}

// buildreminderbody function creates the requested result from the available data.
static string buildReminderBody(const string& username, const vector<EmailTaskInfo>& tasks) {
    ostringstream oss;
    oss << "=================================================\n";
    oss << "      " << APP_NAME << " - DEADLINE REMINDER\n";
    oss << "=================================================\n\n";
    oss << "Hello " << username << ",\n\n";
    oss << "These tasks need your attention NOW:\n\n";
    oss << left
        << setw(10) << "Course"
        << setw(26) << "Task"
        << setw(13) << "Deadline"
        << "Status\n";
    oss << "----------------------------------------------------------\n";
    for (const auto& t : tasks) {
        oss << left
            << setw(10) << fit(t.courseID, 9)
            << setw(26) << fit(t.title, 25)
            << setw(13) << t.deadline
            << statusText(t.daysLeft) << "\n";
    }
    oss << "----------------------------------------------------------\n";
    oss << "\nTip: Open StudyPilot -> option 12 (What should I do\n";
    oss << "right now?) to get your top recommendation.\n\n";
    oss << "- " << APP_NAME << "\n";
    oss << "=================================================\n";
    return oss.str();
}

// buildprioritybody function creates the requested result from the available data.
static string buildPriorityBody(const string& username, const vector<EmailTaskInfo>& tasks) {
    ostringstream oss;
    oss << "=================================================\n";
    oss << "     " << APP_NAME << " - YOUR PRIORITY TASK LIST\n";
    oss << "=================================================\n\n";
    oss << "Hello " << username << ",\n\n";
    oss << "Your non-overdue pending tasks, ranked by priority score:\n\n";
    oss << left
        << setw(6) << "Rank"
        << setw(10) << "Course"
        << setw(26) << "Task"
        << setw(13) << "Deadline"
        << setw(9) << "Score"
        << "Hours Left\n";
    oss << "----------------------------------------------------------\n";
    int rank = 1;
    for (const auto& t : tasks) {
        ostringstream score;
        score << fixed << setprecision(2) << t.priorityScore;
        ostringstream hours;
        hours << fixed << setprecision(1) << t.remainingHours;
        oss << left
            << setw(6) << rank
            << setw(10) << fit(t.courseID, 9)
            << setw(26) << fit(t.title, 25)
            << setw(13) << t.deadline
            << setw(9) << score.str()
            << hours.str() << "\n";
        rank++;
    }
    oss << "----------------------------------------------------------\n";
    oss << "\nStart with Rank 1 - it needs your attention the most!\n";
    oss << "Score = Urgency 85% + Workload 5% + Difficulty 5%\n";
    oss << "        + Credit Hours 5%\n\n";
    oss << "- " << APP_NAME << "\n";
    oss << "=================================================\n";
    return oss.str();
}



// sendstudypilotemail function sends the requested message to its intended recipient.
bool sendStudyPilotEmail(const string& toEmail, const string& subject, const string& body) {
    const char* tmp = getenv("TEMP");
    string tempDir = (tmp ? string(tmp) : "C:\\Windows\\Temp");
    string psPath = tempDir + "\\sp_mail.ps1";
    string bodyPath = tempDir + "\\sp_body.txt";
    string logPath = tempDir + "\\sp_log.txt";


    ofstream bodyFile(bodyPath, ios::binary);
    if (!bodyFile.is_open()) {
        cerr << "[Email] Cannot write to temp folder: " << tempDir << "\n";
        return false;
    }
    bodyFile << "\xEF\xBB\xBF";
    bodyFile << body;
    bodyFile.close();


    ofstream ps(psPath, ios::binary);
    if (!ps.is_open()) {
        cerr << "[Email] Cannot create PS script at: " << psPath << "\n";
        return false;
    }
    ps << "\xEF\xBB\xBF";
    ps << "try {\n";
    ps << "    $pass = ConvertTo-SecureString '" << psEscape(GMAIL_APP_PASS) << "' -AsPlainText -Force\n";
    ps << "    $cred = New-Object System.Management.Automation.PSCredential('"
       << psEscape(GMAIL_USER) << "', $pass)\n";
    ps << "    $body = Get-Content -Path '" << psEscape(bodyPath) << "' -Raw -Encoding UTF8\n";
    ps << "    $params = @{\n";
    ps << "        SmtpServer = 'smtp.gmail.com'\n";
    ps << "        Port       = 587\n";
    ps << "        UseSsl     = $true\n";
    ps << "        Credential = $cred\n";
    ps << "        From       = '" << psEscape(GMAIL_USER) << "'\n";
    ps << "        To         = '" << psEscape(toEmail) << "'\n";
    ps << "        Subject    = '" << psEscape(subject) << "'\n";
    ps << "        Body       = $body\n";
    ps << "        Encoding   = [System.Text.Encoding]::UTF8\n";
    ps << "    }\n";
    ps << "    Send-MailMessage @params\n";
    ps << "    Write-Output 'SUCCESS'\n";
    ps << "} catch {\n";
    ps << "    Write-Output \"PSERROR: $($_.Exception.Message)\"\n";
    ps << "    exit 1\n";
    ps << "}\n";
    ps.close();


    string cmd = "powershell.exe -NonInteractive -ExecutionPolicy Bypass"
                 " -File \"" + psPath + "\""
                 " > \"" + logPath + "\" 2>&1";
    int ret = system(cmd.c_str());


    string psOutput;
    ifstream log(logPath);
    if (log.is_open()) {
        string line;
        while (getline(log, line)) {
            psOutput += line + "\n";
        }
        log.close();
    }


    remove(psPath.c_str());
    remove(logPath.c_str());
    remove(bodyPath.c_str());


    if (ret != 0 || psOutput.find("PSERROR") != string::npos) {
        cerr << "\n[Email] FAILED.\n";
        cerr << "------------------\n";
        istringstream ss(psOutput);
        string line;
        while (getline(ss, line)) {
            if (!line.empty()) {
                cerr << "  " << line << "\n";
            }
        }
        return false;
    }

    cout << "[Email] Sent successfully to " << toEmail << "\n";
    return true;
}



// sendwelcomeemail function sends a welcome e-mail to a new student.
bool sendWelcomeEmail(const string& studentUsername, const string& studentEmail) {
    string subject = "Welcome to " + APP_NAME + ", " + studentUsername + "!";
    string body = buildWelcomeBody(studentUsername);
    return sendStudyPilotEmail(studentEmail, subject, body);
}

// senddeadlinereminderemail function sends a reminder for an approaching deadline.
bool sendDeadlineReminderEmail(const string& studentUsername, const string& studentEmail, const vector<EmailTaskInfo>& tasks) {
    if (tasks.empty()) {
        cout << "[Email] No upcoming deadlines to remind about.\n";
        return false;
    }
    string subject = APP_NAME + " Reminder: " + to_string(tasks.size()) + " task(s) need attention!";
    string body = buildReminderBody(studentUsername, tasks);
    return sendStudyPilotEmail(studentEmail, subject, body);
}

// sendprioritylistemail function sends the student a summary of priority tasks.
bool sendPriorityListEmail(const string& studentUsername, const string& studentEmail, const vector<EmailTaskInfo>& tasks) {
    vector<EmailTaskInfo> actionable;
    for (size_t i = 0; i < tasks.size(); i++) {
        if (tasks[i].daysLeft >= 0 && std::isfinite(tasks[i].priorityScore) &&
            tasks[i].priorityScore >= 0.0 && tasks[i].priorityScore <= 100.0)
            actionable.push_back(tasks[i]);
    }
    if (actionable.empty()) {
        cout << "[Email] No active pending tasks with valid deadlines and priority scores to send.\n";
        return false;
    }
    string subject = APP_NAME + " - Your Priority Task List (" + to_string(actionable.size()) + " tasks)";
    string body = buildPriorityBody(studentUsername, actionable);
    return sendStudyPilotEmail(studentEmail, subject, body);
}




// emailprogressbar function builds a text bar showing task progress in an e-mail.
static string emailProgressBar(double pct, int width = 28) {
    int filled = static_cast<int>(pct / 100.0 * width + 0.5);
    if (filled < 0) {
        filled = 0;
    }
    if (filled > width) {
        filled = width;
    }
    return "[" + string(filled, '#') + string(width - filled, '-') + "]";
}

// buildcompletionbody function creates the requested result from the available data.
static string buildCompletionBody(const string& username, const CompletionInfo& info) {

    time_t now = time(nullptr);
    tm* lt = localtime(&now);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", lt);

    string diff = (info.difficulty == 1) ? "Easy" : (info.difficulty == 2) ? "Medium" : "Hard";
    double taskPct = (info.totalTasks > 0) ? (100.0 * info.completedTasks / info.totalTasks) : 0.0;
    double totalHours = info.hoursDone + info.hoursLeft;
    double hoursPct = (totalHours > 0) ? (100.0 * info.hoursDone / totalHours) : 0.0;

    ostringstream oss;
    oss << "=================================================\n";
    oss << "        " << APP_NAME << " - TASK COMPLETED!\n";
    oss << "=================================================\n\n";
    oss << "Well done, " << username << "! \n\n";
    oss << "You just completed:\n\n";
    oss << "  Task       : " << info.title << "\n";
    oss << "  Course     : " << info.courseID << " (" << info.creditHours << " credit hours)\n";
    oss << "  Deadline   : " << info.deadline << "\n";
    oss << fixed << setprecision(1);
    oss << "  Effort     : " << info.estimatedHours << " hours\n";
    oss << "  Difficulty : " << diff << "\n";
    oss << "  Completed  : " << stamp << "\n\n";
    oss << "-------------------------------------------------\n";
    oss << "                 YOUR PROGRESS\n";
    oss << "-------------------------------------------------\n";
    oss << "Tasks    : " << info.completedTasks << " of " << info.totalTasks
        << " completed (" << taskPct << "%)\n";
    oss << "           " << emailProgressBar(taskPct) << "\n";
    oss << "Pending  : " << info.pendingTasks << " task(s) remaining\n\n";
    oss << "Workload : " << info.hoursDone << " h done  |  " << info.hoursLeft << " h left\n";
    oss << "           " << emailProgressBar(hoursPct) << "\n\n";
    if (info.pendingTasks == 0) {
        oss << "ALL TASKS COMPLETE! Outstanding work - enjoy your break!\n";
    }
    else {
        oss << "Keep going! Open StudyPilot -> option 12 to see\n";
        oss << "what you should tackle next.\n";
    }
    oss << "\n- The " << APP_NAME << " Team\n";
    oss << "=================================================\n";
    return oss.str();
}

// sendtaskcompletionemail function sends a notice when a task is completed.
bool sendTaskCompletionEmail(const string& studentUsername, const string& studentEmail, const CompletionInfo& info) {
    string subject = APP_NAME + " - Completed: " + info.title + " (" + info.courseID + ")";
    string body = buildCompletionBody(studentUsername, info);
    return sendStudyPilotEmail(studentEmail, subject, body);
}



// buildtaskaddedbody function creates the requested result from the available data.
static string buildTaskAddedBody(const string& username, const NewTaskInfo& info) {
    time_t now = time(nullptr);
    tm* lt = localtime(&now);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", lt);

    string diff = (info.difficulty == 1) ? "Easy" : (info.difficulty == 2) ? "Medium" : "Hard";

    ostringstream oss;
    oss << "=================================================\n";
    oss << "        " << APP_NAME << " - NEW TASK ADDED\n";
    oss << "=================================================\n\n";
    oss << "Hello " << username << ",\n\n";
    oss << "A new task has been added to your study plan.\n\n";
    oss << "  Task ID     : " << info.taskId << "\n";
    oss << "  Task        : " << info.title << "\n";
    oss << "  Course      : " << info.courseID
        << " (" << info.creditHours << " credit hours)\n";
    oss << "  Deadline    : " << info.deadline << "\n";
    oss << fixed << setprecision(1);
    oss << "  Time needed : " << info.estimatedHours << " hours\n";
    oss << "  Difficulty  : " << diff << "\n";
    oss << fixed << setprecision(2);
    oss << "  Priority    : " << info.priorityScore << " / 100\n\n";

    oss << "-------------------------------------------------\n";
    if (info.daysLeft == -9999) {
        oss << "  Status      : Deadline date could not be read\n";
    }
    else if (info.daysLeft < 0) {
        oss << "  Status      : OVERDUE by " << -info.daysLeft << " day(s)!\n";
    }
    else if (info.daysLeft == 0) {
        oss << "  Status      : DUE TODAY - start now!\n";
    }
    else if (info.daysLeft <= 3) {
        oss << "  Status      : URGENT - only " << info.daysLeft << " day(s) left!\n";
    }
    else {
        oss << "  Status      : " << info.daysLeft << " day(s) left\n";
    }
    oss << "  Added on    : " << stamp << "\n";
    oss << "-------------------------------------------------\n\n";

    oss << "Tip: Open StudyPilot -> option 5 to see where this\n";
    oss << "task ranks against your other work.\n\n";
    oss << "- The " << APP_NAME << " Team\n";
    oss << "=================================================\n";
    return oss.str();
}

// sendtaskaddedemail function sends a notice when a new task is added.
bool sendTaskAddedEmail(const string& studentUsername, const string& studentEmail, const NewTaskInfo& info) {
    string subject = APP_NAME + " - Task Added: " + info.title + " (" + info.courseID + ")";
    string body = buildTaskAddedBody(studentUsername, info);
    return sendStudyPilotEmail(studentEmail, subject, body);
}

// senddeadlinechangedemail function sends a notice when a task deadline changes.
bool sendDeadlineChangedEmail(const string& studentUsername, const string& studentEmail, const DeadlineChangedInfo& info) {
    string subject = APP_NAME + " - Deadline Updated: " + info.title + " (" + info.courseID + ")";
    ostringstream body;
    body << "Hello " << studentUsername << ",\n\n";
    body << "The deadline for your task has been updated.\n\n";
    body << "  Task         : " << info.title << "\n";
    body << "  Course       : " << info.courseID << "\n";
    body << "  Previous date: " << info.oldDeadline << "\n";
    body << "  New date     : " << info.newDeadline << "\n\n";
    body << "- The " << APP_NAME << " Team\n";
    return sendStudyPilotEmail(studentEmail, subject, body.str());
}