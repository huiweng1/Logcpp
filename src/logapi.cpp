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

using namespace LOGCPP_NAMESPACE;
static int ParseLogLevel(int Enable, int szLevel){
    if( 0 == Enable){
        return LOGLEVEL_NONE;
    }else {
        return szLevel;
    }

//    if(strcasecmp(szLevel, "DEBUG") == 0) {
//        return LOGLEVEL_DEBUG;
//    } else if(strcasecmp(szLevel, "INFO") == 0) {
//        return LOGLEVEL_INFO;
//    } else if(strcasecmp(szLevel, "WARN") == 0) {
//        return LOGLEVEL_WARN;
//    } else if(strcasecmp(szLevel, "ERROR") == 0) {
//        return LOGLEVEL_ERROR;
//    } else if(strcasecmp(szLevel, "FATAL") == 0) {
//        return LOGLEVEL_FATAL;
//    } else if(strcasecmp(szLevel, "TRACE") == 0) {
//        return LOGLEVEL_TRACE;
//    }else {
//        return LOGLEVEL_DEBUG;
//    }
}


void logcpp_write(int level,  const char* file, int line, const char* func, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    logcpp_write2(level, file, line, func, fmt, args);
    va_end(args);
}


bool InitLog(const char* module,
              int enable,
              int level,
              int mode,
              const char* files_path,
              int rotation_count,
              int rotation_size,
              int rotation_period,
              int compression){

    if(YES != enable && NO != enable){
       cout << "enable setting error" << endl;
       return false;
    }
    if(level < LOGLEVEL_TRACE || level > LOGLEVEL_FATAL){
        cout << "level setting error" << endl;
        return false;
    }
    if(ALOT_FILE != mode && ALOT_STDOUT != mode) {
        cout << "mode setting error" << endl;
        return false;
    }
    if(daily != rotation_period){
        cout << "rotation_period setting error" << endl;
        return false;

    }

    if(files_path == NULL){
       string path = "/var/log/" + (string)module;
       int len = path.length();
       files_path = new char[len + 1];
       strcpy((char*)files_path, path.c_str());

    }

    if(YES != compression && NO != compression){
        cout << "compression setting error" << endl;
    }
    if(rotation_count < 0){
        cout << "rotation_count setting error" << endl;
        return false;
    }else if(rotation_count == 0){
        rotation_count = 3;
    }
    if(rotation_size < 0){
        cout << "rotation_size setting error" << endl;
        return false;
    }else if(rotation_size == 0){
        rotation_size = 100;
    }

    if(logcpp_init() < 0) {
        return false;
    }

    logcpp_output_t opts[2];
    memset(opts, 0, sizeof(opts));
    int log_level = LOGLEVEL_WARN, cnt = 0;
    log_level = ParseLogLevel(enable, level);

    bool to_console = true;
    if(to_console) {
        strcpy(opts[cnt].module, module);
        opts[cnt].type = ALOT_STDOUT;
        opts[cnt].level = log_level;
        ++cnt;
    }

    if(ALOT_FILE == mode) {
        strcpy(opts[cnt].module, module);
        opts[cnt].type = ALOT_FILE;
        opts[cnt].level = log_level;
        strcpy(opts[cnt].path, files_path);
        opts[cnt].rotation_count = rotation_count;
        opts[cnt].rotation_size = rotation_size;
        opts[cnt].rotation_period = rotation_period;
        opts[cnt].compression = compression;
//        strcpy(opts[cnt].rotation_period, rotation_period);
//        strcpy(opts[cnt].compression, compression);

        ++cnt;
        Directory::MakeDirPath(files_path);
    }

    logcpp_config(opts, cnt);

    Datetime dt = Datetime::GetLocalTime();

    return true;
}



void UnInitLog(){

}



