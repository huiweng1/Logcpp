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

    //todo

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
    if(rotation_count < 0 || rotation_count>5){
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


    // 周期为weekly，保留本周的滚动日志文件最多5个
    int nouTotalLog = rotation_count + 1;
    if (strcasecmp(rotation_period, "weekly") == 0){
        int weekLogNum = 0;
        int acLogNum = 0;
        int dayOfMonth[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int nowDaysOfYear = dt.GetDayOfYear();
        int numWeek = nowDaysOfYear/7 + ((nowDaysOfYear%7 == 0)? 0 : 1);
        vector<string> allFiles;
        allFiles = FileStatus::GetAllFileName(files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
            vector<string>ret = FileStatus::FileNameSplit(*iter, "-");
            int sum = atoi(ret[2].c_str());
            int months = atoi(ret[1].c_str());
            vector<string>retTwo = FileStatus::FileNameSplit(ret[0].c_str(), "_");
            int years = atoi(retTwo[1].c_str());
            for(int i = 0; i < months; i++){
                sum += dayOfMonth[i];
            }

            if ((years % 4 == 0 && years % 100 != 0) || (years % 400 == 0)){
                if(months > 2){
                    sum += 1;
                }
            }

            //确定日志日期对应第几周
            int fileNameToweek = sum/7 + ((sum%7 == 0)? 0: 1);

            if (fileNameToweek == numWeek){
                weekLogNum++;
            }else{
                break;
            }
        }


        if (weekLogNum > nouTotalLog){
            for(int i = nouTotalLog; i < weekLogNum; i++){
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[i].c_str());
                File::RemoveFile(outLogPath);
            }

            for(int j = 0; j < nouTotalLog; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retThree = FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024] = {0};
                sprintf(outLogPath, "%s/%s", files_path, allFiles[j].c_str());

                if (2 == retThree.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(compression, "yes") == 0){
                    if(3 == retThree.size()){
                        //压缩文件
                        FileStatus::CompressionFile(outLogPath);
                    }
                }else{
                    if(4 == retThree.size()){
                        // 解压文件
                        FileStatus::DecompressionFile(outLogPath);
                    }
                }
            }
        }else {
            for(int j = 0; j < weekLogNum; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retFour = FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[j].c_str());

                if (2 == retFour.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(compression, "yes") == 0){
                    if(3 == retFour.size()){
                        // 压缩文件
                        FileStatus::CompressionFile(outLogPath);
                    }
                }else{
                    if(4 == retFour.size()){
                        //解压文件
                        FileStatus::DecompressionFile(outLogPath);
                    }
                }
            }
        }

    }



    // 周期为monthly，获取文件夹下所有日志文件名并从大到小排序, 保留本月的滚动日志文件最多5个
    if (strcasecmp(rotation_period, "monthly") == 0){
        int nowMonth = dt.GetMonth();
        int monthLogNum = 0;
        int acLogNum = 0;
        // string nowMonthStr = to_string(nowMonth);
        vector<string> allFiles;
        allFiles = FileStatus::GetAllFileName(files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
            vector<string>ret = FileStatus::FileNameSplit(*iter, "-");
            if(nowMonth == atoi(ret[1].c_str())){
                monthLogNum++;
            }else{
                break;
            }
        }

        if (monthLogNum > nouTotalLog){
            for(int i = nouTotalLog; i <= monthLogNum; i++){
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[i].c_str());
                File::RemoveFile(outLogPath);
            }

            for(int j = 0; j < nouTotalLog; j++){
                //活动日志文件个数，初始化时同一周的活动日志只保存最新的一个
                vector<string>retTwo = FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[j].c_str());

                if(2 == retTwo.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(compression, "yes") == 0){
                    if(3 == retTwo.size()){
                        // 压缩文件
                        FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retTwo.size()){
                    // 解压文件
                    FileStatus::DecompressionFile(outLogPath);
                }
            }
        }else {
            for(int j = 0; j < monthLogNum; j++){
                //活动日志文件个数，初始化时同一月的活动日志只保存最新的一个
                vector<string>retThree = FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[j].c_str());

                if (2 == retThree.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(compression, "yes") == 0){
                    if(3 == retThree.size()){
                        // 压缩文件
                        FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retThree.size()){
                    // 解压文件
                    FileStatus::DecompressionFile(outLogPath);
                }
            }
        }
    }


    //周期为yearly, 获取文件夹下所有日志文件名并从大到小排序，保留本年的滚动日志文件最多6个,
    if (strcasecmp(rotation_period, "yearly") == 0){
        int nowYear = dt.GetYear();
        int yearLogNum = 0;
        int acLogNum = 0;
        // string nowYearStr = to_string(nowYear);
        vector<string> allFiles;
        allFiles = FileStatus::GetAllFileName(files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
            vector<string>ret = FileStatus::FileNameSplit(*iter, "_");
            vector<string>retTwo = FileStatus::FileNameSplit(ret[1].c_str(), "-");

            if(nowYear == atoi(retTwo[0].c_str())){
                yearLogNum++;
            }else{
                break;
            }
        }

        if (yearLogNum > nouTotalLog){
            for(int i = nouTotalLog; i <= yearLogNum; i++){
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[i].c_str());
                File::RemoveFile(outLogPath);
            }

            for(int j = 0; j < nouTotalLog; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retThree = FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[j].c_str());

                if (2 == retThree.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(compression, "yes") == 0){
                    if(3 == retThree.size()){
                        // 压缩文件
                        FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retThree.size()){
                    // 解压文件
                    FileStatus::DecompressionFile(outLogPath);
                }
            }
        }else {
            for(int j = 0; j < yearLogNum; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retFour = FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", files_path, allFiles[j].c_str());

                if (2 == retFour.size()){
                    acLogNum++;
                    if(acLogNum > 1){
                        File::RemoveFile(outLogPath);
                    }
                }


                if (strcasecmp(compression, "yes") == 0){
                    if(3 == retFour.size()){
                        FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retFour.size()){
                    FileStatus::DecompressionFile(outLogPath);
                }
            }
        }
    }

    return true;
}

bool UnInitLog(){
    return true;

}



