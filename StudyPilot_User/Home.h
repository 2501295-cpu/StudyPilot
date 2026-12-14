#ifndef HOME_H
#define HOME_H
#include <string>
#include "PriorityQueue.h"
#include "CourseList.h"
#include "TaskList.h"
#include "undostack.h"
#include "Trie.h"

using namespace std;

class Home {
    int currentStudentId;
    string studentUsername;
    string studentEmail;
    CourseList courseList;
    TaskList taskList;
    PriorityQueue pq;
    UndoStack undoStack;
    Trie trie;
public:
    Home(int studentId, string username, string email);
    ~Home();
    void showMenu();
};
#endif