#ifndef DATABASE_H
#define DATABASE_H
#include "Student.h"
#include "HashTable.h"
#include <string>
#include<vector>
using namespace std;

// student database
class Database {
private:
    Student* studentsHead;
    int nextStudentId;
    int currentStudentId;
    StudentHashTable index;
    Student* findStudentByUsername(string username);
public:
    Database();
    ~Database();
    bool registerStudent(string name, string username, string password, string email, string role = "student");
    Student* loginStudent(string username, string password);
    void logout();
    int getCurrentStudentId();
    Student* getCurrentStudent();
    bool studentExists(string username);
    bool nameExists(string name);
    bool emailExists(string email);
    bool deleteStudent(int studentId);
    int deleteAllStudents();
    bool changeStudentRole(int studentId, string newRole);
    int getTotalStudents();
    int getAdminCount();
    int getStudentCount();
    void saveToFile();
    void loadFromFile();
    void displayAllStudents();
    void displayStudentDetails(int studentId);
    Student* getStudentById(int studentId);
    void collectStudents(vector<Student*>& out);
};
#endif