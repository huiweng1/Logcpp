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
    int rotation_count = 4;
    int rotation_size =  10;
    int rotation_period =  daily;
    int compression = 1;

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
        Trace("vvvvvv");
        Info("sdsd");
        Debug("lllllhfghsdddddd");


    return 0;
}
