#ifndef ADMINMAILER_H
#define ADMINMAILER_H
#include <string>

bool sendAdminEmail(const std::string& toEmail, const std::string& subject, const std::string& body);
#endif