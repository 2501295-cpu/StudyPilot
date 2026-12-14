// profile implementation stores and displays student profile details.
#include "Profile.h"
#include "CsvUtils.h"
#include <iostream>
#include <fstream>
#include <vector>
using namespace std;

// profile function initializes profile fields for a student.
Profile::Profile() {
    degree = "";
    university = "";
    semester = 0;
}

void Profile::setDegree(string d) { degree = d; }
void Profile::setUniversity(string u) { university = u; }
void Profile::setSemester(int s) { semester = s; }
string Profile::getDegree() { return degree; }
string Profile::getUniversity() { return university; }
int Profile::getSemester() { return semester; }

// display function shows profile details in a readable form.
void Profile::display() {
    cout << "\n========== MY PROFILE INFO ==========" << endl;
    cout << "Degree     : " << (degree.empty() ? "[not set]" : degree) << endl;
    cout << "University : " << (university.empty() ? "[not set]" : university) << endl;
    cout << "Semester   : ";
    if (semester == 0) {
        cout << "[not set]" << endl;
    }
    else {
        cout << semester << endl;
    }
    cout << "=====================================" << endl;
}

// savetofile function writes the current records to the data file.
void Profile::saveToFile(int studentId) {
    string filename = "profile_student_" + to_string(studentId) + ".csv";
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "[ERROR] Could not write " << filename << endl;
        return;
    }
    file << "degree|university|semester\n";
    file << degree << "|" << university << "|" << semester << "\n";
    file.close();
}

// loadfromfile function reads saved records from the data file.
void Profile::loadFromFile(int studentId) {
    string filename = "profile_student_" + to_string(studentId) + ".csv";
    ifstream file(filename);
    if (!file.is_open()) {
        return;
    }
    string line;
    getline(file, line);
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        vector<string> f = splitLine(line);
        if (f.size() != 3) {
            continue;
        }
        int sem;
        if (!toIntSafe(f[2], sem)) {
            sem = 0;
        }
        degree = f[0];
        university = f[1];
        semester = sem;
        break;
    }
    file.close();
}