// undostack implementation stores deleted tasks so they can be restored.
#include "undostack.h"
#include <iostream>
#include <iomanip>
using namespace std;

// undostack function sets up or releases the stack used to restore deleted tasks.
UndoStack::UndoStack(int cap) {
    capacity = (cap > 0) ? cap : 10;
    top = -1;
    stackArray = new Task * [capacity];
    for (int i = 0; i < capacity; i++) {
        stackArray[i] = nullptr;
    }
}

// undostack function sets up or releases the stack used to restore deleted tasks.
UndoStack::~UndoStack() {
    clear();
    delete[] stackArray;
}


bool UndoStack::isEmpty() const { return top == -1; }
bool UndoStack::isFull() const { return top == capacity - 1; }
int UndoStack::count() const { return top + 1; }


// push function adds an item to the top of the undo stack.
bool UndoStack::push(Task* task) {
    if (task == nullptr) return false;
    if (isFull()) {
        delete stackArray[0];
        for (int i = 1; i <= top; i++) stackArray[i - 1] = stackArray[i];
        top--;
    }
    top++;
    stackArray[top] = task;
    return true;
}


// pop function removes and returns the item at the top of the undo stack.
Task* UndoStack::pop() {
    if (isEmpty()) return nullptr;
    Task* task = stackArray[top];
    stackArray[top] = nullptr;
    top--;
    return task;
}

// peek function returns the top item without removing it.
Task* UndoStack::peek() const {
    if (isEmpty()) return nullptr;
    return stackArray[top];
}

// at function returns the undo stack item at the requested position.
Task* UndoStack::at(int index) const {
    if (index < 0 || index > top) return nullptr;
    return stackArray[index];
}


// clear function removes all items from the related data structure.
void UndoStack::clear() {
    while (!isEmpty()) {
        Task* task = pop();
        delete task;
    }
}

// display function shows profile details in a readable form.
void UndoStack::display() const {
    if (isEmpty()) {
        cout << "\nUndo history is empty (no deleted tasks to recover)." << endl;
        return;
    }
    cout << "\nRecently Deleted Tasks (most recent first):" << endl;
    cout << left << setw(12) << "Undo Order"
        << setw(10) << "Task ID"
        << setw(15) << "Course"
        << setw(35) << "Title" << endl;
    cout << "---------------------------------------------------------------------" << endl;
    for (int i = top; i >= 0; i--) {
        cout << left << setw(12) << (top - i + 1)
            << setw(10) << stackArray[i]->getId()
            << setw(15) << stackArray[i]->getCourseID()
            << setw(35) << stackArray[i]->getTitle() << endl;
    }
    cout << "\n" << count() << " of " << capacity << " undo slots used." << endl;
}