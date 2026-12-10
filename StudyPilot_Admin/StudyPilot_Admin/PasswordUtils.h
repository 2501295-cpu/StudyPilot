#ifndef PASSWORDUTILS_H
#define PASSWORDUTILS_H

#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <iostream>
using namespace std;

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <conio.h>
#endif
inline unsigned int sha_rotr(unsigned int x, int n) {
    return (x >> n) | (x << (32 - n));
}

inline string sha256(const string& input) {
    static const unsigned int K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    unsigned int H[8] = {
        0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
    };
    unsigned long long bitLen = static_cast<unsigned long long>(input.size()) * 8ULL;
    string msg = input;
    msg.push_back(static_cast<char>(0x80));
    while (msg.size() % 64 != 56) {
        msg.push_back(static_cast<char>(0x00));
    }
    for (int i = 7; i >= 0; i--) {
        msg.push_back(static_cast<char>((bitLen >> (i * 8)) & 0xFFULL));
    }
    for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        unsigned int w[64];
        for (int i = 0; i < 16; i++) {
            w[i] = (static_cast<unsigned int>(static_cast<unsigned char>(msg[chunk + i * 4])) << 24) |
                (static_cast<unsigned int>(static_cast<unsigned char>(msg[chunk + i * 4 + 1])) << 16) |
                (static_cast<unsigned int>(static_cast<unsigned char>(msg[chunk + i * 4 + 2])) << 8) |
                (static_cast<unsigned int>(static_cast<unsigned char>(msg[chunk + i * 4 + 3])));
        }
        for (int i = 16; i < 64; i++) {
            unsigned int s0 = sha_rotr(w[i - 15], 7) ^ sha_rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            unsigned int s1 = sha_rotr(w[i - 2], 17) ^ sha_rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        unsigned int a = H[0], b = H[1], c = H[2], d = H[3];
        unsigned int e = H[4], f = H[5], g = H[6], h = H[7];
        for (int i = 0; i < 64; i++) {
            unsigned int S1 = sha_rotr(e, 6) ^ sha_rotr(e, 11) ^ sha_rotr(e, 25);
            unsigned int ch = (e & f) ^ ((~e) & g);
            unsigned int temp1 = h + S1 + ch + K[i] + w[i];
            unsigned int S0 = sha_rotr(a, 2) ^ sha_rotr(a, 13) ^ sha_rotr(a, 22);
            unsigned int maj = (a & b) ^ (a & c) ^ (b & c);
            unsigned int temp2 = S0 + maj;
            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }
        H[0] += a;
        H[1] += b;
        H[2] += c;
        H[3] += d;
        H[4] += e;
        H[5] += f;
        H[6] += g;
        H[7] += h;
    }
    ostringstream oss;
    for (int i = 0; i < 8; i++) {
        oss << hex << setw(8) << setfill('0') << H[i];
    }
    return oss.str();
}

inline string generateSalt() {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> dist(0, 15);
    const char* hexChars = "0123456789abcdef";
    string salt;
    for (int i = 0; i < 16; i++) {
        salt += hexChars[dist(gen)];
    }
    return salt;
}

inline string hashPassword(const string& password, const string& salt) {
    string h = sha256(salt + password);
    for (int i = 0; i < 10000; i++) {
        h = sha256(h + salt);
    }
    return h;
}

inline string encryptPassword(const string& plainPassword) {
    string salt = generateSalt();
    return salt + "$" + hashPassword(plainPassword, salt);
}

inline bool isEncryptedFormat(const string& stored) {
    if (stored.size() != 81) {
        return false;
    }
    if (stored[16] != '$') {
        return false;
    }
    for (size_t i = 0; i < stored.size(); i++) {
        if (i == 16) {
            continue;
        }
        char c = stored[i];
        bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!ok) {
            return false;
        }
    }
    return true;
}

inline bool verifyPassword(const string& plainPassword, const string& stored) {
    if (!isEncryptedFormat(stored)) {
        return plainPassword == stored;
    }
    string salt = stored.substr(0, 16);
    string expected = stored.substr(17);
    string actual = hashPassword(plainPassword, salt);
    if (actual.size() != expected.size()) {
        return false;
    }
    unsigned char diff = 0;
    for (size_t i = 0; i < actual.size(); i++) {
        diff |= static_cast<unsigned char>(actual[i] ^ expected[i]);
    }
    return diff == 0;
}

inline bool readPasswordMasked(const string& prompt, string& out) {
    out.clear();
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO oldInfo;
    bool haveInfo = GetConsoleCursorInfo(hOut, &oldInfo) != 0;
    if (haveInfo) {
        CONSOLE_CURSOR_INFO hiddenInfo = oldInfo;
        hiddenInfo.bVisible = FALSE;
        SetConsoleCursorInfo(hOut, &hiddenInfo);
    }
    cout << prompt << flush;
    bool showing = false;
    bool done = false;
    size_t maxLen = 0;
    while (!done) {
        bool changed = false;
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 0 || ch == 224) {
                if (_kbhit()) {
                    _getch();
                }
            }
            else if (ch == '\r' || ch == '\n') {
                done = true;
            }
            else if (ch == '\b') {
                if (!out.empty()) {
                    out.pop_back();
                    changed = true;
                }
            }
            else if (ch == 9) {
            }
            else if (ch == 3) {
                out.clear();
                done = true;
            }
            else if (ch >= 32 && ch <= 126) {
                out += static_cast<char>(ch);
                changed = true;
            }
        }
        bool holdNow = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
        if (holdNow != showing) {
            showing = holdNow;
            changed = true;
        }
        if (changed && !done) {
            string shown = showing ? out : string(out.size(), '*');
            if (shown.size() > maxLen) {
                maxLen = shown.size();
            }
            string pad(maxLen - shown.size(), ' ');
            cout << "\r" << prompt << shown << pad << flush;
        }
        Sleep(10);
    }
    string finalMask(out.size(), '*');
    string pad(maxLen > finalMask.size() ? maxLen - finalMask.size() : 0, ' ');
    cout << "\r" << prompt << finalMask << pad << endl;
    if (haveInfo) {
        SetConsoleCursorInfo(hOut, &oldInfo);
    }
    if (out.empty()) {
        cout << "\n[CANCELLED] Blank password - returning to menu." << endl;
        return false;
    }
    return true;
#else
    cout << prompt << flush;
    if (!getline(cin, out)) {
        cin.clear();
        return false;
    }
    if (out.empty()) {
        cout << "\n[CANCELLED] Blank password - returning to menu." << endl;
        return false;
    }
    return true;
#endif
}
#endif