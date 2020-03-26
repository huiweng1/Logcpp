//
// Created by wenghui on 20-3-18.
//



#pragma once

//#include "types.h"
#include "utils.h"


struct LogConfig {
    LogConfig() {
        enable = "yes";
        level = "DEBUG";
        mode = "file";
        files_path = "/var/log";
        rotation_count = 3;
        rotation_size = 100;
        rotation_period = "daily";
        compression = "yes";

    }

    std::string  enable;
    std::string level;
    std::string mode;
    std::string files_path;
    int rotation_count;
    int rotation_size;
    std::string rotation_period;
    std::string compression;
};


struct Config {
    LogConfig log;
};

extern Config g_cfgConfig;

bool LoadConfig(const char* szFilename);


