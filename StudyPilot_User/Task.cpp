// task implementation stores task details and calculates task priority.
#include "Task.h"
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <cmath>
using namespace std;


// task function initializes task details and starting priority values.
Task::Task() {
    id = 0;
    courseID = ""; title = ""; deadline = "";
    estimatedHours = 0.0;
    remainingHours = 0.0;
    priorityScore = 0.0;
    difficulty = 0;
    creditHours = 0;
    completed = false;
    next = nullptr;
}

// task function initializes task details and starting priority values.
Task::Task(string courseID, string title, string deadline, double estimatedHours, int difficulty) {
    this->courseID = courseID;
    this->title = title;
    this->deadline = deadline;
    this->estimatedHours = estimatedHours;
    this->difficulty = difficulty;
    this->remainingHours = estimatedHours;
    this->id = 0;
    this->completed = false;
    this->creditHours = 0;
    this->next = nullptr;
}


void Task::setCourseID(string courseID) { this->courseID = courseID; }
void Task::setTitle(string title) { this->title = title; }
void Task::setDeadline(string deadline) { this->deadline = deadline; }
void Task::setEstimatedHours(double estimatedHours) { this->estimatedHours = estimatedHours; }
void Task::setDifficulty(int difficulty) { this->difficulty = difficulty; }
void Task::setCreditHours(int creditHours) { this->creditHours = creditHours; }
void Task::setId(int id) { this->id = id; }
void Task::setNext(Task* next) { this->next = next; }
string Task::getCourseID() { return courseID; }
string Task::getTitle() { return title; }
string Task::getDeadline() { return deadline; }
double Task::getEstimatedHours() { return estimatedHours; }
int Task::getDifficulty() { return difficulty; }
int Task::getCreditHours() { return creditHours; }
int Task::getId() { return id; }
Task* Task::getNext() { return next; }
void Task::setCompleted(bool completed) { this->completed = completed; }
bool Task::getCompleted() { return completed; }
// isoverdue function checks whether the task deadline has passed.
bool Task::isOverdue() {
    if (completed) return false;
    int days = getDaysLeft();
    return days != -9999 && days < 0;
}
// ispriorityeligible function checks whether a pending task can be ranked by priority.
bool Task::isPriorityEligible() {
    if (completed || getDaysLeft() < 0) return false;
    calculatePriorityScore();
    return std::isfinite(priorityScore) && priorityScore >= 0.0 && priorityScore <= 100.0;
}
void Task::setPriorityScore(double score) { this->priorityScore = score; }
double Task::getPriorityScore() { return priorityScore; }
void Task::setRemainingHours(double hours) { this->remainingHours = hours; }
double Task::getRemainingHours() { return remainingHours; }


// getdaysleft function returns the number of days remaining before the deadline.
int Task::getDaysLeft() {
    tm deadlineDate = {};
    istringstream ss(deadline);
    if (!(ss >> get_time(&deadlineDate, "%Y-%m-%d"))) return -9999;
    deadlineDate.tm_hour = 23;
    deadlineDate.tm_min = 59;
    deadlineDate.tm_sec = 59;
    deadlineDate.tm_isdst = -1;
    time_t deadlineTime = mktime(&deadlineDate);
    time_t now = time(nullptr);
    return static_cast<int>(floor(difftime(deadlineTime, now) / 86400.0));
}


// computeparts function calculates the individual values used in the task priority score.
Task::ScoreParts Task::computeParts() {
    ScoreParts p{};
    int days = getDaysLeft();
    if (days == -9999) p.urgency = 0.0;
    else if (days < 0) p.urgency = 100.0;
    else if (days == 0) p.urgency = 75.0;
    else p.urgency = 75.0 / (1.0 + static_cast<double>(days) / 3.0);

    double hours = max(0.0, remainingHours);
    p.workload = 100.0 * hours / (hours + 5.0);
    p.difficulty = (max(1, min(3, difficulty)) - 1) * 50.0;
    p.credit = (max(1, min(3, creditHours)) - 1) * 50.0;
    return p;
}

// getscoreparts function returns the individual values used in the task priority score.
void Task::getScoreParts(double& urgency, double& workload, double& diff, double& credit) {
    ScoreParts p = computeParts();
    urgency = p.urgency;
    workload = p.workload;
    diff = p.difficulty;
    credit = p.credit;
}

// calculatepriorityscore function calculates a task score from its deadline and workload.
void Task::calculatePriorityScore() {
    ScoreParts p = computeParts();
    priorityScore = p.urgency * 0.85 + p.workload * 0.05 +
        p.difficulty * 0.05 + p.credit * 0.05;
}


// showprioritybreakdown function shows the requested information in a readable form.
void Task::showPriorityBreakdown() {
    ScoreParts p = computeParts();
    cout << "\n  WHY THIS SCORE?" << endl;
    cout << "  " << left << setw(14) << "Factor" << setw(12) << "Value/100"
        << setw(10) << "Weight" << "Contribution" << endl;
    cout << "  --------------------------------------------------" << endl;
    cout << fixed << setprecision(2);
    cout << "  " << left << setw(14) << "Urgency" << setw(12) << p.urgency << setw(10) << "85%" << p.urgency * 0.85 << endl;
    cout << "  " << left << setw(14) << "Workload" << setw(12) << p.workload << setw(10) << "5%" << p.workload * 0.05 << endl;
    cout << "  " << left << setw(14) << "Difficulty" << setw(12) << p.difficulty << setw(10) << "5%" << p.difficulty * 0.05 << endl;
    cout << "  " << left << setw(14) << "Credit Hrs" << setw(12) << p.credit << setw(10) << "5%" << p.credit * 0.05 << endl;
    cout << "  --------------------------------------------------" << endl;
    cout << "  " << left << setw(36) << "TOTAL PRIORITY SCORE" << priorityScore << endl;
}