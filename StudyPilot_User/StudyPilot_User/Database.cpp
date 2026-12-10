#include "Database.h"
#include "CsvUtils.h"
#include "InputUtils.h"
#include "PasswordUtils.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdio> // Added for remove() function

using namespace std;

Database::Database() {
    studentsHead = nullptr;
    nextStudentId = 1;
    currentStudentId = -1;
    loadFromFile();
}

Database::~Database() {
    saveToFile();
    while (studentsHead) {
        Student* temp = studentsHead;
        studentsHead = studentsHead->getNext();
        delete temp;
    }
}

// lookup function
Student* Database::findStudentByUsername(string username) {
    return index.find(username);
}

bool Database::studentExists(string username) {
    return findStudentByUsername(username) != nullptr;
}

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

// registration function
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

// login function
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

void Database::logout() {
    currentStudentId = -1;
}

int Database::getCurrentStudentId() {
    return currentStudentId;
}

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

// UPDATED: Single student delete (deletes account + ALL files)
bool Database::deleteStudent(int studentId) {
    if (studentId == currentStudentId) {
        return false; // Cannot delete currently logged in student
    }

    Student* curr = studentsHead;
    Student* prev = nullptr;

    while (curr) {
        if (curr->getStudentId() == studentId) {
            // 1. Unlink from Linked List
            if (prev == nullptr) {
                studentsHead = curr->getNext();
            }
            else {
                prev->setNext(curr->getNext());
            }
            
            // 2. Remove from Hash Table index
            index.remove(curr->getUsername());
            delete curr;

            // 3. PERMANENTLY DELETE all associated data files
            string cFile = "courses_student_" + to_string(studentId) + ".csv";
            string tFile = "tasks_student_" + to_string(studentId) + ".csv";
            string pFile = "profile_student_" + to_string(studentId) + ".csv";
            string rFile = "reminders_student_" + to_string(studentId) + ".log";

            remove(cFile.c_str());
            remove(tFile.c_str());
            remove(pFile.c_str());
            remove(rFile.c_str());

            // 4. Save updated students list
            saveToFile();
            return true;
        }
        prev = curr;
        curr = curr->getNext();
    }
    return false;
}

// UPDATED: Delete ALL students (deletes all accounts + ALL files)
int Database::deleteAllStudents() {
    int count = 0;
    index.clear();
    
    while (studentsHead) {
        Student* temp = studentsHead;
        studentsHead = studentsHead->getNext();
        int id = temp->getStudentId();
        delete temp;
        
        // Delete all associated files for this student
        string cFile = "courses_student_" + to_string(id) + ".csv";
        string tFile = "tasks_student_" + to_string(id) + ".csv";
        string pFile = "profile_student_" + to_string(id) + ".csv"; // ADDED: Profile file
        string rFile = "reminders_student_" + to_string(id) + ".log";
        
        remove(cFile.c_str());
        remove(tFile.c_str());
        remove(pFile.c_str()); // ADDED
        remove(rFile.c_str());
        
        count++;
    }
    
    currentStudentId = -1;
    nextStudentId = 1;
    saveToFile();
    return count;
}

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

int Database::getTotalStudents() {
    int count = 0;
    Student* curr = studentsHead;
    while (curr) {
        count++;
        curr = curr->getNext();
    }
    return count;
}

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

int Database::getStudentCount() {
    return getTotalStudents() - getAdminCount();
}

// save function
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

// load function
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

Student* Database::getStudentById(int studentId) {
    Student* curr = studentsHead;
    while (curr) {
        if (curr->getStudentId() == studentId) return curr;
        curr = curr->getNext();
    }
    return nullptr;
}

void Database::collectStudents(vector<Student*>& out) {
    Student* curr = studentsHead;
    while (curr) {
        out.push_back(curr);
        curr = curr->getNext();
    }
}
