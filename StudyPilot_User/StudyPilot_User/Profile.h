#ifndef PROFILE_H
#define PROFILE_H
#include <string>
using namespace std;

// data structure to maintain student profile
class Profile {
    string degree;
    string university;
    int semester;
public:
    Profile();
    void setDegree(string d);
    void setUniversity(string u);
    void setSemester(int s);
    string getDegree();
    string getUniversity();
    int getSemester();
    void display();
    void saveToFile(int studentId);
    void loadFromFile(int studentId);
};
#endif