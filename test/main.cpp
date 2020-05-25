//
// Created by wenghui on 20-4-1.
//
#include <iostream>
#include "logapi.h"

using namespace std;

int main() {

    const char *module = "TTT";
    int enable = ENABLE_YES;
    int level = LOGLEVEL_DEBUG;
    int mode = MODE_FILE;
    const char* files_path = "/home/wenghui/logFile";


    std::cout << "Hello, World!" << std::endl;

    if (InitLog(enable,
                module,
                level,
                mode,
                files_path) == 0) {
        while (1) {
            Trace("vvvvvv");
            Info("sdsd");
            Debug("lllllhfghsdddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd");
        }

    }


    return 0;
}
