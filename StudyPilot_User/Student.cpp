// student implementation stores student account details.
#include "Student.h"

// student function initializes the fields for a student account.
Student::Student() {
    studentId = 0;
    name = "";
    username = "";
    password = "";
    email = "";
    role = "student";
    next = nullptr;
}

// student function initializes the fields for a student account.
Student::Student(int id, string name, string username, string password, string email, string role) {
    this->studentId = id;
    this->name = name;
    this->username = username;
    this->password = password;
    this->email = email;
    this->role = role;
    this->next = nullptr;
}

void Student::setStudentId(int id) { this->studentId = id; }
void Student::setName(string n) { this->name = n; }
void Student::setUsername(string u) { this->username = u; }
void Student::setPassword(string p) { this->password = p; }
void Student::setEmail(string e) { this->email = e; }
void Student::setRole(string r) { this->role = r; }
void Student::setNext(Student* n) { this->next = n; }
int Student::getStudentId() { return studentId; }
string Student::getName() { return name; }
string Student::getUsername() { return username; }
string Student::getPassword() { return password; }
string Student::getEmail() { return email; }
string Student::getRole() { return role; }
Student* Student::getNext() { return next; }