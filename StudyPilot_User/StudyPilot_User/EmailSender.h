#ifndef EMAILSENDER_H
#define EMAILSENDER_H

#include <string>
#include <vector>
using namespace std;

struct EmailTaskInfo {
    string courseID;
    string title;
    string deadline;
    int daysLeft;
    double priorityScore;
    double remainingHours;
};

struct CompletionInfo {
    string courseID;
    string title;
    string deadline;
    double estimatedHours;
    int difficulty;
    int creditHours;
    int totalTasks;
    int completedTasks;
    int pendingTasks;
    double hoursDone;
    double hoursLeft;
};

// task email data
struct NewTaskInfo {
    int taskId;
    string courseID;
    string title;
    string deadline;
    double estimatedHours;
    int difficulty;
    int creditHours;
    int daysLeft;
    double priorityScore;
};

struct DeadlineChangedInfo {
    string courseID;
    string title;
    string oldDeadline;
    string newDeadline;
};

bool sendWelcomeEmail(const string& studentUsername, const string& studentEmail);
bool sendTaskAddedEmail(const string& studentUsername, const string& studentEmail, const NewTaskInfo& info);
bool sendDeadlineChangedEmail(const string& studentUsername, const string& studentEmail, const DeadlineChangedInfo& info);
bool sendTaskCompletionEmail(const string& studentUsername, const string& studentEmail, const CompletionInfo& info);
bool sendDeadlineReminderEmail(const string& studentUsername, const string& studentEmail, const vector<EmailTaskInfo>& tasks);
bool sendPriorityListEmail(const string& studentUsername, const string& studentEmail, const vector<EmailTaskInfo>& tasks);
bool sendStudyPilotEmail(const string& toEmail, const string& subject, const string& body);

#endif