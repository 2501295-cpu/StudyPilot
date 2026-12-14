// course implementation stores and displays course details.
#include "Course.h"
using namespace std;

// course function initializes course details, including credit hours.
Course::Course() {
    id = "";
    name = "";
    creditHours = 0;
    difficulty = 0;
    next = nullptr;
}

// course function initializes course details, including credit hours.
Course::Course(string id, string name, int creditHours, int difficulty) {
    this->id = id;
    this->name = name;
    this->creditHours = creditHours;
    this->difficulty = difficulty;
    next = nullptr;
}

void Course::setId(string id) { this->id = id; }
void Course::setName(string name) { this->name = name; }
void Course::setCreditHours(int creditHours) { this->creditHours = creditHours; }
void Course::setDifficulty(int difficulty) { this->difficulty = difficulty; }
void Course::setNext(Course* next) { this->next = next; }
string Course::getId() { return id; }
string Course::getName() { return name; }
int Course::getCreditHours() { return creditHours; }
int Course::getDifficulty() { return difficulty; }
Course* Course::getNext() { return next; }