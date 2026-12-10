#ifndef REMINDERSERVICE_H
#define REMINDERSERVICE_H

#include <string>
#include "TaskList.h"
using namespace std;

// reminder settings
const int REMINDER_DAYS = 3;

const int REMINDER_CHECK_MINUTES = 30;

// check pending tasks for a student and send a single email for urgent tasks
int checkAndSendReminders(int studentId, const string& username, const string& email, TaskList& taskList, bool verbose = false);

// scan saved task files for all students in scheduler mode
int runGlobalReminderScan();

#endif