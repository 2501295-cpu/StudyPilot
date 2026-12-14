// tasklist implementation manages tasks in a linked list.
#include "TaskList.h"
#include "Task.h"
#include "PriorityQueue.h"
#include "undostack.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include "CsvUtils.h"
#include <string>
#include <vector>

using namespace std;

// fit function shortens text with an ellipsis so it fits the output column.
static string fit(const string& s, int width) {
    if (static_cast<int>(s.size()) <= width) return s;
    if (width <= 3) return s.substr(0, width);
    return s.substr(0, width - 3) + "...";
}

// progressbar function builds a text bar that represents the completion percentage.
static string progressBar(double pct, int width = 30) {
    int filled = static_cast<int>(pct / 100.0 * width + 0.5);
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;
    return "[" + string(filled, '#') + string(width - filled, '-') + "]";
}


// tasklist function sets up or releases the linked list used to store tasks.
TaskList::TaskList() {
    nextAvailableID = 1;
    head = nullptr;
    tail = nullptr;
}

// tasklist function sets up or releases the linked list used to store tasks.
TaskList::~TaskList() {
    while (head != nullptr) {
        Task* temp = head;
        head = head->getNext();
        delete temp;
    }
}

// isempty function checks whether the data structure contains any items.
bool TaskList::isEmpty() {
    return head == nullptr;
}


// inserttask function adds the supplied task to the linked list.
int TaskList::insertTask(string courseID, string title, string deadline, double estimatedHours, int difficulty, int creditHours) {
    Task* newTask = new Task(courseID, title, deadline, estimatedHours, difficulty);
    newTask->setCreditHours(creditHours);
    newTask->setId(nextAvailableID);
    nextAvailableID++;
    if (isEmpty()) {
        head = newTask;
        tail = newTask;
    }
    else {
        tail->setNext(newTask);
        tail = newTask;
    }
    cout << "\nTask with Assigned TASK ID: " << newTask->getId()
        << " Successfully for Course " << courseID << "!" << endl;
    return newTask->getId();
}
// displaytasks function lists every task stored in the linked list.
void TaskList::displayTasks() {
    displayTasksFiltered(0);
}


// displaytasksfiltered function lists only tasks that match the selected filter.
void TaskList::displayTasksFiltered(int mode) {
    const char* heading = (mode == 1) ? "PENDING TASK(S)" :
        (mode == 2) ? "COMPLETED TASK(S)" : "ALL TASK(S)";
    cout << "\n" << heading << endl;
    cout << left << setw(5) << "ID" << setw(9) << "Course" << setw(22) << "Title"
        << setw(12) << "Deadline" << setw(12) << "Left/Est h" << setw(8) << "Diff"
        << setw(9) << "Status" << endl;
    cout << "-------------------------------------------------------------------------------" << endl;

    int shown = 0;
    for (Task* curr = head; curr != nullptr; curr = curr->getNext()) {
        bool done = curr->getCompleted();
        if ((mode == 1 && done) || (mode == 2 && !done)) continue;
        string diff = curr->getDifficulty() == 1 ? "Easy" : curr->getDifficulty() == 2 ? "Medium" : "Hard";
        ostringstream hrs;
        hrs << fixed << setprecision(1) << curr->getRemainingHours() << "/" << curr->getEstimatedHours();
        string deadline = curr->getDeadline();
        if (!done && curr->getDaysLeft() != -9999 && curr->getDaysLeft() < 0) deadline += " !";
        cout << left << setw(5) << curr->getId() << setw(9) << fit(curr->getCourseID(), 8)
            << setw(22) << fit(curr->getTitle(), 21) << setw(12) << fit(deadline, 11)
            << setw(12) << hrs.str() << setw(8) << diff << setw(9) << (done ? "Done" : "Pending") << endl;
        ++shown;
    }
    if (shown == 0) {
        cout << (mode == 2 ? "No completed tasks yet - get started!" :
            mode == 1 ? "No pending tasks. You're all caught up!" : "No tasks yet.") << endl;
    }
    else {
        cout << "-------------------------------------------------------------------------------" << endl;
        cout << shown << " task(s) shown.   '!' = overdue" << endl;
    }
}


