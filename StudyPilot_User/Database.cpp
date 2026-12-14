// database implementation stores student records and handles account operations.
#include "Database.h"
#include "CsvUtils.h"
#include "InputUtils.h"
#include "PasswordUtils.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdio>

using namespace std;

// database function opens or closes the database file and prepares student records.
Database::Database() {
    studentsHead = nullptr;
    nextStudentId = 1;
    currentStudentId = -1;
    loadFromFile();
}

// database function opens or closes the database file and prepares student records.
Database::~Database() {
    saveToFile();
    while (studentsHead) {
        Student* temp = studentsHead;
        studentsHead = studentsHead->getNext();
        delete temp;
    }
}


// findstudentbyusername function returns the student record with the matching username.
Student* Database::findStudentByUsername(string username) {
    return index.find(username);
}

// studentexists function checks whether the database contains the requested student.
bool Database::studentExists(string username) {
    return findStudentByUsername(username) != nullptr;
}

// nameexists function checks whether a student already uses the supplied name.
bool Database::nameExists(string name) {
    Student* curr = studentsHead;
    while (curr) {
        if (equalsIgnoreCase(curr->getName(), name)) {
            return true;
        }
        curr = curr->getNext();
    }
    return false;
}

// emailexists function checks whether a student already uses the supplied e-mail.
bool Database::emailExists(string email) {
    Student* curr = studentsHead;
    while (curr) {
        if (equalsIgnoreCase(curr->getEmail(), email)) {
            return true;
        }
        curr = curr->getNext();
    }
    return false;
}


// registerstudent function checks new account details and saves the student record.
bool Database::registerStudent(string name, string username, string password, string email, string role) {
    if (studentExists(username)) {
        return false;
    }
    if (emailExists(email)) {
        return false;
    }
    string encrypted = encryptPassword(password);
    Student* newStudent = new Student(nextStudentId++, name, username, encrypted, email, role);
    newStudent->setNext(studentsHead);
    studentsHead = newStudent;
    if (!index.insert(username, newStudent)) {
        cerr << "[ERROR] Failed to index student by username: " << username << endl;
    }
    saveToFile();
    return true;
}


// loginstudent function checks account credentials and starts a student session.
Student* Database::loginStudent(string username, string password) {
    Student* student = findStudentByUsername(username);
    if (!student) {
        return nullptr;
    }
    if (verifyPassword(password, student->getPassword())) {
        if (!isEncryptedFormat(student->getPassword())) {
            student->setPassword(encryptPassword(password));
            saveToFile();
            cout << "[SECURITY] Your password has been upgraded to encrypted storage." << endl;
        }
        currentStudentId = student->getStudentId();
        return student;
    }
    return nullptr;
}

// logout function ends the current session and clears its saved state.
void Database::logout() {
    currentStudentId = -1;
}

// getcurrentstudentid function returns the id for the active student session.
int Database::getCurrentStudentId() {
    return currentStudentId;
}

// getcurrentstudent function returns the student record for the active session.
Student* Database::getCurrentStudent() {
    if (currentStudentId == -1) {
        return nullptr;
    }
    Student* curr = studentsHead;
    while (curr) {
        if (curr->getStudentId() == currentStudentId) {
            return curr;
        }
        curr = curr->getNext();
    }
    return nullptr;
}


// deletestudent function removes the selected item from the related data.
bool Database::deleteStudent(int studentId) {
    if (studentId == currentStudentId) {
        return false;
    }

    Student* curr = studentsHead;
    Student* prev = nullptr;

    while (curr) {
        if (curr->getStudentId() == studentId) {

            if (prev == nullptr) {
                studentsHead = curr->getNext();
            }
            else {
                prev->setNext(curr->getNext());
            }


            index.remove(curr->getUsername());
            delete curr;


            string cFile = "courses_student_" + to_string(studentId) + ".csv";
            string tFile = "tasks_student_" + to_string(studentId) + ".csv";
            string pFile = "profile_student_" + to_string(studentId) + ".csv";
            string rFile = "reminders_student_" + to_string(studentId) + ".log";

            remove(cFile.c_str());
            remove(tFile.c_str());
            remove(pFile.c_str());
            remove(rFile.c_str());


            saveToFile();
            return true;
        }
        prev = curr;
        curr = curr->getNext();
    }
    return false;
}


// deleteallstudents function removes the selected item from the related data.
int Database::deleteAllStudents() {
    int count = 0;
    index.clear();

    while (studentsHead) {
        Student* temp = studentsHead;
        studentsHead = studentsHead->getNext();
        int id = temp->getStudentId();
        delete temp;


        string cFile = "courses_student_" + to_string(id) + ".csv";
        string tFile = "tasks_student_" + to_string(id) + ".csv";
        string pFile = "profile_student_" + to_string(id) + ".csv";
        string rFile = "reminders_student_" + to_string(id) + ".log";

        remove(cFile.c_str());
        remove(tFile.c_str());
        remove(pFile.c_str());
        remove(rFile.c_str());

        count++;
    }

    currentStudentId = -1;
    nextStudentId = 1;
    saveToFile();
    return count;
}

// changestudentrole function updates the saved role for the selected student.
bool Database::changeStudentRole(int studentId, string newRole) {
    Student* curr = studentsHead;
    while (curr) {
        if (curr->getStudentId() == studentId) {
            curr->setRole(newRole);
            saveToFile();
            return true;
        }
        curr = curr->getNext();
    }
    return false;
}

// gettotalstudents function returns the total number of student records.
int Database::getTotalStudents() {
    int count = 0;
    Student* curr = studentsHead;
    while (curr) {
        count++;
        curr = curr->getNext();
    }
    return count;
}

