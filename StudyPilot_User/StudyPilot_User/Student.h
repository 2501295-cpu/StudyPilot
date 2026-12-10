#ifndef STUDENT_H
#define STUDENT_H
#include <string>
using namespace std;

// student data structure
class Student {
    int studentId;
    string name;         // full name (duplicate allowed)
    string username;     // UNIQUE
    string password;
    string email;
    string role;
    Student* next;
public:
    // constructors
    Student();
    Student(int id, string name, string username, string password, string email, string role);

    // mutators
    void setStudentId(int id);
    void setName(string name);
    void setUsername(string username);
    void setPassword(string password);
    void setEmail(string email);
    void setRole(string role);
    void setNext(Student* next);

    // accessors
    int getStudentId();
    string getName();
    string getUsername();
    string getPassword();
    string getEmail();
    string getRole();
    Student* getNext();
};
#endif