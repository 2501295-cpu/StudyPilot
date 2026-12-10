#ifndef COURSE_H
#define COURSE_H
#include <string>
using namespace std;

// course data structure
class Course {
    string id, name;
    int creditHours;
    int difficulty;
    Course* next;
public:
    Course();
    Course(string id, string name, int creditHours, int difficulty);

    void setId(string id);
    void setName(string name);
    void setCreditHours(int creditHours);
    void setDifficulty(int difficulty);
    void setNext(Course* next);

    string getId();
    string getName();
    int getCreditHours();
    int getDifficulty();
    Course* getNext();
};
#endif