// studypilot implementation starts the student application.
#include <iostream>
#include <cstdlib>
#include <string>
#include "Home.h"
#include "Auth.h"
#include "ReminderService.h"
#include "WebServer.h"
using namespace std;


// main function starts the application and runs its main menu.
int main(int argc, char* argv[]) {



    if (argc >= 2 && string(argv[1]) == "--reminders") {
        runGlobalReminderScan();
        return 0;
    }

    if (argc >= 2 && string(argv[1]) == "--web") {
        int port = 8081;
        if (argc >= 3) {
            int p = atoi(argv[2]);
            if (p > 0 && p < 65536) port = p;
        }
        runWebServer(port);
        return 0;
    }
    Database db;
    Auth auth(db);
    while (true) {
        int role = auth.showLoginScreen();
        if (role == 0) {
            break;
        }
        else if (role == 2) {
            Student* s = db.getCurrentStudent();
            if (s != nullptr) {
                Home home(s->getStudentId(), s->getUsername(), s->getEmail());
                home.showMenu();
                db.logout();
                cout << "\nLogged out successfully!" << endl;
                system("pause");
            }
        }
    }
    return 0;
}