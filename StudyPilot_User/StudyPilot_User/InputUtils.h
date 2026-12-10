#ifndef INPUTUTILS_H
#define INPUTUTILS_H

#include <iostream>
#include <string>
#include <cctype>
#include "CsvUtils.h"
using namespace std;

// input helpers

inline void showCancelMessage() {
    cout << "\n[CANCELLED] Blank input - returning to menu." << endl;
}

inline bool parseIntStrict(const string& s, int& out) {
    if (s.empty()) {
        return false;
    }
    size_t start = 0;
    if (s[0] == '+' || s[0] == '-') {
        start = 1;
    }
    if (start >= s.size()) {
        return false;
    }
    for (size_t i = start; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    try {
        out = stoi(s);
        return true;
    }
    catch (...) {
        return false;
    }
}

inline bool parseDoubleStrict(const string& s, double& out) {
    if (s.empty()) {
        return false;
    }
    bool dotSeen = false;
    size_t start = 0;
    if (s[0] == '+' || s[0] == '-') {
        start = 1;
    }
    if (start >= s.size()) {
        return false;
    }
    for (size_t i = start; i < s.size(); i++) {
        if (s[i] == '.') {
            if (dotSeen) {
                return false;
            }
            dotSeen = true;
        }
        else if (s[i] < '0' || s[i] > '9') {
            return false;
        }
    }
    try {
        out = stod(s);
        return true;
    }
    catch (...) {
        return false;
    }
}

inline bool readLineOrCancel(const string& prompt, string& out) {
    cout << prompt;
    if (!getline(cin, out)) {
        cin.clear();
        showCancelMessage();
        return false;
    }
    out = trim(out);
    if (out.empty()) {
        showCancelMessage();
        return false;
    }
    return true;
}

inline bool readIntOrCancel(const string& prompt, int& out, int minV, int maxV) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            cin.clear();
            showCancelMessage();
            return false;
        }
        line = trim(line);
        if (line.empty()) {
            showCancelMessage();
            return false;
        }
        int value;
        if (!parseIntStrict(line, value)) {
            cout << "[ERROR] Numbers only please (or press Enter to cancel)." << endl;
            continue;
        }
        if (value < minV || value > maxV) {
            cout << "[ERROR] Value must be between " << minV << " and " << maxV
                << " (or press Enter to cancel)." << endl;
            continue;
        }
        out = value;
        return true;
    }
}

inline bool readDoubleOrCancel(const string& prompt, double& out, double minV, double maxV) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            cin.clear();
            showCancelMessage();
            return false;
        }
        line = trim(line);
        if (line.empty()) {
            showCancelMessage();
            return false;
        }
        double value;
        if (!parseDoubleStrict(line, value)) {
            cout << "[ERROR] Enter a valid number (or press Enter to cancel)." << endl;
            continue;
        }
        if (value < minV || value > maxV) {
            cout << "[ERROR] Value must be between " << minV << " and " << maxV
                << " (or press Enter to cancel)." << endl;
            continue;
        }
        out = value;
        return true;
    }
}

inline bool readYesNoOrCancel(const string& prompt, bool& yes) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            cin.clear();
            showCancelMessage();
            return false;
        }
        line = trim(line);
        if (line.empty()) {
            showCancelMessage();
            return false;
        }
        if (line == "y" || line == "Y" || line == "yes" || line == "YES") {
            yes = true;
            return true;
        }
        if (line == "n" || line == "N" || line == "no" || line == "NO") {
            yes = false;
            return true;
        }
        cout << "[ERROR] Type y or n (or press Enter to cancel)." << endl;
    }
}

// date validation

inline bool isValidDate(const string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && !isdigit(static_cast<unsigned char>(s[i]))) return false;
    int y = stoi(s.substr(0, 4)), m = stoi(s.substr(5, 2)), d = stoi(s.substr(8, 2));
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return false;
    static const int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int maxDay = daysInMonth[m - 1];
    bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    if (m == 2 && leap) maxDay = 29;
    return d <= maxDay;
}

inline bool readSafeLine(const string& prompt, string& out) {
    while (true) {
        if (!readLineOrCancel(prompt, out)) return false;
        if (out.find('|') == string::npos) return true;
        cout << "[ERROR] The '|' character is not allowed. Try again (or Enter to cancel)." << endl;
    }
}

inline bool readDateOrCancel(const string& prompt, string& out) {
    while (true) {
        if (!readLineOrCancel(prompt, out)) return false;
        if (isValidDate(out)) return true;
        cout << "[ERROR] Use a real date as YYYY-MM-DD (e.g. 2026-12-31)." << endl;
    }
}

// case insensitive helpers

inline string toLowerStr(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    }
    return s;
}

inline bool equalsIgnoreCase(const string& a, const string& b) {
    return toLowerStr(a) == toLowerStr(b);
}

#endif