// auth implementation validates accounts and manages sign-in and registration.
#include "Auth.h"
#include "Home.h"
#include "InputUtils.h"
#include "EmailSender.h"
#include "PasswordUtils.h"
#include <vector>
#include <sstream>
#include <ctime>
#include <iostream>
#include <cstdlib>
#include <cctype>
#include <algorithm>
#include "Profile.h"

using namespace std;

// auth function stores the database connection used by account screens.
Auth::Auth(Database& db) : db(db) {}

// profileinfomenu function shows profile details and available profile actions.
void profileInfoMenu(int studentId) {
    int choice;
    do {
        system("cls");
        cout << "\n========================================" << endl;
        cout << "          PROFILE INFO" << endl;
        cout << "========================================" << endl;
        cout << "1. Add / Update Degree" << endl;
        cout << "2. Add / Update University Name" << endl;
        cout << "3. Add / Update Semester" << endl;
        cout << "4. View My Profile Info" << endl;
        cout << "0. Back" << endl;
        cout << "----------------------------------------" << endl;
        cout << "Enter choice: ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\n[ERROR] Invalid input!" << endl;
            system("pause");
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        Profile p;
        p.loadFromFile(studentId);
        switch (choice) {
        case 1: {
            system("cls");
            cout << "\n--- Add / Update Degree ---" << endl;
            if (!p.getDegree().empty()) {
                cout << "Current: " << p.getDegree() << endl;
            }
            string degree;
            if (!readSafeLine("Enter Degree (e.g. BS Computer Science): ", degree)) {
                cout << "\n[CANCELLED] Nothing changed." << endl;
                system("pause");
                break;
            }
            if (trim(degree).empty()) {
                cout << "\n[CANCELLED] Nothing changed." << endl;
                system("pause");
                break;
            }
            p.setDegree(trim(degree));
            p.saveToFile(studentId);
            cout << "\n[SUCCESS] Degree saved!" << endl;
            system("pause");
            break;
        }
        case 2: {
            system("cls");
            cout << "\n--- Add / Update University Name ---" << endl;
            if (!p.getUniversity().empty()) {
                cout << "Current: " << p.getUniversity() << endl;
            }
            string uni;
            if (!readSafeLine("Enter University (e.g. Air University): ", uni)) {
                cout << "\n[CANCELLED] Nothing changed." << endl;
                system("pause");
                break;
            }
            if (trim(uni).empty()) {
                cout << "\n[CANCELLED] Nothing changed." << endl;
                system("pause");
                break;
            }
            p.setUniversity(trim(uni));
            p.saveToFile(studentId);
            cout << "\n[SUCCESS] University saved!" << endl;
            system("pause");
            break;
        }
        case 3: {
            system("cls");
            cout << "\n--- Add / Update Semester ---" << endl;
            if (p.getSemester() != 0) {
                cout << "Current: " << p.getSemester() << endl;
            }
            int sem;
            if (!readIntOrCancel("Enter Semester (1-8): ", sem, 1, 8)) {
                system("pause");
                break;
            }
            p.setSemester(sem);
            p.saveToFile(studentId);
            cout << "\n[SUCCESS] Semester saved!" << endl;
            system("pause");
            break;
        }
        case 4:
            system("cls");
            p.display();
            system("pause");
            break;
        case 0:
            return;
        default:
            cout << "\n[ERROR] Invalid choice!" << endl;
            system("pause");
        }
    } while (choice != 0);
}

// isvalidusernameformat function checks that a username uses an allowed format.
static bool isValidUsernameFormat(const string& u) {
    if (u.length() < 3) {
        return false;
    }
    for (char c : u) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_';
        if (!ok) {
            return false;
        }
    }
    return true;
}


// makeusernamesuggestions function creates available username choices from the student name.
static vector<string> makeUsernameSuggestions(Database& db, const string& name) {
    static bool seeded = false;
    if (!seeded) {
        srand(static_cast<unsigned int>(time(nullptr)));
        seeded = true;
    }
    vector<string> words;
    stringstream ss(name);
    string w;
    while (ss >> w) {
        string clean;
        for (char c : w) {
            if (isalnum(static_cast<unsigned char>(c))) {
                clean += static_cast<char>(tolower(static_cast<unsigned char>(c)));
            }
        }
        if (!clean.empty()) {
            words.push_back(clean);
        }
    }
    if (words.empty()) {
        words.push_back("student");
    }
    string first = words.front();
    string last = words.back();
    string initials;
    for (size_t i = 0; i < words.size(); i++) {
        initials += words[i][0];
    }
    vector<string> bases;
    if (words.size() >= 2) {
        bases.push_back(first + "." + last);
        bases.push_back(first + last);
        bases.push_back(initials + last);
        bases.push_back(last + "." + first);
        bases.push_back(first + "." + initials);
    }
    else {
        bases.push_back(first);
        bases.push_back(first + ".student");
        bases.push_back("the" + first);
    }
    vector<string> out;
    for (size_t i = 0; i < bases.size() && out.size() < 3; i++) {
        if (bases[i].length() >= 4 && !db.studentExists(bases[i])) {
            out.push_back(bases[i]);
        }
    }
    int attempts = 0;
    while (out.size() < 3 && attempts < 300) {
        attempts++;
        string base = bases[attempts % bases.size()];
        int num = 1 + rand() % 999;
        string candidate = base + to_string(num);
        if (candidate.length() < 4) {
            continue;
        }
        if (db.studentExists(candidate)) {
            continue;
        }
        bool duplicate = false;
        for (size_t i = 0; i < out.size(); i++) {
            if (out[i] == candidate) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            out.push_back(candidate);
        }
    }
    while (out.size() < 3) {
        out.push_back(first + to_string(1000 + static_cast<int>(out.size())));
    }
    return out;
}