// getadmincount function returns the number of admin records.
int Database::getAdminCount() {
    int count = 0;
    Student* curr = studentsHead;
    while (curr) {
        if (curr->getRole() == "admin") {
            count++;
        }
        curr = curr->getNext();
    }
    return count;
}

// getstudentcount function returns the number of student records.
int Database::getStudentCount() {
    return getTotalStudents() - getAdminCount();
}


// savetofile function writes the current records to the data file.
void Database::saveToFile() {
    ofstream file("students.csv");
    if (!file.is_open()) {
        cout << "[ERROR] Could not write students.csv" << endl;
        return;
    }
    file << "student_id|name|username|password|email|role\n";
    Student* curr = studentsHead;
    while (curr != nullptr) {
        file << curr->getStudentId() << "|"
            << curr->getName() << "|"
            << curr->getUsername() << "|"
            << curr->getPassword() << "|"
            << curr->getEmail() << "|"
            << curr->getRole() << "\n";
        curr = curr->getNext();
    }
    file.close();
}


// loadfromfile function reads saved records from the data file.
void Database::loadFromFile() {
    string filename = "students.csv";
    ifstream file(filename);
    if (!file.is_open()) {
        filename = "users.csv";
        file.open(filename);
        if (!file.is_open()) {
            return;
        }
        cout << "[INFO] Migrating legacy users.csv -> students.csv" << endl;
    }
    string line;
    getline(file, line);
    Student* tail = nullptr;
    int maxId = 0;
    int skipped = 0;
    int upgraded = 0;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }
        char delimiter = line.find('|') != string::npos ? '|' : ',';
        vector<string> f = splitLine(line, delimiter);
        string name, username, password, email, role;
        int id;
        if (f.size() == 6) {
            if (!toIntSafe(f[0], id)) {
                ++skipped;
                continue;
            }
            name = f[1];
            username = f[2];
            password = f[3];
            email = f[4];
            role = f[5];
        }
        else if (f.size() == 5) {
            if (!toIntSafe(f[0], id)) {
                ++skipped;
                continue;
            }
            username = f[1];
            name = username;
            password = f[2];
            email = f[3];
            role = f[4];
        }
        else {
            ++skipped;
            continue;
        }
        if (id <= 0 || username.empty() || password.empty()) {
            ++skipped;
            continue;
        }
        if (name.empty()) {
            name = username;
        }
        if (role == "user") {
            role = "student";
        }
        if (role != "admin" && role != "student") {
            role = "student";
        }
        if (!isEncryptedFormat(password)) {
            password = encryptPassword(password);
            ++upgraded;
        }
        Student* student = new Student(id, name, username, password, email, role);
        if (!index.insert(username, student)) {
            cerr << "[ERROR] Duplicate student found during load: " << username << endl;
            delete student;
            continue;
        }
        if (studentsHead == nullptr) {
            studentsHead = student;
            tail = student;
        }
        else {
            tail->setNext(student);
            tail = student;
        }
        if (id > maxId) {
            maxId = id;
        }
    }
    file.close();
    nextStudentId = maxId + 1;
    if (skipped > 0) {
        cout << "[WARNING] " << skipped << " malformed account record(s) skipped." << endl;
    }
    if (upgraded > 0) {
        cout << "[SECURITY] " << upgraded << " plain password(s) encrypted successfully." << endl;
        saveToFile();
    }
    if (filename == "users.csv") {
        saveToFile();
    }
}

// displayallstudents function shows all student records in a readable table.
void Database::displayAllStudents() {
    cout << "\n========== ALL REGISTERED STUDENTS ==========" << endl;
    if (studentsHead == nullptr) {
        cout << "No students registered yet." << endl;
        return;
    }
    cout << left << setw(6) << "ID"
        << setw(22) << "Name"
        << setw(18) << "Username"
        << setw(28) << "Email"
        << setw(10) << "Role" << endl;
    cout << "----------------------------------------------------------------------------------" << endl;
    Student* curr = studentsHead;
    while (curr) {
        cout << left << setw(6) << curr->getStudentId()
            << setw(22) << curr->getName()
            << setw(18) << curr->getUsername()
            << setw(28) << curr->getEmail()
            << setw(10) << curr->getRole() << endl;
        curr = curr->getNext();
    }
    cout << "\n(Passwords are encrypted and never displayed)" << endl;
}

// displaystudentdetails function shows the saved details for one student.
void Database::displayStudentDetails(int studentId) {
    Student* curr = studentsHead;
    while (curr) {
        if (curr->getStudentId() == studentId) {
            cout << "\n========== STUDENT DETAILS ==========" << endl;
            cout << "Student ID : " << curr->getStudentId() << endl;
            cout << "Name       : " << curr->getName() << endl;
            cout << "Username   : " << curr->getUsername() << endl;
            cout << "Email      : " << curr->getEmail() << endl;
            cout << "Role       : " << curr->getRole() << endl;
            cout << "Password   : [ENCRYPTED - hidden for security]" << endl;
            cout << "=====================================" << endl;
            return;
        }
        curr = curr->getNext();
    }
    cout << "\nStudent not found!" << endl;
}

// getstudentbyid function returns the student record with the matching id.
Student* Database::getStudentById(int studentId) {
    Student* curr = studentsHead;
    while (curr) {
        if (curr->getStudentId() == studentId) return curr;
        curr = curr->getNext();
    }
    return nullptr;
}

// collectstudents function returns all student records as a collection.
void Database::collectStudents(vector<Student*>& out) {
    Student* curr = studentsHead;
    while (curr) {
        out.push_back(curr);
        curr = curr->getNext();
    }
}