// home implementation displays the student menu and course actions.
#include <iostream>
#include <string>
#include <cstdlib>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <ctime>
#include "Task.h"
#include "Home.h"
#include "CourseList.h"
#include "TaskList.h"
#include "PriorityQueue.h"
#include "undostack.h"
#include "Trie.h"
#include "EmailSender.h"
#include "ReminderService.h"
#include "InputUtils.h"
#include "CsvUtils.h"
using namespace std;


// home function connects the signed-in student with task and course actions.
Home::Home(int studentId, string username, string email) : pq(100) {
    currentStudentId = studentId;
    studentUsername = username;
    studentEmail = email;
    courseList.loadFromFile(currentStudentId);
    taskList.loadFromFile(currentStudentId);
    cout << "\n[AUTO] Checking your deadlines..." << endl;
    checkAndSendReminders(currentStudentId, studentUsername, studentEmail, taskList, true);
}


// home function connects the signed-in student with task and course actions.
Home::~Home() {
    courseList.saveToFile(currentStudentId);
    taskList.saveToFile(currentStudentId);
}


// showmenu function shows the requested information in a readable form.
void Home::showMenu() {
    int choice, taskID;
    time_t lastReminderCheck = time(nullptr);
    do {
        time_t now = time(nullptr);
        if (difftime(now, lastReminderCheck) >= REMINDER_CHECK_MINUTES * 60) {
            int sent = checkAndSendReminders(currentStudentId, studentUsername, studentEmail, taskList);
            lastReminderCheck = now;
            if (sent > 0) {
                system("pause");
            }
        }
        system("cls");
        cout << "\n==== StudyPilot (Your Study Partner) ====\n" << endl;
        cout << "1. Add Courses" << endl;
        cout << "2. Add a Task" << endl;
        cout << "3. View all Courses" << endl;
        cout << "4. View all Tasks" << endl;
        cout << "5. Show Priority Wise Task List" << endl;
        cout << "6. Mark a Task as Completed" << endl;
        cout << "7. Delete a Task" << endl;
        cout << "8. Undo Recent Deleted Task" << endl;
        cout << "9. View Recently Deleted Tasks" << endl;
        cout << "10. Search Tasks by Title Prefix" << endl;
        cout << "11. View Progress Dashboard & Completed Tasks" << endl;
        cout << "12. Highest-Priority Task Recommendation" << endl;
        cout << "13. Email My Priority Task List" << endl;
        cout << "14. Email Deadline Reminders (3 days)" << endl;
        cout << "0. Exit to Student Panel" << endl;
        cout << "----------------------------------------" << endl;
        cout << "(Tip: press Enter on any blank field to cancel)" << endl;
        if (!readIntOrCancel("\nEnter your Choice: ", choice, 0, 14)) {
            choice = -1;
            continue;
        }
        switch (choice) {
        case 1: {
            system("cls");
            cout << "\n--- Add Courses ---" << endl;
            cout << "(Add as many courses as you want, one at a time)" << endl;
            cout << "(Leave Course ID blank and press Enter to finish)\n" << endl;
            if (!courseList.isEmpty()) {
                courseList.displayCourses();
                cout << endl;
            }
            int added = 0;
            while (true) {
                string id, name;
                int creditHours, difficulty;
                if (!readSafeLine("Course ID (blank to finish): ", id)) break;
                id = trim(id);
                if (id.empty()) {
                    break;
                }
                if (courseList.searchCourse(id)) {
                    cout << "[ERROR] Course ID " << id << " already exists! Try another." << endl;
                    continue;
                }
                if (!readSafeLine("Course Name: ", name)) continue;
                name = trim(name);
                if (name.empty()) {
                    cout << "[ERROR] Course name cannot be empty." << endl;
                    continue;
                }
                if (!readIntOrCancel("Credit Hours (1-3): ", creditHours, 1, 3)) continue;
                if (!readIntOrCancel("Difficulty (1.Easy 2.Medium 3.Hard): ", difficulty, 1, 3)) continue;
                courseList.insertCourse(id, name, creditHours, difficulty);
                added++;
                cout << "[OK] Added: " << id << " - " << name << endl;
            }
            if (added > 0) {
                cout << "\n[SUCCESS] " << added << " course(s) added!" << endl;
                courseList.displayCourses();
            }
            else {
                cout << "\nNo new courses added." << endl;
            }
            system("pause");
            break;
        }        case 2: {
            system("cls");
            cout << "\n--- Add a Task ---" << endl;
            if (courseList.isEmpty()) {
                cout << "No courses available. Please add a semester with courses first." << endl;
                system("pause");
                break;
            }
            courseList.displayCourses();
            cout << "\n(Blank Enter at any field = cancel)" << endl;
            cout << "(Course ID is case-insensitive: cs101 = CS101)\n" << endl;
            string courseID, title, deadline;
            double estimatedHours;
            int difficulty;
            bool found = false;
            while (true) {
                if (!readLineOrCancel("Enter Course ID (e.g: CS101): ", courseID)) {
                    break;
                }
                if (courseList.searchCourse(courseID)) {
                    found = true;
                    break;
                }
                cout << "[ERROR] Course ID not found. Try again (or Enter to cancel)." << endl;
            }
            if (!found) {
                system("pause");
                break;
            }
            courseID = courseList.getCanonicalId(courseID);
            if (!readSafeLine("Enter Task Title: ", title)) {
                system("pause");
                break;
            }
            if (!readDateOrCancel("Enter Task Deadline (YYYY-MM-DD): ", deadline)) {
                system("pause");
                break;
            }
            if (!readDoubleOrCancel("Enter Estimated Hours to complete Task: ", estimatedHours, 0.1, 1000.0)) {
                system("pause");
                break;
            }
            if (!readIntOrCancel("Enter Difficulty (1.Easy 2.Medium 3.Hard): ", difficulty, 1, 3)) {
                system("pause");
                break;
            }
            int credits = courseList.getCourseCreditHours(courseID);
            int newTaskId = taskList.insertTask(courseID, title, deadline, estimatedHours, difficulty, credits);
            trie.insert(title, newTaskId);

            Task* added = taskList.findById(newTaskId);
            if (added != nullptr) {
                added->calculatePriorityScore();
                NewTaskInfo info;
                info.taskId = added->getId();
                info.courseID = added->getCourseID();
                info.title = added->getTitle();
                info.deadline = added->getDeadline();
                info.estimatedHours = added->getEstimatedHours();
                info.difficulty = added->getDifficulty();
                info.creditHours = added->getCreditHours();
                info.daysLeft = added->getDaysLeft();
                info.priorityScore = added->getPriorityScore();
                cout << "\n[EMAIL] Sending task confirmation to " << studentEmail << " ..." << endl;
                cout << "(This may take a few seconds...)" << endl;
                if (sendTaskAddedEmail(studentUsername, studentEmail, info)) {
                    cout << "[SUCCESS] Task email sent! Check inbox (and Spam)." << endl;
                }
                else {
                    cout << "[WARNING] Email not sent - task is still saved." << endl;
                }
            }

            system("pause");
            break;
        }

        case 3:
            system("cls");
            courseList.displayCourses();
            system("pause");
            break;
        case 4:
            system("cls");
            taskList.displayTasks();
            system("pause");
            break;
        case 5:
            system("cls");
            pq.clearHeap();
            taskList.populatePriorityQueue(pq);
            pq.displayHeap();
            system("pause");
            break;
        case 6: {
            system("cls");
            if (taskList.isEmpty()) {
                cout << "No Tasks to Mark as Completed!" << endl;
                system("pause");
                break;
            }
            taskList.displayTasks();
            if (!readIntOrCancel("\nEnter Task ID to mark as completed: ", taskID, 1, 999999)) {
                system("pause");
                break;
            }
            if (taskList.markAsCompleted(taskID)) {
                pq.clearHeap();
                Task* doneTask = taskList.findById(taskID);
                if (doneTask != nullptr) {
                    CompletionInfo info;
                    info.courseID = doneTask->getCourseID();
                    info.title = doneTask->getTitle();
                    info.deadline = doneTask->getDeadline();
                    info.estimatedHours = doneTask->getEstimatedHours();
                    info.difficulty = doneTask->getDifficulty();
                    info.creditHours = doneTask->getCreditHours();
                    taskList.getStats(info.totalTasks, info.completedTasks, info.pendingTasks, info.hoursDone, info.hoursLeft);
                    cout << "\n[EMAIL] Sending completion confirmation to " << studentEmail << " ..." << endl;
                    if (sendTaskCompletionEmail(studentUsername, studentEmail, info)) {
                        cout << "[SUCCESS] Completion email sent! Check inbox." << endl;
                    }
                    else {
                        cout << "[WARNING] Email not sent - task is still marked complete." << endl;
                    }
                }
            }
            system("pause");
            break;
        }
        case 7: {
            system("cls");
            if (taskList.isEmpty()) {
                cout << "No Tasks to Delete!" << endl;
                system("pause");
                break;
            }
            taskList.displayTasks();
            if (!readIntOrCancel("\nEnter Task ID to delete: ", taskID, 1, 999999)) {
                system("pause");
                break;
            }
            Task* t = taskList.findById(taskID);
            if (t != nullptr) {
                string title = t->getTitle();
            Task* victim = taskList.findById(taskID);
            string victimTitle = victim ? victim->getTitle() : "";
            taskList.deleteTask(taskID, undoStack);
            if (victim != nullptr && taskList.findById(taskID) == nullptr)
                trie.remove(victimTitle, taskID);
                cout << "\nTask \"" << title << "\" deleted successfully!" << endl;
            }
            else {
                cout << "\nTask not found!" << endl;
            }
            system("pause");
            break;
        }
        case 8: {
            system("cls");
            Task* t = undoStack.peek();
            if (t == nullptr) {
                cout << "Nothing to undo!" << endl;
                system("pause");
                break;
            }
            cout << "Undo delete of \"" << t->getTitle() << "\" (ID " << t->getId() << ")?" << endl;
            bool yes;
            if (!readYesNoOrCancel("Confirm (y/n): ", yes)) {
                system("pause");
                break;
            }
            if (yes) {
                Task* restored = undoStack.pop();
                taskList.restoreTask(restored);
                if (restored != nullptr)
                    trie.insert(restored->getTitle(), restored->getId());
                cout << "\nTask restored successfully!" << endl;
            }
            else {
                cout << "\nUndo cancelled." << endl;
            }
            system("pause");
            break;
        }
        case 9:
            system("cls");
            undoStack.display();
            system("pause");
            break;
        case 10: {
            system("cls");
            cout << "\n--- Search Tasks by Title Prefix ---" << endl;
            string prefix;
            if (!readLineOrCancel("Enter Task Title Prefix: ", prefix)) {
                system("pause");
                break;
            }
            vector<int> results = trie.searchPrefix(prefix);
            if (results.empty()) {
                cout << "No tasks found with the given prefix." << endl;
            }
            else {
                cout << "\nTasks found:" << endl;
                for (int id : results) {
                    Task* task = taskList.findById(id);
                    if (task) {
                        cout << "ID: " << task->getId() << ", Title: " << task->getTitle() << endl;
                    }
                }
            }
            system("pause");
            break;
        }
        case 11:
            system("cls");
            taskList.showProgress();
            cout << endl;
            taskList.displayTasksFiltered(2);
            system("pause");
            break;
        case 12: {
            system("cls");
            cout << "\n=========== WHAT SHOULD I DO RIGHT NOW? ===========" << endl;
            pq.clearHeap();
            taskList.populatePriorityQueue(pq);
            Task* top = pq.peekMax();
            if (top == nullptr) {
                vector<Task*> allTasks;
                taskList.collectAll(allTasks);
                int overdueCount = 0;
                int unrankableCount = 0;
                for (size_t i = 0; i < allTasks.size(); i++)
                    if (allTasks[i]->isOverdue()) ++overdueCount;
                    else if (!allTasks[i]->getCompleted()) ++unrankableCount;
                if (overdueCount > 0)
                    cout << "\nNo non-overdue tasks to prioritize. " << overdueCount
                         << " overdue task(s) remain on your task list; edit their deadlines in the dashboard to rank them again." << endl;
                else if (unrankableCount > 0)
                    cout << "\nNo pending tasks have a valid deadline and priority score." << endl;
                else
                    cout << "\nNothing pending. You're all caught up!" << endl;
                system("pause");
                break;
            }
            int days = top->getDaysLeft();
            cout << "\n>>> " << top->getTitle() << " <<<" << endl;
            cout << "  Course      : " << top->getCourseID() << " (" << top->getCreditHours() << " credit hours)" << endl;
            cout << "  Deadline    : " << top->getDeadline();
            if (days == -9999) cout << " [invalid date]";
            else if (days < 0) cout << " [OVERDUE by " << -days << " day(s)]";
            else if (days == 0) cout << " [DUE TODAY]";
            else cout << " [" << days << " day(s) left]";
            cout << endl;
            cout << fixed << setprecision(1);
            cout << "  Time needed : " << top->getRemainingHours() << " h remaining of " << top->getEstimatedHours() << " h" << endl;
            cout << "  Difficulty  : " << (top->getDifficulty() == 1 ? "Easy" : top->getDifficulty() == 2 ? "Medium" : "Hard") << endl;
            cout << "  Task ID     : " << top->getId() << endl;
            top->showPriorityBreakdown();
            pq.extractMax();
            if (!pq.isEmpty()) {
                cout << "\nNext up after that:" << endl;
                int shown = 0;
                while (!pq.isEmpty() && shown < 2) {
                    Task* next = pq.extractMax();
                    cout << "    " << shown + 2 << ". " << next->getCourseID() << " - " << next->getTitle()
                        << " (score " << fixed << setprecision(2) << next->getPriorityScore() << ")" << endl;
                    ++shown;
                }
            }
            cout << "\n===================================================" << endl;
            system("pause");
            break;
        }
        case 13: {
            system("cls");
            cout << "\n--- Email My Priority Task List ---\n" << endl;
            vector<EmailTaskInfo> tasks;
            taskList.getPriorityEmailTasks(tasks);
            if (tasks.empty()) {
                cout << "No pending tasks with valid deadlines and priority scores to email." << endl;
                system("pause");
                break;
            }
            sort(tasks.begin(), tasks.end(), [](const EmailTaskInfo& a, const EmailTaskInfo& b) {
                return a.priorityScore > b.priorityScore;
                });
            cout << "Sending " << tasks.size() << " task(s) to " << studentEmail << " ..." << endl;
            if (sendPriorityListEmail(studentUsername, studentEmail, tasks)) {
                cout << "\n[SUCCESS] Priority list emailed! Check inbox (and Spam)." << endl;
            }
            else {
                cout << "\n[ERROR] Email failed. Check internet / Gmail config." << endl;
            }
            system("pause");
            break;
        }
        case 14: {
            system("cls");
            cout << "\n--- Email Deadline Reminders (within 3 days) ---\n" << endl;
            vector<EmailTaskInfo> allTasks;
            taskList.getEmailTasks(allTasks);
            vector<EmailTaskInfo> dueSoon;
            for (const auto& t : allTasks) {
                if (t.daysLeft != -9999 && t.daysLeft <= 3) {
                    dueSoon.push_back(t);
                }
            }
            if (dueSoon.empty()) {
                cout << "No tasks due within 3 days. Nothing to remind!" << endl;
                system("pause");
                break;
            }
            sort(dueSoon.begin(), dueSoon.end(), [](const EmailTaskInfo& a, const EmailTaskInfo& b) {
                return a.daysLeft < b.daysLeft;
                });
            cout << "Found " << dueSoon.size() << " urgent task(s). Sending to " << studentEmail << " ..." << endl;
            if (sendDeadlineReminderEmail(studentUsername, studentEmail, dueSoon)) {
                cout << "\n[SUCCESS] Reminder emailed! Check inbox (and Spam)." << endl;
            }
            else {
                cout << "\n[ERROR] Email failed. Check internet / Gmail config." << endl;
            }
            system("pause");
            break;
        }
        case 0:
            system("cls");
            cout << "Saving your data and returning to Student Panel..." << endl;
            break;
        }
    } while (choice != 0);
}