// validatepassword function checks that a password meets the account rules.
bool Auth::validatePassword(string password, string& errorMsg) {
    if (password.length() < 8) {
        errorMsg = "Password must be at least 8 characters long";
        return false;
    }
    bool hasUpper = false, hasLower = false, hasDigit = false, hasSymbol = false;
    for (char c : password) {
        if (isupper(c)) {
            hasUpper = true;
        }
        else if (islower(c)) {
            hasLower = true;
        }
        else if (isdigit(c)) {
            hasDigit = true;
        }
        else {
            hasSymbol = true;
        }
    }
    if (!hasUpper) {
        errorMsg = "Password must contain at least one uppercase letter";
        return false;
    }
    if (!hasLower) {
        errorMsg = "Password must contain at least one lowercase letter";
        return false;
    }
    if (!hasDigit) {
        errorMsg = "Password must contain at least one number";
        return false;
    }
    if (!hasSymbol) {
        errorMsg = "Password must contain at least one symbol (@, #, $, etc.)";
        return false;
    }
    return true;
}


// validateemail function checks that an e-mail address uses an accepted format.
bool Auth::validateEmail(string email, string& errorMsg) {
    if (email.empty()) {
        errorMsg = "Email cannot be empty";
        return false;
    }
    size_t atPos = email.find('@');
    if (atPos == string::npos) {
        errorMsg = "Email must contain '@' symbol";
        return false;
    }
    if (atPos == 0) {
        errorMsg = "Email must have username before '@'";
        return false;
    }
    if (email.find('@', atPos + 1) != string::npos) {
        errorMsg = "Email must contain only one '@'";
        return false;
    }
    string domain = email.substr(atPos + 1);
    if (domain.empty()) {
        errorMsg = "Email must have domain after '@'";
        return false;
    }
    string domainLower = domain;
    transform(domainLower.begin(), domainLower.end(), domainLower.begin(), ::tolower);
    string allowedDomains[] = {
        "gmail.com", "yahoo.com", "yahoo.co.in",
        "outlook.com", "hotmail.com", "live.com",
        "icloud.com", "aol.com", "protonmail.com",
        "edu.pk", "nu.edu.pk", "fast.edu.pk",
        "uol.edu.pk", "uet.edu.pk", "pu.edu.pk", "students.au.edu.pk"
    };
    bool isValidDomain = false;
    int numDomains = sizeof(allowedDomains) / sizeof(allowedDomains[0]);
    for (int i = 0; i < numDomains; i++) {
        if (domainLower == allowedDomains[i]) {
            isValidDomain = true;
            break;
        }
    }
    if (!isValidDomain) {
        errorMsg = "Invalid email domain. Supported: gmail.com, yahoo.com, outlook.com, etc.";
        return false;
    }
    if (domain.find('.') == string::npos) {
        errorMsg = "Domain must contain a '.'";
        return false;
    }
    return true;
}


// showloginscreen function displays the student sign-in form and handles its result.
int Auth::showLoginScreen() {
    while (true) {
        system("cls");
        cout << "\n========================================" << endl;
        cout << "   StudyPilot - Login Panel" << endl;
        cout << "========================================" << endl;
        cout << "1. Student Login" << endl;
        cout << "2. Student Register" << endl;
        cout << "0. Exit Program" << endl;
        cout << "----------------------------------------" << endl;
        int choice;
        if (!readIntOrCancel("\nEnter choice: ", choice, 0, 2)) {
            continue;
        }
        if (choice == 1) {
            system("cls");
            cout << "\n--- Student Login ---" << endl;
            string username, password;
            if (!readSafeLine("Username: ", username)) {
                system("pause");
                continue;
            }
            cout << "(Hold TAB to see password while typing)" << endl;
            if (!readPasswordMasked("Password: ", password)) {
                system("pause");
                continue;
            }
            Student* student = db.loginStudent(username, password);
            if (student) {
                cout << "\n[SUCCESS] Welcome, " << student->getUsername() << "!" << endl;
                system("pause");
                showStudentMenu();
            }
            else {
                cout << "\n[ERROR] Invalid student credentials!" << endl;
                system("pause");
            }
        }
        else if (choice == 2) {
            showRegisterScreen();
        }
        else if (choice == 0) {
            cout << "\nGoodbye!" << endl;
            return 0;
        }
    }
}


