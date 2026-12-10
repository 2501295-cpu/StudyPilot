#ifndef TASK_H
#define TASK_H
#include <string>
using namespace std;

// task structure
class Task {
    string courseID, title, deadline;
    double estimatedHours;
    int difficulty;
    int creditHours;
    double priorityScore;
    int id;
    double remainingHours;
    bool completed;
    Task* next;

    // priority data
    struct ScoreParts {
        double urgency, workload, difficulty, credit;
    };

public:
    Task();
    Task(string courseID, string title, string deadline, double estimatedHours, int difficulty);
    void setCourseID(string courseID);
    void setTitle(string title);
    void setDeadline(string deadline);
    void setEstimatedHours(double estimatedHours);
    void setDifficulty(int difficulty);
    void setCreditHours(int creditHours);
    void setId(int id);
    void setNext(Task* next);
    void setCompleted(bool completed);
    bool isOverdue();
    bool isPriorityEligible();
    void setPriorityScore(double score);
    string getCourseID();
    string getTitle();
    string getDeadline();
    double getEstimatedHours();
    int getDifficulty();
    int getCreditHours();
    int getId();
    Task* getNext();
    bool getCompleted();
    double getRemainingHours();
    double getPriorityScore();
    void setRemainingHours(double hours);
    void calculatePriorityScore();
    int getDaysLeft();
    void showPriorityBreakdown();
    void getScoreParts(double& urgency, double& workload, double& difficulty, double& credit);

private:
    ScoreParts computeParts();
};
#endif