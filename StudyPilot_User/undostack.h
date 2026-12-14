#ifndef UNDOSTACK_H
#define UNDOSTACK_H
#include "Task.h"


class UndoStack {
private:
    Task** stackArray;
    int capacity;
    int top;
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