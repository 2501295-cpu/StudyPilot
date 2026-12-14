// adminmailer implementation builds and sends e-mail messages from the admin tools.

#define _CRT_SECURE_NO_WARNINGS
#include "AdminMailer.h"
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdio>
#include <cstdlib>
using namespace std;

static const string GMAIL_USER = "shiekhahmer1234@gmail.com";
static const string GMAIL_APP_PASS = "rhgr hszp ynkg hgdn";

// psescape function escapes text before passing it to the mail command.
static string psEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '\'') {
            out += "''";
        }
        else {
            out += c;
        }
    }
    return out;
}

// sendadminemail function sends the requested message to its intended recipient.
bool sendAdminEmail(const string& toEmail, const string& subject, const string& body) {
    const char* tmp = getenv("TEMP");
    string tempDir = (tmp ? string(tmp) : "C:\\Windows\\Temp");
    string psPath = tempDir + "\\sp_mail.ps1";
    string bodyPath = tempDir + "\\sp_body.txt";
    string logPath = tempDir + "\\sp_log.txt";


    ofstream bodyFile(bodyPath, ios::binary);
    if (!bodyFile.is_open()) {
        cerr << "[Email] Cannot write to temp folder: " << tempDir << "\n";
        return false;
    }
    bodyFile << "\xEF\xBB\xBF";
    bodyFile << body;
    bodyFile.close();


    ofstream ps(psPath, ios::binary);
    if (!ps.is_open()) {
        cerr << "[Email] Cannot create PS script at: " << psPath << "\n";
        return false;
    }
    ps << "\xEF\xBB\xBF";
    ps << "try {\n";
    ps << "    $pass = ConvertTo-SecureString '" << psEscape(GMAIL_APP_PASS) << "' -AsPlainText -Force\n";
    ps << "    $cred = New-Object System.Management.Automation.PSCredential('"
       << psEscape(GMAIL_USER) << "', $pass)\n";
    ps << "    $body = Get-Content -Path '" << psEscape(bodyPath) << "' -Raw -Encoding UTF8\n";
    ps << "    $params = @{\n";
    ps << "        SmtpServer = 'smtp.gmail.com'\n";
    ps << "        Port       = 587\n";
    ps << "        UseSsl     = $true\n";
    ps << "        Credential = $cred\n";
    ps << "        From       = '" << psEscape(GMAIL_USER) << "'\n";
    ps << "        To         = '" << psEscape(toEmail) << "'\n";
    ps << "        Subject    = '" << psEscape(subject) << "'\n";
    ps << "        Body       = $body\n";
    ps << "        Encoding   = [System.Text.Encoding]::UTF8\n";
    ps << "    }\n";
    ps << "    Send-MailMessage @params\n";
    ps << "    Write-Output 'SUCCESS'\n";
    ps << "} catch {\n";
    ps << "    Write-Output \"PSERROR: $($_.Exception.Message)\"\n";
    ps << "    exit 1\n";
    ps << "}\n";
    ps.close();


    string cmd = "powershell.exe -NonInteractive -ExecutionPolicy Bypass"
                 " -File \"" + psPath + "\""
                 " > \"" + logPath + "\" 2>&1";
    int ret = system(cmd.c_str());


    string psOutput;
    ifstream log(logPath);
    if (log.is_open()) {
        string line;
        while (getline(log, line)) {
            psOutput += line + "\n";
        }
        log.close();
    }


    remove(psPath.c_str());
    remove(logPath.c_str());
    remove(bodyPath.c_str());


    if (ret != 0 || psOutput.find("PSERROR") != string::npos) {
        cerr << "\n[Email] FAILED.\n";
        cerr << "------------------\n";
        istringstream ss(psOutput);
        string line;
        while (getline(ss, line)) {
            if (!line.empty()) {
                cerr << "  " << line << "\n";
            }
        }
        return false;
    }

    cout << "[Email] Sent successfully to " << toEmail << "\n";
    return true;
}