// showregisterscreen function displays the registration form and handles its result.
void Auth::showRegisterScreen() {
    system("cls");
    cout << "\n--- Register New Student Account ---" << endl;
    cout << "(Blank Enter at any field = cancel)\n" << endl;
    string name;
    if (!readSafeLine("Your Full Name: ", name)) {
        system("pause");
        return;
    }
    string username;
    while (true) {
        vector<string> suggestions = makeUsernameSuggestions(db, name);
        cout << "\n  Suggested usernames for \"" << name << "\":" << endl;
        for (size_t i = 0; i < suggestions.size(); i++) {
            cout << "     " << (i + 1) << ". " << suggestions[i] << endl;
        }
        cout << "     4. Create my own username" << endl;
        if (db.nameExists(name)) {
            cout << "\n  [INFO] This name already exists in the system." << endl;
            cout << "         Same name is allowed - username must be unique." << endl;
        }
        int pick;
        if (!readIntOrCancel("\n  Choose (1-4): ", pick, 1, 4)) {
            system("pause");
            return;
        }
        string candidate;
        if (pick == 4) {
            if (!readSafeLine("  Enter your username: ", candidate)) {
                system("pause");
                return;
            }
            if (!isValidUsernameFormat(candidate)) {
                cout << "\n  [ERROR] Use only letters, numbers, '.' or '_' (min 3 characters)." << endl;
                continue;
            }
        }
        else {
            candidate = suggestions[pick - 1];
        }
        if (db.studentExists(candidate)) {
            cout << "\n  [ERROR] \"" << candidate << "\" is already taken. Pick another:" << endl;
            continue;
        }
        username = candidate;
        cout << "\n  [OK] Username selected: " << username << endl;
        break;
    }
    cout << "\n  [INFO] Password: 8+ chars, 1 Upper, 1 Lower, 1 Number, 1 Symbol" << endl;
    cout << "  [INFO] Email: valid domain (gmail, yahoo, edu.pk, etc.)" << endl;
    cout << "  [INFO] Hold TAB while typing password to see it.\n" << endl;
    string email, password, confirm, errorMsg;
    while (true) {
        if (!readLineOrCancel("  Email: ", email)) {
            system("pause");
            return;
        }
        if (!validateEmail(email, errorMsg)) {
            cout << "  [ERROR] " << errorMsg << endl;
            continue;
        }
        if (db.emailExists(email)) {
            cout << "\n  [ERROR] This email is ALREADY registered!" << endl;
            cout << "          Please enter a DIFFERENT email." << endl;
            cout << "          (Blank Enter = cancel registration)" << endl;
            continue;
        }
        break;
    }
    while (true) {
        if (!readPasswordMasked("  Password: ", password)) {
            system("pause");
            return;
        }
        if (validatePassword(password, errorMsg)) {
            break;
        }
        cout << "  [ERROR] " << errorMsg << endl;
    }
    if (!readPasswordMasked("  Confirm Password: ", confirm)) {
        system("pause");
        return;
    }
    if (password != confirm) {
        cout << "\n[ERROR] Passwords don't match!" << endl;
        system("pause");
        return;
    }
    if (db.registerStudent(name, username, password, email, "student")) {
        cout << "\n[SUCCESS] Account created!" << endl;
        cout << "  Name     : " << name << endl;
        cout << "  Username : " << username << endl;

        cout << "\n[INFO] Sending welcome email to " << email << " ..." << endl;
        cout << "(This may take a few seconds...)" << endl;
        if (sendWelcomeEmail(name, email)) {
            cout << "[SUCCESS] Welcome email sent! Check inbox (and Spam folder)." << endl;
        }
        else {
            cout << "[WARNING] Welcome email could not be sent." << endl;
            cout << "          Account is still created - you can login." << endl;
        }

        cout << "\nPlease login now." << endl;
        system("pause");
    }
    else {
        cout << "\n[ERROR] Registration failed!" << endl;
        system("pause");
    }
}


// showstudentmenu function displays the actions available to the signed-in student.
void Auth::showStudentMenu() {
    int choice;
    do {
        system("cls");
        Student* currentStudent = db.getCurrentStudent();
        if (currentStudent == nullptr) {
            return;
        }
        cout << "\n========================================" << endl;
        cout << "    STUDENT PANEL - Welcome! " << currentStudent->getUsername() << endl;
        cout << "========================================" << endl;
        cout << "1. ADD Profile Info" << endl;
        cout << "2. Access StudyPilot Features" << endl;
        cout << "0. Logout" << endl;
        cout << "----------------------------------------" << endl;
        cout << "Enter choice: ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\n[ERROR] Invalid input!" << endl;
            system("pause");
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        switch (choice) {
        case 1:
            profileInfoMenu(currentStudent->getStudentId());
            break;
        case 2: {
            cout << "\n[INFO] Loading your Courses & Tasks..." << endl;
            system("pause");
            Home home(currentStudent->getStudentId(), currentStudent->getUsername(), currentStudent->getEmail());
            home.showMenu();
            break;
        }
        case 0:
            db.logout();
            cout << "\nLogged out successfully!" << endl;
            system("pause");
            return;
        default:
            cout << "\n[ERROR] Invalid choice!" << endl;
            system("pause");
        }
    } while (choice != 0);
}