// showprogress function shows task completion progress for the student.
void TaskList::showProgress() {
    int total = 0, done = 0, pending = 0, overdue = 0, dueSoon = 0, badDates = 0;
    double totalEst = 0.0, totalRemaining = 0.0;
    for (Task* curr = head; curr != nullptr; curr = curr->getNext()) {
        ++total;
        totalEst += curr->getEstimatedHours();
        totalRemaining += curr->getRemainingHours();
        if (curr->getCompleted()) ++done;
        else {
            ++pending;
            int days = curr->getDaysLeft();
            if (days == -9999) ++badDates;
            else if (days < 0) ++overdue;
            else if (days <= 3) ++dueSoon;
        }
    }
    if (total == 0) {
        cout << "\nNo tasks yet. Add a task to start tracking your progress!" << endl;
        return;
    }
    double hoursDone = max(0.0, totalEst - totalRemaining);
    double taskPct = 100.0 * done / total;
    double hoursPct = totalEst > 0 ? 100.0 * hoursDone / totalEst : 0.0;
    cout << fixed << setprecision(1);
    cout << "\n================ MY PROGRESS ================" << endl;
    cout << "Tasks      : " << total << " total  |  " << done << " completed  |  " << pending << " pending" << endl;
    cout << "Completion : " << progressBar(taskPct) << " " << taskPct << "%" << endl;
    cout << "\nWorkload   : " << totalEst << " h estimated  |  " << hoursDone << " h done  |  " << totalRemaining << " h left" << endl;
    cout << "Effort     : " << progressBar(hoursPct) << " " << hoursPct << "%" << endl;
    cout << "\nAttention  : " << overdue << " OVERDUE, " << dueSoon << " due within 3 days" << endl;
    if (badDates > 0) cout << "Warning    : " << badDates << " task(s) have an unreadable deadline" << endl;
    cout << "=============================================\n";
    if (overdue > 0) cout << "\n[!] You have " << overdue << " overdue task(s). Check the priority list now." << endl;
    else if (done == total) cout << "\nExcellent - every task is complete!" << endl;
}


// deletetask function removes the selected task from the linked list.
void TaskList::deleteTask(int taskID, UndoStack& undo) {
    if (isEmpty()) {
        cout << "\nNo Tasks to Delete!" << endl;
        return;
    }
    if (head->getId() == taskID) {
        Task* temp = head;
        head = head->getNext();
        temp->setNext(nullptr);
        if (head == nullptr) tail = nullptr;
        if (!undo.push(temp)) {
            delete temp;
            cout << "\nUndo history full! This deletion is permanent." << endl;
        }
        cout << "\nTask with ID " << taskID << " deleted successfully!" << endl;
        return;
    }
    Task* current = head;
    while (current->getNext() != nullptr && current->getNext()->getId() != taskID) {
        current = current->getNext();
    }
    if (current->getNext() != nullptr) {
        Task* temp = current->getNext();
        current->setNext(current->getNext()->getNext());
        if (current->getNext() == nullptr) tail = current;
        temp->setNext(nullptr);
        if (!undo.push(temp)) {
            delete temp;
            cout << "\nUndo history full! This deletion is permanent." << endl;
        }
        cout << "\nTask with ID " << taskID << " deleted successfully!" << endl;
        return;
    }
    cout << "\nTask with ID " << taskID << " not found!" << endl;
}

// markascompleted function marks the selected task as completed and updates its status.
bool TaskList::markAsCompleted(int taskID) {
    Task* current = head;
    while (current != nullptr && current->getId() != taskID) {
        current = current->getNext();
    }
    if (current != nullptr) {
        if (current->isOverdue()) {
            cout << "\nOverdue tasks cannot be marked as completed. Extend the deadline first." << endl;
            return false;
        }
        current->setCompleted(true);
        current->setRemainingHours(0.0);
        cout << "\nTask with ID " << taskID << " marked as completed!" << endl;
        return true;
    }
    cout << "\nTask with ID " << taskID << " not found!" << endl;
    return false;
}


// populatepriorityqueue function adds eligible pending tasks to the priority queue.
void TaskList::populatePriorityQueue(PriorityQueue& pq) {
    Task* current = head;
    while (current != nullptr) {
        if (current->isPriorityEligible()) {
            pq.insert(current);
        }
        current = current->getNext();
    }
}

// restoretask function restores a task that was removed earlier.
void TaskList::restoreTask(Task* task) {
    if (task == nullptr) return;
    task->setNext(nullptr);
    if (head == nullptr) {
        head = task;
        tail = task;
        return;
    }
    tail->setNext(task);
    tail = task;
}


// savetofile function writes the current records to the data file.
void TaskList::saveToFile(int studentId) {
    string filename = "tasks_student_" + to_string(studentId) + ".csv";
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "[ERROR] Could not write " << filename << endl;
        return;
    }
    file << "id|courseID|title|deadline|estimatedHours|difficulty|creditHours|completed|remainingHours\n";

    Task* curr = head;
    while (curr != nullptr) {
        file << curr->getId() << "|"
            << curr->getCourseID() << "|"
            << curr->getTitle() << "|"
            << curr->getDeadline() << "|"
            << curr->getEstimatedHours() << "|"
            << curr->getDifficulty() << "|"
            << curr->getCreditHours() << "|"
            << (curr->getCompleted() ? "1" : "0") << "|"
            << curr->getRemainingHours() << "\n";
        curr = curr->getNext();
    }
    file.close();
}

