#ifndef CSVUTILS_H
#define CSVUTILS_H

#include <string>
#include <vector>
#include <sstream>
using namespace std;

inline string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// split function
inline vector<string> splitLine(const string& line, char delim = '|') {
    vector<string> out;
    stringstream ss(line);
    string token;
    while (getline(ss, token, delim)) out.push_back(trim(token));
    return out;
}

inline bool toIntSafe(const string& s, int& out) {
    try { out = stoi(s); return true; }
    catch (...) { return false; }
}
inline bool toDoubleSafe(const string& s, double& out) {
    try { out = stod(s); return true; }
    catch (...) { return false; }
}

#endif