#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H
#include "Task.h"
#include <iostream>
using namespace std;

// priority queue
class PriorityQueue {
private:
    Task** heapArray;
    int capacity;
    int noV;
    void heapifyUp(int index);
    void heapifyDown(int index);
public:
    PriorityQueue();
    PriorityQueue(int cap);
    ~PriorityQueue();
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    void insert(Task* task);
    Task* peekMax();
    Task* extractMax();
    bool isEmpty();
    void displayHeap();
    void clearHeap();

    void displayRawArray();
};
#endif