// loadfromfile function reads saved records from the data file.
void TaskList::loadFromFile(int studentId) {
    string filename = "tasks_student_" + to_string(studentId) + ".csv";
    ifstream file(filename);
    if (!file.is_open()) return;

    string line;
    getline(file, line);
    int maxId = 0, skipped = 0;

    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;

        vector<string> f = splitLine(line);
        if (f.size() != 9) { skipped++; continue; }

        int id, difficulty, creditHours;
        double estimatedHours, remainingHours;
        if (!toIntSafe(f[0], id) ||
            !toIntSafe(f[5], difficulty) ||
            !toIntSafe(f[6], creditHours) ||
            !toDoubleSafe(f[4], estimatedHours) ||
            !toDoubleSafe(f[8], remainingHours)) {
            skipped++; continue;
        }

        if (id <= 0) { skipped++; continue; }
        if (f[1].empty() || f[2].empty()) { skipped++; continue; }
        if (estimatedHours <= 0) { skipped++; continue; }
        if (difficulty < 1 || difficulty > 3) { skipped++; continue; }
        if (creditHours < 1 || creditHours > 3) { skipped++; continue; }
        if (remainingHours < 0 || remainingHours > estimatedHours) {
            remainingHours = estimatedHours;
        }


        Task* newTask = new Task(f[1], f[2], f[3], estimatedHours, difficulty);
        newTask->setId(id);
        newTask->setCreditHours(creditHours);
        newTask->setCompleted(f[7] == "1");
        newTask->setRemainingHours(newTask->getCompleted() ? 0.0 : remainingHours);
        newTask->setNext(nullptr);

        if (head == nullptr) {
            head = newTask;
            tail = newTask;
        }
        else {
            tail->setNext(newTask);
            tail = newTask;
        }
        if (id > maxId) maxId = id;
    }
    file.close();

    nextAvailableID = maxId + 1;

    if (skipped > 0)
        cout << "[WARNING] " << skipped << " malformed task record(s) skipped in "
        << filename << endl;
}


// buildtrie function indexes task titles in a trie for prefix searches.
void TaskList::buildTrie(Trie& trie) {
    Task* current = head;
    while (current != nullptr) {
        trie.insert(current->getTitle(), current->getId());
        current = current->getNext();
    }
}

// findbyid function returns the item with the matching id.
Task* TaskList::findById(int id) {
    Task* current = head;
    while (current != nullptr) {
        if (current->getId() == id) return current;
        current = current->getNext();
    }
    return nullptr;
}


// getemailtasks function returns task details formatted for an e-mail summary.
void TaskList::getEmailTasks(vector<EmailTaskInfo>& out) {
    Task* current = head;
    while (current != nullptr) {
        if (!current->getCompleted()) {
            current->calculatePriorityScore();
            EmailTaskInfo info;
            info.courseID = current->getCourseID();
            info.title = current->getTitle();
            info.deadline = current->getDeadline();
            info.daysLeft = current->getDaysLeft();
            info.priorityScore = current->getPriorityScore();
            info.remainingHours = current->getRemainingHours();
            out.push_back(info);
        }
        current = current->getNext();
    }
}

// getpriorityemailtasks function returns pending tasks ordered for the priority e-mail.
void TaskList::getPriorityEmailTasks(vector<EmailTaskInfo>& out) {
    vector<EmailTaskInfo> pending;
    getEmailTasks(pending);
    for (size_t i = 0; i < pending.size(); i++) {
        if (pending[i].daysLeft >= 0 && std::isfinite(pending[i].priorityScore) &&
            pending[i].priorityScore >= 0.0 && pending[i].priorityScore <= 100.0)
            out.push_back(pending[i]);
    }
}


// getstats function returns task totals used by the dashboard summary.
void TaskList::getStats(int& total, int& done, int& pending, double& hoursDone, double& hoursLeft) {
    total = 0;
    done = 0;
    pending = 0;
    hoursDone = 0.0;
    hoursLeft = 0.0;
    for (Task* curr = head; curr != nullptr; curr = curr->getNext()) {
        ++total;
        double est = curr->getEstimatedHours();
        double rem = curr->getRemainingHours();
        if (curr->getCompleted()) {
            ++done;
            hoursDone += est;
        }
        else {
            ++pending;
            hoursDone += (est - rem);
            hoursLeft += rem;
        }
    }
}

// collectall function copies every item from the structure into a result list.
void TaskList::collectAll(vector<Task*>& out) {
    for (Task* c = head; c; c = c->getNext()) out.push_back(c);
}