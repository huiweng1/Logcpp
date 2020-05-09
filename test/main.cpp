//
// Created by wenghui on 20-4-1.
//
#include <iostream>
#include "logapi.h"

using namespace std;

int main() {

    char* module = "TTT";
    char* enable = "yes";
    char* level =  "DEBUG";
    char* mode = "file";
    char* files_path = "/home/wenghui/logFile";
    int rotation_count = 4;
    int rotation_size =  10;
    char* rotation_period =  "daily";
    char* compression = "yes";

    std::cout << "Hello, World!" << std::endl;

    InitLog(module,
             enable,
             level,
             mode,
             files_path,
             rotation_count,
             rotation_size,
             rotation_period,
             compression);
    while(1){
        Debug("lllllhfghsddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd");
    }


    return 0;
}
