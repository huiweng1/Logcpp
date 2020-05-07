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

void compLogFiles(char* files_path){
    Datetime dt = Datetime::GetLocalTime();
    while (true) {
        if (dt.GetHour() == 1){
            int nowYear = dt.GetYear();
            int nowMonth = dt.GetMonth();
            int nowDay = dt.GetDay();
            char yestarDayLog[1024] = {0};
            int dayOfMonth[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            vector<string> allFiles;
            allFiles = FileStatus::GetAllFileName(files_path);
            for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++) {
                vector<string> ret = FileStatus::FileNameSplit(*iter, "_");
                vector<string> dataMessages = FileStatus::FileNameSplit(ret[1], "-");
                if (1 != nowDay){
                    if (nowYear == atoi(dataMessages[0].c_str()) && nowMonth == atoi(dataMessages[1].c_str())){
                        vector<string> dayMessages = FileStatus::FileNameSplit(dataMessages[2], ".");
                        if (nowDay - 1 == atoi(dayMessages[0].c_str())){
                            string logFileName = *iter;
                            sprintf(yestarDayLog, "%s/%s", files_path, logFileName.c_str());
                            FileStatus::CompressionFile(yestarDayLog);
                        }
                    }
                }else{
                    //当天为2至12月的第一天时
                    if (1 != nowMonth && nowYear == atoi(dataMessages[0].c_str()) && nowMonth -1 == atoi(dataMessages[1].c_str())){
                        vector<string> dayMessages = FileStatus::FileNameSplit(dataMessages[2], ".");
                        if (dayOfMonth[nowMonth -1] == atoi(dayMessages[0].c_str())){
                            string logFileName = *iter;
                            sprintf(yestarDayLog, "%s/%s", files_path, logFileName.c_str());
                            FileStatus::CompressionFile(yestarDayLog);
                        }
                    }
                    //当天为1月的第一天时
                    if (1 == nowMonth && nowYear - 1 == atoi(dataMessages[0].c_str())){
                        vector<string> dayMessages = FileStatus::FileNameSplit(dataMessages[2], ".");
                        if (31 == atoi(dayMessages[0].c_str())){
                            string logFileName = *iter;
                            sprintf(yestarDayLog, "%s/%s", files_path, logFileName.c_str());
                            FileStatus::CompressionFile(yestarDayLog);
                        }
                    }
                }
            }
        }
        this_thread::sleep_for(chrono::seconds(3600));
    }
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

    // 周期为daily，保留本日的滚动日志文件最多rotation_count个
    if (strcasecmp(rotation_period, "daily") == 0){
        //遍历所有文件,查找同一天的所有日志文件，判断个数是否超过最大值
        int nowYear = dt.GetYear();
        int nowMonth = dt.GetMonth();
        int nowDay = dt.GetDay();
        int logNums = 0;
        vector<string> allFiles;
        allFiles = FileStatus::GetAllFileName(files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++) {
            vector<string> ret = FileStatus::FileNameSplit(*iter, "_");
            vector<string> dataMessages = FileStatus::FileNameSplit(ret[1], "-");
            if (nowYear == atoi(dataMessages[0].c_str()) && nowMonth == atoi(dataMessages[1].c_str())){
                vector<string> dayMessages = FileStatus::FileNameSplit(dataMessages[2], ".");
                if (nowDay == atoi(dayMessages[0].c_str())){
                    logNums += 1;
                }
            }
        }

        char exceedLogFile[1024] = {0};
        if (logNums > rotation_count +1){
            for(int i = logNums; i > rotation_count; i--){
                sprintf(exceedLogFile, "%s/%s_%4.4d-%2.2d-%2.2d.log.%d", files_path, module, dt.GetYear(),
                        dt.GetMonth(), dt.GetDay(), i);
                File::RemoveFile(exceedLogFile);
            }
        }
    }

    //定时每天0点判断是否压缩前一天的日志文件

    if (strcasecmp(compression, "yes") == 0){
        thread first(compLogFiles, files_path);
        first.detach();
    }
    return true;
}



bool UnInitLog(){
    return true;

}



