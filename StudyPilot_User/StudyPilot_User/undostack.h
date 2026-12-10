#ifndef UNDOSTACK_H
#define UNDOSTACK_H
#include "Task.h"

// undo stack class
class UndoStack {
private:
    Task** stackArray; // array of task pointers
    int capacity;      // maximum number of tasks
    int top;           // index of the top task
public:
    UndoStack(int cap = 10);
    ~UndoStack();
    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;
    bool isEmpty() const;
    bool isFull() const;
    int count() const;
    bool push(Task* task);
    Task* pop();
    Task* peek() const;
    Task* at(int index) const;
    void clear();
    void display() const;
};
#endif