#ifndef STUDENT_H
#define STUDENT_H
#include <string>
using namespace std;


class Student {
    int studentId;
    string name;
    string username;
    string password;
    string email;
    string role;
    Student* next;
public:

    Student();
    Student(int id, string name, string username, string password, string email, string role);


    void setStudentId(int id);
    void setName(string name);
    void setUsername(string username);
    void setPassword(string password);
    void setEmail(string email);
    void setRole(string role);
    void setNext(Student* next);


    int getStudentId();
    string getName();
    string getUsername();
    string getPassword();
    string getEmail();
    string getRole();
    Student* getNext();
};
#endif