// adminmain implementation starts the admin service.
#include "AdminServer.h"
#include <cstdlib>
#include <cstring>
#include <iostream>
// main function starts the application and runs its main menu.
int main(int argc, char** argv) {
    int port = 8080;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = std::atoi(argv[++i]);
        else if (std::atoi(argv[i]) > 0) port = std::atoi(argv[i]);
    }
    runAdminServer(port);
    return 0;
}