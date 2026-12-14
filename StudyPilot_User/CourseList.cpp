// courselist implementation manages the linked list of courses.
#include "CourseList.h"
#include "Course.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include "InputUtils.h"
#include "CsvUtils.h"
using namespace std;

// courselist function sets up or releases the storage used for the course list.
CourseList::CourseList() {
    head = nullptr;
}

// courselist function sets up or releases the storage used for the course list.
CourseList::~CourseList() {
    while (head != nullptr) {
        Course* temp = head;
        head = head->getNext();
        delete temp;
    }
}


// getcoursecredithours function returns the credit hours for the matching course.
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


// isempty function checks whether the data structure contains any items.
bool CourseList::isEmpty() {
    return head == nullptr;
}

// searchcourse function finds a course by its id or name.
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


// insertcourse function adds the supplied course to the linked list.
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


// displaycourses function lists the courses stored in the course list.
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


// savetofile function writes the current records to the data file.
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

// loadfromfile function reads saved records from the data file.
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

// getcanonicalid function returns a course id in its standard form.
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
// collectall function copies every item from the structure into a result list.
void CourseList::collectAll(vector<Course*>& out) {
    for (Course* c = head; c; c = c->getNext()) out.push_back(c);
}