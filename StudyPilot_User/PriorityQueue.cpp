// priority calculation class keeps related data and operations together.
#include "PriorityQueue.h"
#include <iomanip>
using namespace std;

// priorityqueue function sets up or releases the heap storage used to rank tasks.
PriorityQueue::PriorityQueue() {
    capacity = 0;
    noV = 0;
    heapArray = nullptr;
}

// priorityqueue function sets up or releases the heap storage used to rank tasks.
PriorityQueue::PriorityQueue(int cap) {
    capacity = cap;
    noV = 0;
    heapArray = new Task * [capacity];
}

// priorityqueue function sets up or releases the heap storage used to rank tasks.
PriorityQueue::~PriorityQueue() {
    if (heapArray != nullptr) delete[] heapArray;
}


// insert function adds the supplied item to the related data structure.
void PriorityQueue::insert(Task* task) {
    if (noV == capacity) {
        if (capacity == 0) capacity = 1;
        else capacity *= 2;
        Task** oldArray = heapArray;
        heapArray = new Task * [capacity];
        for (int i = 0; i < noV; i++)
            heapArray[i] = oldArray[i];
        delete[] oldArray;
    }
    heapArray[noV] = task;
    noV++;
    heapifyUp(noV - 1);
}


// heapifyup function restores max-heap order by moving a new task toward the root.
void PriorityQueue::heapifyUp(int index) {
    while (index > 0) {
        int parentIndex = (index - 1) / 2;
        if (heapArray[index]->getPriorityScore() > heapArray[parentIndex]->getPriorityScore()) {
            Task* temp = heapArray[index];
            heapArray[index] = heapArray[parentIndex];
            heapArray[parentIndex] = temp;
            index = parentIndex;
        }
        else {
            break;
        }
    }
}


// peekmax function returns the highest-priority task without removing it.
Task* PriorityQueue::peekMax() {
    if (isEmpty()) return nullptr;
    return heapArray[0];
}


// extractmax function removes and returns the highest-priority task.
Task* PriorityQueue::extractMax() {
    if (isEmpty()) return nullptr;
    Task* maxTask = heapArray[0];
    heapArray[0] = heapArray[noV - 1];
    noV--;
    heapifyDown(0);
    return maxTask;
}


// heapifydown function restores max-heap order by moving the root task toward a leaf.
void PriorityQueue::heapifyDown(int index) {
    int largest = index;
    int leftChild = (2 * index) + 1;
    int rightChild = (2 * index) + 2;
    if (leftChild < noV && heapArray[leftChild]->getPriorityScore() > heapArray[largest]->getPriorityScore()) {
        largest = leftChild;
    }
    if (rightChild < noV && heapArray[rightChild]->getPriorityScore() > heapArray[largest]->getPriorityScore()) {
        largest = rightChild;
    }
    if (largest != index) {
        Task* temp = heapArray[index];
        heapArray[index] = heapArray[largest];
        heapArray[largest] = temp;
        heapifyDown(largest);
    }
}


// isempty function checks whether the data structure contains any items.
bool PriorityQueue::isEmpty() {
    return (noV == 0);
}


// displayheap function shows tasks in priority order without changing the queue.
void PriorityQueue::displayHeap() {
    if (isEmpty()) {
        cout << "\nNo active pending tasks with valid deadlines and priority scores!" << endl;
        return;
    }


    PriorityQueue temp(capacity);
    for (int i = 0; i < noV; i++)
        temp.insert(heapArray[i]);

    cout << "\nPriority Wise Task(s) Display" << endl;
    cout << left << setw(8) << "Rank"
        << setw(10) << "Task ID"
        << setw(40) << "Course & Title"
        << setw(15) << "Priority Score" << endl;
    cout << "-------------------------------------------------------------------------" << endl;

    int rank = 1;
    while (!temp.isEmpty()) {
        Task* t = temp.extractMax();
        string combined = t->getCourseID() + " - " + t->getTitle();
        cout << left << setw(8) << rank++
            << setw(10) << t->getId()
            << setw(40) << combined
            << setw(15) << t->getPriorityScore() << endl;
    }
}

// clearheap function removes all tasks from the priority queue.
void PriorityQueue::clearHeap() {
    noV = 0;
}

// displayrawarray function shows the heap storage order to help inspect its structure.
void PriorityQueue::displayRawArray() {
    cout << "\nInternal heap array (parent >= children, NOT sorted):" << endl;
    for (int i = 0; i < noV; i++) {
        int p = (i - 1) / 2;
        cout << "  index " << i << " = " << heapArray[i]->getPriorityScore();
        if (i > 0) cout << "   (parent at " << p << " = " << heapArray[p]->getPriorityScore() << ")";
        cout << endl;
    }
}