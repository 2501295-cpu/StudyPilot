#ifndef REMINDERSERVICE_H
#define REMINDERSERVICE_H

#include <string>
#include "TaskList.h"
using namespace std;


const int REMINDER_DAYS = 3;

const int REMINDER_CHECK_MINUTES = 30;


int checkAndSendReminders(int studentId, const string& username, const string& email, TaskList& taskList, bool verbose = false);


int runGlobalReminderScan();

#endif