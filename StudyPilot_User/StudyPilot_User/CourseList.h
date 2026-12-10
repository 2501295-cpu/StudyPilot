#ifndef COURSELIST_H
#define COURSELIST_H
#include "Course.h"
#include <string>
#include <vector>
using namespace std;

// single linked list class
class CourseList {
    Course* head;
public:
    CourseList();
    ~CourseList();
    CourseList(const CourseList&) = delete;
    CourseList& operator=(const CourseList&) = delete;

    bool insertCourse(string id, string name, int creditHours, int difficulty);
    bool searchCourse(string id);
    void displayCourses();
    bool isEmpty();
    int getCourseCreditHours(string searchId);
    string getCanonicalId(string searchId);
    void saveToFile(int studentId);
    void loadFromFile(int studentId);
    void collectAll(vector<Course*>& out);
};
#endif