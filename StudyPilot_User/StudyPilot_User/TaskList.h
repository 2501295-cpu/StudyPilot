#ifndef TASKLIST_H
#define TASKLIST_H
#include <string>
#include <vector>
#include "Task.h"
#include "PriorityQueue.h"
#include "undostack.h"
#include "Trie.h"
#include "EmailSender.h"
using namespace std;

// singly linked list of tasks
class TaskList {
    int nextAvailableID;
    Task* head;
    Task* tail; // Add `Task* tail;` immediately below `Task* head;`.
public:
    TaskList();
    ~TaskList();
    TaskList(const TaskList&) = delete;
    TaskList& operator=(const TaskList&) = delete;

    // task list operations
    int insertTask(string courseID, string title, string deadline, double estimatedHours, int difficulty, int creditHours);
    void displayTasks();
    void deleteTask(int taskID, UndoStack& undo);
    bool isEmpty();
    bool markAsCompleted(int taskID);
    void populatePriorityQueue(PriorityQueue& pq);
    void restoreTask(Task* task);
    void saveToFile(int userId);
    void loadFromFile(int userId);
    void buildTrie(Trie& trie);
    Task* findById(int id);
    void displayTasksFiltered(int mode);
    void showProgress();
    void getEmailTasks(vector<EmailTaskInfo>& out);
    void getPriorityEmailTasks(vector<EmailTaskInfo>& out);
    void collectAll(vector<Task*>& out);
    void getStats(int& total, int& done, int& pending, double& hoursDone, double& hoursLeft);
};
#endif