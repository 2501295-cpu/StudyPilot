#ifndef ADMINMAILER_H
#define ADMINMAILER_H
#include <string>
// Sends one e-mail through Gmail (PowerShell). Used only for admin e-mails.
bool sendAdminEmail(const std::string& toEmail, const std::string& subject, const std::string& body);
#endif
