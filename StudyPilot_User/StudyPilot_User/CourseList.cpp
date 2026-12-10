#include "CourseList.h"
#include "Course.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include "InputUtils.h"
#include "CsvUtils.h"
using namespace std;

CourseList::CourseList() {
    head = nullptr;
}

CourseList::~CourseList() {
    while (head != nullptr) {
        Course* temp = head;
        head = head->getNext();
        delete temp;
    }
}

// single linked list
int CourseList::getCourseCreditHours(string searchId) {
    Course* current = head;
    while (current != nullptr) {
        if (equalsIgnoreCase(current->getId(), searchId)) {
            return current->getCreditHours();
        }
        current = current->getNext();
    }
    return 0;
}


bool CourseList::isEmpty() {
    return head == nullptr;
}

bool CourseList::searchCourse(string id) {
    Course* current = head;
    while (current != nullptr) {
        if (equalsIgnoreCase(current->getId(), id)) {
            return true;
        }
        current = current->getNext();
    }
    return false;
}


bool CourseList::insertCourse(string id, string name, int creditHours, int difficulty) {
    if (searchCourse(id)) return false;

    Course* newCourse = new Course(id, name, creditHours, difficulty);
    if (isEmpty()) {
        head = newCourse;
        return true;
    }

    Course* current = head;
    while (current->getNext() != nullptr) {
        current = current->getNext();
    }
    current->setNext(newCourse);
    newCourse->setNext(nullptr);
    return true;
}

// display function
void CourseList::displayCourses() {
    if (isEmpty()) {
        cout << "\nNo Courses Yet." << endl;
        return;
    }
    Course* current = head;
    cout << "\nCourse(s) List:" << endl;
    cout << left << setw(15) << "Course ID"
        << setw(30) << "Course Name"
        << setw(15) << "Credit Hours"
        << setw(12) << "Difficulty" << endl;
    cout << "---------------------------------------------------------------------" << endl;
    while (current != nullptr) {
        string diffStr = (current->getDifficulty() == 1) ? "Easy" :
            (current->getDifficulty() == 2) ? "Medium" : "Hard";
        cout << left << setw(15) << current->getId()
            << setw(30) << current->getName()
            << setw(15) << current->getCreditHours()
            << setw(12) << diffStr << endl;
        current = current->getNext();
    }
}

// file functions
void CourseList::saveToFile(int studentId) {
    string filename = "courses_student_" + to_string(studentId) + ".csv";
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "[ERROR] Could not write " << filename << endl;
        return;
    }
    file << "id|name|creditHours|difficulty\n";
    Course* curr = head;
    while (curr != nullptr) {
        file << curr->getId() << "|"
            << curr->getName() << "|"
            << curr->getCreditHours() << "|"
            << curr->getDifficulty() << "\n";
        curr = curr->getNext();
    }
    file.close();
}

void CourseList::loadFromFile(int studentId) {
    string filename = "courses_student_" + to_string(studentId) + ".csv";
    ifstream file(filename);
    if (!file.is_open()) return;

    string line;
    getline(file, line);
    int skipped = 0, loaded = 0;

    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;

        vector<string> f = splitLine(line);
        if (f.size() != 4) { skipped++; continue; }

        int creditHours, difficulty;
        if (!toIntSafe(f[2], creditHours) || !toIntSafe(f[3], difficulty)) {
            skipped++; continue;
        }
        if (f[0].empty() || f[1].empty()) { skipped++; continue; }
        if (creditHours < 1 || creditHours > 3) { skipped++; continue; }
        if (difficulty < 1 || difficulty  > 3) { skipped++; continue; }

        if (!insertCourse(f[0], f[1], creditHours, difficulty)) {
            skipped++; continue;
        }
        loaded++;
    }
    file.close();

    if (skipped > 0)
        cout << "[WARNING] " << skipped << " invalid/duplicate course record(s) skipped in "
        << filename << endl;
}

string CourseList::getCanonicalId(string id) {
    Course* current = head;
    while (current != nullptr) {
        if (equalsIgnoreCase(current->getId(), id)) {
            return current->getId();
        }
        current = current->getNext();
    }
    return id;
}
void CourseList::collectAll(vector<Course*>& out) {
    for (Course* c = head; c; c = c->getNext()) out.push_back(c);
}