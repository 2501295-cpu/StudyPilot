#ifndef AUTH_H
#define AUTH_H

#include "Database.h"
#include <string>
using namespace std;

// authentication class
class Auth {
    Database& db;
    bool validatePassword(string password, string& errorMsg);
    bool validateEmail(string email, string& errorMsg);
public:
    Auth(Database& db);
    int showLoginScreen();
    void showRegisterScreen();
    void showStudentMenu();
};
#endif