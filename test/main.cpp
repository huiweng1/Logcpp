//
// Created by wenghui on 20-4-1.
//
#include <iostream>
#include "logapi.h"

using namespace std;

int main() {

    const char* module = "TTT";
    int enable = 1;
    int level =  LOGLEVEL_DEBUG;
    int mode = 1;
    const char* files_path = "/home/wenghui/logFile";


    std::cout << "Hello, World!" << std::endl;

    InitLog(enable,
            module,
             level,
             mode,
             files_path);

    while(1){
        Trace("vvvvvv");
        Info("sdsd");
        Debug("lllllhfghsddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd");
    }


    return 0;
}
