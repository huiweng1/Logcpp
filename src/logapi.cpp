//
// Created by wenghui on 20-3-31.
//

#include "logapi.h"
#include "logapi.h"
#include <iostream>
#include "log.h"
#include "utils.h"
#include "thread.h"
#include "file.h"
#include "time.h"
#include <stdio.h>

using namespace ASL_NAMESPACE;
static int ParseLogLevel(const char* Enable, const char* szLevel){
    if(strcasecmp(Enable, "NO") ==0){
        return ASL_LOGLEVEL_NONE;
    }

    if(strcasecmp(szLevel, "DEBUG") == 0) {
        return ASL_LOGLEVEL_DEBUG;
    } else if(strcasecmp(szLevel, "INFO") == 0) {
        return ASL_LOGLEVEL_INFO;
    } else if(strcasecmp(szLevel, "WARN") == 0) {
        return ASL_LOGLEVEL_WARN;
    } else if(strcasecmp(szLevel, "ERROR") == 0) {
        return ASL_LOGLEVEL_ERROR;
    } else if(strcasecmp(szLevel, "FATAL") == 0) {
        return ASL_LOGLEVEL_FATAL;
    } else if(strcasecmp(szLevel, "TRACE") == 0) {
        return ASL_LOGLEVEL_TRACE;
    }else {
        return ASL_LOGLEVEL_DEBUG;
    }
}


void asl_log_write(int level,  const char* file, int line, const char* func, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    asl_log_write2(level, file, line, func, fmt, args);
    va_end(args);
}


bool InitLog(char* module,
              char* enable,
              char* level,
              char* mode,
              char* files_path,
              int rotation_count,
              int rotation_size,
              char* rotation_period,
              char* compression){

   if(enable == NULL){
        enable = "yes";

    }
    if(level == NULL){
        level = "ERROR";
    }
    if(mode == NULL) {
        mode = "file";
    }
    if(rotation_period == NULL){
        rotation_period = "daily";

    }

   if(files_path == NULL){
       string path = "/var/log/" + (string)module;
       int len = path.length();
       files_path = new char[len + 1];
       strcpy(files_path, path.c_str());

    }

   if(compression == NULL){
        compression = "yes";

    }
    if(rotation_count < 0){
        return false;
    }else if(rotation_count == 0){
        rotation_count = 3;
    }
    if(rotation_size < 0){
        return false;
    }else if(rotation_size == 0){
        rotation_size = 100;
    }

    if(asl_log_init() < 0) {
        return false;
    }

    asl_log_output_t opts[2];
    memset(opts, 0, sizeof(opts));
    int log_level = ASL_LOGLEVEL_WARN, cnt = 0;
    log_level = ParseLogLevel(enable, level);

    bool to_console = true;
    if(to_console) {
        strcpy(opts[cnt].module, module);
        opts[cnt].type = ALOT_STDOUT;
        opts[cnt].level = log_level;
        ++cnt;
    }

    if(strcasecmp(mode, "file") == 0) {
        strcpy(opts[cnt].module, module);
        opts[cnt].type = ALOT_FILE;
        opts[cnt].level = log_level;
        strcpy(opts[cnt].path, files_path);
        opts[cnt].rotation_count = rotation_count;
        opts[cnt].rotation_size = rotation_size;
        strcpy(opts[cnt].rotation_period, rotation_period);
        strcpy(opts[cnt].compression, compression);

        ++cnt;
        Directory::MakeDirPath(files_path);
    }

    asl_log_config(opts, cnt);

    Datetime dt = Datetime::GetLocalTime();

    return true;
}



bool UnInitLog(){
    return true;

}



