//
// Created by wenghui on 20-3-18.
//


#include "log.h"
#include "utils.h"
#include "thread.h"
#include "time.h"
#include <fstream>
#include <cstring>

//todo
#include <iostream>
#include "file.h"

using namespace std;


namespace ASL_NAMESPACE {
    static int g_output_num = 0;
    static asl_log_output_t g_outputs[ASL_LOG_MAX_OUTPUT_NUM];
    static int g_module_min_level = 0;
    static Mutex g_loggers_lock;

    static const char* g_szLogLevelStrings[] = {
            "all",
            "debug",
            "info",
            "notify",
            "warning",
            "error",
            "none"
    };


    /**
     * @brief 标准输出
     */
    static void _asl_log_std_output(asl_log_output_t* output, int level, const char* log);

    /**
     * @brief 文件输出
     */
    static void _asl_log_file_output(asl_log_output_t* output, int level, const char* log);

    /**
     * @brief 自定义输出
     */
    static void _asl_log_custom_output(asl_log_output_t* output, int level, const char* log);


    int asl_log_init() {
        g_output_num = 0;
        memset(g_outputs, 0, sizeof(g_outputs));
        g_module_min_level = 0;

        asl_log_output_t opt;
        memset(&opt, 0, sizeof(opt));
        opt.type = ALOT_STDOUT;
        opt.level = ASL_LOGLEVEL_TRACE;
        asl_log_config(&opt, 1);

        return 0;
    }

    void asl_log_release() {
    }

    void asl_log_config(const asl_log_output_t* outputs, int output_num) {
        AutoLocker<Mutex> lock(g_loggers_lock);

        g_output_num = ASL_MIN(output_num, ASL_LOG_MAX_OUTPUT_NUM);
        memcpy(g_outputs, outputs, g_output_num * sizeof(asl_log_output_t));

        g_module_min_level = ASL_LOGLEVEL_NONE;
        for(int i = 0; i < g_output_num; ++i) {
            if(g_outputs[i].level < g_module_min_level) {
                g_module_min_level = g_outputs[i].level;
            }
        }
    }

    void asl_log_write(int level,  const char* file, int line, const char* func, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        asl_log_write2(level, file, line, func, fmt, args);
        va_end(args);
    }

    void asl_log_write2(int level, const char* file, int line, const char* func, const char* fmt, va_list args) {
        const char* p1, *p2, *p;
        int tid, pid;

        if(level < g_module_min_level) {
            return;
        }

        p1 = strrchr(file, '/') + 1;
        p2 = strrchr(file, '\\') + 1;
        p = ASL_MAX(p1, p2);
        p = ASL_MAX(p, file);

        tid = gettid();
        pid = getpid();

        do {
            char acBuffer[ASL_LOG_MAX_LENGTH];
            Datetime dt = Datetime::GetLocalTime();
            int len, i;

            /* 格式化日志 */
            snprintf(acBuffer, ASL_LOG_MAX_LENGTH - 4, "%4.4d-%2.2d-%2.2d %2.2d:%2.2d:%2.2d %s: %s(%d:%d) %s:%d %s: ",
                     dt.GetYear(), dt.GetMonth(), dt.GetDay(), dt.GetHour(), dt.GetMinute(), dt.GetSecond(),
                     g_szLogLevelStrings[level], g_outputs[0].module, pid, tid, p, line, func);
            len = (int)strlen(acBuffer);
            vsnprintf(acBuffer + len, ASL_LOG_MAX_LENGTH - 4 - len, fmt, args);
            len = (int)strlen(acBuffer);
            strcpy(acBuffer + len, "\n");
            len = (int)strlen(acBuffer);

            g_loggers_lock.Lock();
            for(i = 0; i < g_output_num; ++i) {
                int level_cfg = g_outputs[i].level;
                if(level < level_cfg) {
                    continue;
                }

                switch(g_outputs[i].type) {
                    case ALOT_STDOUT:
                        _asl_log_std_output(&g_outputs[i], level, acBuffer);
                        break;
                    case ALOT_FILE:
                        _asl_log_file_output(&g_outputs[i], level, acBuffer);
                        break;
                    case ALOT_CUSTOM:
                        _asl_log_custom_output(&g_outputs[i], level, acBuffer);
                        break;
                    default:
                        break;
                }
            }
            g_loggers_lock.Unlock();
        } while(false);
    }


    static void _asl_log_std_output(asl_log_output_t* output, int level, const char* log) {
        printf("%s", log);
    }

    static void _asl_log_file_output(asl_log_output_t* output, int level, const char* log) {

        char acPath[1024];
        char logFileOne[1024];
        char logFileTwo[1024];
        char logFileThree[1024];
        char logFileFour[1024];
        char logFileFive[1024];
        Datetime dt = Datetime::GetLocalTime();

        if (strcasecmp(output->rotation_period, "daily") == 0) {

            sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                    dt.GetDay());
            sprintf(logFileOne, "%s/%s_%4.4d-%2.2d-%2.2d.log.%d", output->path, output->module, dt.GetYear(),
                    dt.GetMonth(), dt.GetDay(), 1);
            sprintf(logFileTwo, "%s/%s_%4.4d-%2.2d-%2.2d.log.%d", output->path, output->module, dt.GetYear(),
                    dt.GetMonth(), dt.GetDay(), 2);
            sprintf(logFileThree, "%s/%s_%4.4d-%2.2d-%2.2d.log.%d", output->path, output->module, dt.GetYear(),
                    dt.GetMonth(), dt.GetDay(), 3);
            sprintf(logFileFour, "%s/%s_%4.4d-%2.2d-%2.2d.log.%d", output->path, output->module, dt.GetYear(),
                    dt.GetMonth(), dt.GetDay(), 4);
            sprintf(logFileFive, "%s/%s_%4.4d-%2.2d-%2.2d.log.%d", output->path, output->module, dt.GetYear(),
                    dt.GetMonth(), dt.GetDay(), 5);

            //todo 滚动日志文件
            bool fileStatus = File::Access(acPath);
            if (fileStatus) {
                size_t fileSizeByte = FileStatus::GetFileSize(acPath);
                size_t fileSizeMB = fileSizeByte / (1024 * 1024);

                if (fileSizeMB < output->rotation_size) {
                    std::ofstream fout(acPath, std::ofstream::app | std::ofstream::binary);
                    if (!fout) {
                        return;
                    }
                    fout.write(log, strlen(log));
                    fout.close();
                } else {
                    //日志文件4存在
                    bool fileStatusFour = File::Access(logFileFour);
                    bool fileStatusThree = File::Access(logFileThree);
                    bool fileStatusTwo = File::Access(logFileTwo);
                    bool fileStatusOne = File::Access(logFileOne);
                    bool fileAcPath = File::Access(acPath);

//                    switch(output->rotation_count){
//                        case 5: if (fileStatusFour) {
//                                FileStatus::CopyFile(logFileFive, logFileFour);
//                                FileStatus::CopyFile(logFileFour, logFileThree);
//                                FileStatus::CopyFile(logFileThree, logFileTwo);
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            } else if (fileStatusThree) {
//                                FileStatus::CopyFile(logFileFour, logFileThree);
//                                FileStatus::CopyFile(logFileThree, logFileTwo);
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            } else if (fileStatusTwo) {
//                                FileStatus::CopyFile(logFileThree, logFileTwo);
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            } else if (fileStatusOne) {
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }else {
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }
//                            break;
//
//                        case 4: if (fileStatusThree) {
//                                FileStatus::CopyFile(logFileFour, logFileThree);
//                                FileStatus::CopyFile(logFileThree, logFileTwo);
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            } else if (fileStatusTwo) {
//                                FileStatus::CopyFile(logFileThree, logFileTwo);
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            } else if (fileStatusOne) {
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }else {
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }
//                            break;
//
//                        case 3: if (fileStatusTwo) {
//                                FileStatus::CopyFile(logFileThree, logFileTwo);
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            } else if (fileStatusOne) {
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }else {
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }
//                            break;
//
//                        case 2: if (fileStatusOne) {
//                                FileStatus::CopyFile(logFileTwo, logFileOne);
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }else {
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }
//                            break;
//                        case 1: if (fileAcPath) {
//                                FileStatus::CopyFile(logFileOne, acPath);
//                            }
//                            break;
//                    }

                    switch(output->rotation_count){
                        case 5:
                            if (fileStatusFour) {
                                FileStatus::CopyFile(logFileFive, logFileFour);
                            }
                        case 4:
                            if (fileStatusThree) {
                                FileStatus::CopyFile(logFileFour, logFileThree);
                            }
                        case 3: if (fileStatusTwo) {
                                FileStatus::CopyFile(logFileThree, logFileTwo);
                            }
                        case 2:if (fileStatusOne) {
                                FileStatus::CopyFile(logFileTwo, logFileOne);
                            }
                        case 1:
                                FileStatus::CopyFile(logFileOne, acPath);
                    }

                    File::RemoveFile(acPath);
                    sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                            dt.GetDay());
                    std::ofstream fout(acPath, std::ofstream::app | std::ofstream::binary);
                    if (!fout) {
                        return;
                    }
                    fout.write(log, strlen(log));
                    fout.close();
                }
            } else {
                std::ofstream fout(acPath, std::ofstream::app | std::ofstream::binary);
                if (!fout) {
                    return;
                }
                fout.write(log, strlen(log));
                fout.close();
            }
        }


        if (strcasecmp(output->rotation_period, "weekly") == 0) {
            int weekLogNum = 0; //当前周日志文件个数
            int dayOfMonth[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            int nowDaysOfYear = dt.GetDayOfYear();  //今天为一年的第几天
            int numWeek = nowDaysOfYear/7 + ((nowDaysOfYear%7 == 0)? 0 : 1); //今天是第几周
            vector<string> allFiles;
            allFiles = asl::FileStatus::GetAllFileName(output->path);
            for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++) {
                vector<string> ret = asl::FileStatus::FileNameSplit(*iter, "-");
                int sum = atoi(ret[2].c_str());
                int months = atoi(ret[1].c_str());
                vector<string> retTwo = asl::FileStatus::FileNameSplit(ret[0].c_str(), "_");
                vector<string> retThree = asl::FileStatus::FileNameSplit(ret[0].c_str(), ".");

                int years = atoi(retTwo[1].c_str());
                for (int i = 0; i < months; i++) {
                    sum += dayOfMonth[i];
                }

                if ((years % 4 == 0 && years % 100 != 0) || (years % 400 == 0)) {
                    if (months > 2) {
                        sum += 1;
                    }
                }

                //确定日志日期对应第几周
                int fileNameToweek = sum / 7 + ((sum % 7 == 0) ? 0 : 1);

                if (fileNameToweek == numWeek) {
                    weekLogNum++;
                } else {
                    break;
                }
            }

            if(weekLogNum > 0) {

                //todo 重新排序，保证该周文件从最新到最老排序
                int numBreakLog[5] = {0}; //记录不是同一天的日志排序时的分割点
                int num = 0; //分割点个数
                vector<string> sortFile;

                for(int i = 1; i < weekLogNum; i ++){
                    vector<string> retThree = asl::FileStatus::FileNameSplit(allFiles[i-1].c_str(), ".");
                    vector<string> retFour = asl::FileStatus::FileNameSplit(allFiles[i].c_str(), ".");
                    if(strcasecmp(retThree[0].c_str(), retFour[0].c_str()) != 0){
                        numBreakLog[num] = i;
                        num++;
                    }
                }


                switch(num) {
                    case 0:
                        for(int j = 0; j < weekLogNum; j++) {
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 1:
                        for(int j = numBreakLog[0]; j < weekLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 2 :
                        for(int j = numBreakLog[1]; j < weekLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;

                    case 3 :
                        for(int j = numBreakLog[2]; j < weekLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 4 :
                        for(int j = numBreakLog[3]; j < weekLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[2]; j < numBreakLog[3]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 5 :
                        for(int j = 5; j >=0; j--){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                }


                sprintf(acPath, "%s/%s", output->path, sortFile[weekLogNum-1].c_str());
                size_t fileSizeByte = FileStatus::GetFileSize(acPath);
                size_t fileSizeMB = fileSizeByte / (1024 * 1024);

                if (fileSizeMB >= output->rotation_size) {

                    char logOneSour[1024];
                    char logTwoSour[1024];
                    char logThreeSour[1024];
                    char logFourSour[1024];
                    char logFiveSour[1024];

                    switch (output->rotation_count){
                        case 5:
                            if (6 == weekLogNum) {

                                char filePath[1024];
                                sprintf(filePath, "%s/%s", output->path, sortFile[0].c_str());
                                File::RemoveFile(filePath);

                                sprintf(logFiveSour, "%s/%s", output->path, sortFile[1].c_str());
                                sprintf(logFileFive, "%s/%s", output->path, sortFile[1].c_str());
                                int lenFive = (int) strlen(logFileFive);
                                logFileFive[lenFive - 1] = '5';
                                FileStatus::CopyFile(logFileFive, logFiveSour);


                                sprintf(logFourSour, "%s/%s", output->path, sortFile[2].c_str());
                                sprintf(logFileFour, "%s/%s", output->path, sortFile[2].c_str());
                                int lenFour = (int) strlen(logFileFour);
                                logFileFour[lenFour - 1] = '4';
                                FileStatus::CopyFile(logFileFour, logFourSour);


                                sprintf(logThreeSour, "%s/%s", output->path, sortFile[3].c_str());
                                sprintf(logFileThree, "%s/%s", output->path, sortFile[3].c_str());
                                int lenThree = (int) strlen(logFileThree);
                                logFileThree[lenThree - 1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path, sortFile[4].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path, sortFile[4].c_str());
                                int lenTwo = (int) strlen(logFileTwo);
                                logFileTwo[lenTwo - 1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path, sortFile[5].c_str());
                                sprintf(logFileOne, "%s/%s", output->path, sortFile[5].c_str());
                                int lenOne = (int) strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 4:
                            if (5 == weekLogNum) {
                                sprintf(logFiveSour, "%s/%s", output->path, sortFile[0].c_str());
                                sprintf(logFileFive, "%s/%s", output->path, sortFile[0].c_str());

                                if(4 != output->rotation_count){

                                    int lenFive = (int) strlen(logFileFive);
                                    logFileFive[lenFive - 1] = '5';
                                    FileStatus::CopyFile(logFileFive, logFiveSour);
                                }else{
                                    File::RemoveFile(logFiveSour);
                                }

                                sprintf(logFourSour, "%s/%s", output->path, sortFile[1].c_str());
                                sprintf(logFileFour, "%s/%s", output->path, sortFile[1].c_str());
                                int lenFour = (int) strlen(logFileFour);
                                logFileFour[lenFour - 1] = '4';
                                FileStatus::CopyFile(logFileFour, logFourSour);

                                sprintf(logThreeSour, "%s/%s", output->path, sortFile[2].c_str());
                                sprintf(logFileThree, "%s/%s", output->path, sortFile[2].c_str());
                                int lenThree = (int) strlen(logFileThree);
                                logFileThree[lenThree - 1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path, sortFile[3].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path, sortFile[3].c_str());
                                int lenTwo = (int) strlen(logFileTwo);
                                logFileTwo[lenTwo - 1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path, sortFile[4].c_str());
                                sprintf(logFileOne, "%s/%s", output->path, sortFile[4].c_str());
                                int lenOne = (int) strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }
                        case 3:
                            if (4 == weekLogNum) {

                                sprintf(logFourSour, "%s/%s", output->path, sortFile[0].c_str());
                                sprintf(logFileFour, "%s/%s", output->path, sortFile[0].c_str());

                                if(3 != output->rotation_count){
                                    int lenFive = (int) strlen(logFileFour);
                                    logFileFour[lenFive - 1] = '4';
                                    FileStatus::CopyFile(logFileFour, logFourSour);

                                }else {
                                    File::RemoveFile(logFourSour);
                                }


                                sprintf(logThreeSour, "%s/%s", output->path, sortFile[1].c_str());
                                sprintf(logFileThree, "%s/%s", output->path, sortFile[1].c_str());
                                int lenFour = (int) strlen(logFileThree);
                                logFileThree[lenFour - 1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path, sortFile[2].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path, sortFile[2].c_str());
                                int lenThree = (int) strlen(logFileTwo);
                                logFileTwo[lenThree - 1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path, sortFile[3].c_str());
                                sprintf(logFileOne, "%s/%s", output->path, sortFile[3].c_str());
                                int lenTwo = (int) strlen(logFileOne);
                                logFileOne[lenTwo] = '.';
                                logFileOne[lenTwo +1] = '1';
                                logFileOne[lenTwo +2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 2:
                            if (3 == weekLogNum) {

                                sprintf(logThreeSour, "%s/%s", output->path, sortFile[0].c_str());
                                sprintf(logFileThree, "%s/%s", output->path, sortFile[0].c_str());
                                if(2 != output->rotation_count){
                                    int lenFive = (int) strlen(logFileThree);
                                    logFileThree[lenFive - 1] = '3';
                                    FileStatus::CopyFile(logFileThree, logThreeSour);
                                }else {
                                    File::RemoveFile(logThreeSour);
                                }


                                sprintf(logTwoSour, "%s/%s", output->path, sortFile[1].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path, sortFile[1].c_str());
                                int lenFour = (int) strlen(logFileTwo);
                                logFileTwo[lenFour - 1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path, sortFile[2].c_str());
                                sprintf(logFileOne, "%s/%s", output->path, sortFile[2].c_str());
                                int lenThree = (int) strlen(logFileOne);
                                logFileOne[lenThree] = '.';
                                logFileOne[lenThree + 1] = '1';
                                logFileOne[lenThree + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 1:
                            if (2 == weekLogNum) {

                                sprintf(logTwoSour, "%s/%s", output->path, sortFile[0].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path, sortFile[0].c_str());
                                if(1 != output->rotation_count){
                                    int lenFive = (int) strlen(logFileTwo);
                                    logFileTwo[lenFive - 1] = '2';
                                    FileStatus::CopyFile(logFileTwo, logTwoSour);

                                }else {
                                    File::RemoveFile(logTwoSour);
                                }


                                sprintf(logOneSour, "%s/%s", output->path, sortFile[1].c_str());
                                sprintf(logFileOne, "%s/%s", output->path, sortFile[1].c_str());
                                int lenFour = (int) strlen(logFileTwo);
                                logFileOne[lenFour] = '.';
                                logFileOne[lenFour + 1] = '1';
                                logFileOne[lenFour + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }
                        case 0:
                            if (1 == weekLogNum) {
                                sprintf(logOneSour, "%s/%s", output->path, sortFile[0].c_str());
                                sprintf(logFileOne, "%s/%s", output->path, sortFile[0].c_str());
                                int lenOne = (int) strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne +1] = '1';
                                logFileOne[lenOne +2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }


                    }


                    File::RemoveFile(logOneSour);

                    sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(),
                            dt.GetMonth(),
                            dt.GetDay());
                }

            }else{
                sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                        dt.GetDay());
            }

            std::ofstream fout(acPath, std::ofstream::app | std::ofstream::binary);
            if (!fout) {
                return;
            }
            fout.write(log, strlen(log));
            fout.close();
        }



        if (strcasecmp(output->rotation_period, "monthly") == 0) {

            int nowMonth = dt.GetMonth();
            int monthLogNum = 0;
            //string nowMonthStr = to_string(nowMonth);
            vector<string> allFiles;
            allFiles = asl::FileStatus::GetAllFileName(output->path);
            for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
                vector<string>ret = asl::FileStatus::FileNameSplit(*iter, "-");
                if(nowMonth == atoi(ret[1].c_str())){
                    monthLogNum++;
                }else{
                    break;
                }
            }

            if(monthLogNum > 0) {

                //todo 重新排序，保证该周文件从最新到最老排序
                int numBreakLog[5] = {0}; //记录不是同一天的日志排序时的分割点
                int num = 0;
                vector<string> sortFile;

                for(int i = 1; i < monthLogNum; i ++){
                    vector<string> retThree = asl::FileStatus::FileNameSplit(allFiles[i-1].c_str(), ".");
                    vector<string> retFour = asl::FileStatus::FileNameSplit(allFiles[i].c_str(), ".");
                    if(strcasecmp(retThree[0].c_str(), retFour[0].c_str()) != 0){
                        numBreakLog[num] = i;
                        num++;
                    }
                }

                switch(num) {
                    case 0:
                        for(int j = 0; j < monthLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 1:
                        for(int j = numBreakLog[0]; j < monthLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 2:
                        for(int j = numBreakLog[1]; j < monthLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;

                    case 3:
                        for(int j = numBreakLog[2]; j < monthLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 4:
                        for(int j = numBreakLog[3]; j < monthLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[2]; j < numBreakLog[3]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 5:
                        for(int j = 5; j >=0; j--){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                }


                char logOneSour[1024];
                char logTwoSour[1024];
                char logThreeSour[1024];
                char logFourSour[1024];
                char logFiveSour[1024];

                sprintf(acPath, "%s/%s", output->path,  sortFile[monthLogNum - 1].c_str());
                size_t fileSizeByte = FileStatus::GetFileSize(acPath);
                size_t fileSizeMB = fileSizeByte / (1024 * 1024);

                if (fileSizeMB >= output->rotation_size) {

                    switch (output->rotation_count){

                        case 5:
                            if (6 == monthLogNum){
                                char filePath[1024];
                                sprintf(filePath, "%s/%s", output->path,  sortFile[0].c_str());
                                File::RemoveFile(filePath);

                                sprintf(logFiveSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileFive, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFive = (int)strlen(logFileFive);
                                logFileFive[lenFive -1] = '5';
                                FileStatus::CopyFile(logFileFive, logFiveSour);


                                sprintf(logFourSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileFour, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenFour = (int)strlen(logFileFour);
                                logFileFour[lenFour -1] = '4';
                                FileStatus::CopyFile(logFileFour, logFourSour);


                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[3].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[3].c_str());
                                int lenThree = (int)strlen(logFileThree);
                                logFileThree[lenThree -1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[4].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[4].c_str());
                                int lenTwo = (int)strlen(logFileTwo);
                                logFileTwo[lenTwo -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[5].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[5].c_str());
                                int lenOne = (int)strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 4:
                            if(5 == monthLogNum){

                                sprintf(logFiveSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileFive, "%s/%s", output->path,  sortFile[0].c_str());
                                if(4 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileFive);
                                    logFileFive[lenFive -1] = '5';
                                    FileStatus::CopyFile(logFileFive, logFiveSour);
                                }else{
                                    File::RemoveFile(logFiveSour);
                                }


                                sprintf(logFourSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileFour, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileFour);
                                logFileFour[lenFour -1] = '4';
                                FileStatus::CopyFile(logFileFour, logFourSour);

                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenThree = (int)strlen(logFileThree);
                                logFileThree[lenThree -1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[3].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[3].c_str());
                                int lenTwo = (int)strlen(logFileTwo);
                                logFileTwo[lenTwo -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[4].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[4].c_str());
                                int lenOne = (int)strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }
                        case 3:
                            if(4 == monthLogNum){

                                sprintf(logFourSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileFour, "%s/%s", output->path,  sortFile[0].c_str());

                                if(3 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileFour);
                                    logFileFour[lenFive -1] = '4';
                                    FileStatus::CopyFile(logFileFour, logFourSour);
                                }else{
                                    File::RemoveFile(logFourSour);
                                }

                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileThree);
                                logFileThree[lenFour -1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenThree = (int)strlen(logFileTwo);
                                logFileTwo[lenThree -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[3].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[3].c_str());
                                int lenTwo = (int)strlen(logFileOne);
                                logFileOne[lenTwo] = '.';
                                logFileOne[lenTwo + 1] = '1';
                                logFileOne[lenTwo + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 2:
                            if(3 == monthLogNum){

                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[0].c_str());
                                if(2 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileThree);
                                    logFileThree[lenFive -1] = '3';
                                    FileStatus::CopyFile(logFileThree, logThreeSour);
                                }else{
                                    File::RemoveFile(logThreeSour);
                                }


                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileTwo);
                                logFileTwo[lenFour -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenThree = (int)strlen(logFileOne);
                                logFileOne[lenThree] = '.';
                                logFileOne[lenThree + 1] = '1';
                                logFileOne[lenThree + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 1:
                            if(2 == monthLogNum){
                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[0].c_str());

                                if(1 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileTwo);
                                    logFileTwo[lenFive -1] = '2';
                                    FileStatus::CopyFile(logFileTwo, logTwoSour);
                                }else{
                                    File::RemoveFile(logTwoSour);
                                }


                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileTwo);
                                logFileOne[lenFour] = '.';
                                logFileOne[lenFour + 1] = '1';
                                logFileOne[lenFour + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }
                        case 0:
                            if(1 == monthLogNum){
                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[0].c_str());
                                int lenOne = (int)strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }

                    }

                    File::RemoveFile(logOneSour);
                    sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                            dt.GetDay());
                }
            }else{
                sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                        dt.GetDay());
            }

            std::ofstream fout(acPath, std::ofstream::app | std::ofstream::binary);
            if (!fout) {
                return;
            }
            fout.write(log, strlen(log));
            fout.close();
        }


        if (strcasecmp(output->rotation_period, "yearly") == 0) {

            int nowYear =  dt.GetYear();
            //todo 遍历同一年log文件个数，大于0则取log结尾的文件判断大小
            int yearLogNum = 0;
            //string nowYearStr = to_string(nowYear);
            vector<string> allFiles;
            allFiles = asl::FileStatus::GetAllFileName(output->path);
            for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
                vector<string>ret = asl::FileStatus::FileNameSplit(*iter, "_");
                vector<string>retTwo = asl::FileStatus::FileNameSplit(ret[1].c_str(), "-");
                if(nowYear == atoi(retTwo[0].c_str())){
                    yearLogNum++;
                }else{
                    break;
                }
            }

            if(yearLogNum > 0 ){

                //todo 重新排序，保证该周文件从最新到最老排序
                int numBreakLog[5] = {0}; //记录不是同一天的日志排序时的分割点
                int num = 0;
                vector<string> sortFile;

                for(int i = 1; i < yearLogNum; i ++){
                    vector<string> retThree = asl::FileStatus::FileNameSplit(allFiles[i-1].c_str(), ".");
                    vector<string> retFour = asl::FileStatus::FileNameSplit(allFiles[i].c_str(), ".");
                    if(strcasecmp(retThree[0].c_str(), retFour[0].c_str()) != 0){
                        numBreakLog[num] = i;
                        num++;
                    }
                }

                switch (num) {
                    case 0:
                        for(int j = 0; j < yearLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 1:
                        for(int j = numBreakLog[0]; j < yearLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                    case 2:
                        for(int j = numBreakLog[1]; j < yearLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;

                    case 3:
                        for(int j = numBreakLog[2]; j < yearLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;

                    case 4:
                        for(int j = numBreakLog[3]; j < yearLogNum; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[2]; j < numBreakLog[3]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        for(int j = 0; j < numBreakLog[0]; j++){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;

                    case 5:
                        for(int j = 5; j >=0; j--){
                            sortFile.push_back(allFiles[j]);
                        }
                        break;
                }

//                if(0 == num) {
//                    for(int j = 0; j < yearLogNum; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                }else if(1 == num) {
//                    for(int j = numBreakLog[0]; j < yearLogNum; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = 0; j < numBreakLog[0]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                }else if(2 == num) {
//                    for(int j = numBreakLog[1]; j < yearLogNum; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = 0; j < numBreakLog[0]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//
//                }else if(3 == num) {
//                    for(int j = numBreakLog[2]; j < yearLogNum; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = 0; j < numBreakLog[0]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                }else if(4 == num) {
//                    for(int j = numBreakLog[3]; j < yearLogNum; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = numBreakLog[2]; j < numBreakLog[3]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = numBreakLog[1]; j < numBreakLog[2]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = numBreakLog[0]; j < numBreakLog[1]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                    for(int j = 0; j < numBreakLog[0]; j++){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                }else if(5 == num) {
//                    for(int j = 5; j >=0; j--){
//                        sortFile.push_back(allFiles[j]);
//                    }
//                }

                char logOneSour[1024];
                char logTwoSour[1024];
                char logThreeSour[1024];
                char logFourSour[1024];
                char logFiveSour[1024];

                sprintf(acPath, "%s/%s", output->path,  sortFile[yearLogNum - 1].c_str());
                size_t fileSizeByte = FileStatus::GetFileSize(acPath);
                size_t fileSizeMB = fileSizeByte / (1024 * 1024);

                if (fileSizeMB >= output->rotation_size) {
                    switch(output->rotation_count){
                        case 5:
                        if (6 == yearLogNum){
                            char filePath[1024];
                            sprintf(filePath, "%s/%s", output->path,  sortFile[0].c_str());
                            File::RemoveFile(filePath);

                            sprintf(logFiveSour, "%s/%s", output->path,  sortFile[1].c_str());
                            sprintf(logFileFive, "%s/%s", output->path,  sortFile[1].c_str());
                            int lenFive = (int)strlen(logFileFive);
                            logFileFive[lenFive -1] = '5';
                            FileStatus::CopyFile(logFileFive, logFiveSour);


                            sprintf(logFourSour, "%s/%s", output->path,  sortFile[2].c_str());
                            sprintf(logFileFour, "%s/%s", output->path,  sortFile[2].c_str());
                            int lenFour = (int)strlen(logFileFour);
                            logFileFour[lenFour -1] = '4';
                            FileStatus::CopyFile(logFileFour, logFourSour);


                            sprintf(logThreeSour, "%s/%s", output->path,  sortFile[3].c_str());
                            sprintf(logFileThree, "%s/%s", output->path,  sortFile[3].c_str());
                            int lenThree = (int)strlen(logFileThree);
                            logFileThree[lenThree -1] = '3';
                            FileStatus::CopyFile(logFileThree, logThreeSour);

                            sprintf(logTwoSour, "%s/%s", output->path,  sortFile[4].c_str());
                            sprintf(logFileTwo, "%s/%s", output->path,  sortFile[4].c_str());
                            int lenTwo = (int)strlen(logFileTwo);
                            logFileTwo[lenTwo -1] = '2';
                            FileStatus::CopyFile(logFileTwo, logTwoSour);

                            sprintf(logOneSour, "%s/%s", output->path,  sortFile[5].c_str());
                            sprintf(logFileOne, "%s/%s", output->path,  sortFile[5].c_str());
                            int lenOne = (int)strlen(logFileOne);
                            logFileOne[lenOne] = '.';
                            logFileOne[lenOne + 1] = '1';
                            logFileOne[lenOne + 2] = '\0';
                            FileStatus::CopyFile(logFileOne, logOneSour);

                        }
                        case 4:
                            if(5 == yearLogNum){

                                sprintf(logFiveSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileFive, "%s/%s", output->path,  sortFile[0].c_str());
                                if(4 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileFive);
                                    logFileFive[lenFive -1] = '5';
                                    FileStatus::CopyFile(logFileFive, logFiveSour);
                                }else {
                                    File::RemoveFile(logFiveSour);
                                }


                                sprintf(logFourSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileFour, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileFour);
                                logFileFour[lenFour -1] = '4';
                                FileStatus::CopyFile(logFileFour, logFourSour);

                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenThree = (int)strlen(logFileThree);
                                logFileThree[lenThree -1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[3].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[3].c_str());
                                int lenTwo = (int)strlen(logFileTwo);
                                logFileTwo[lenTwo -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[4].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[4].c_str());
                                int lenOne = (int)strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }
                        case 3:
                            if(4 == yearLogNum){

                                sprintf(logFourSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileFour, "%s/%s", output->path,  sortFile[0].c_str());
                                if(3 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileFour);
                                    logFileFour[lenFive -1] = '4';
                                    FileStatus::CopyFile(logFileFour, logFourSour);
                                }else {
                                    File::RemoveFile(logFourSour);
                                }


                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileThree);
                                logFileThree[lenFour -1] = '3';
                                FileStatus::CopyFile(logFileThree, logThreeSour);

                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenThree = (int)strlen(logFileTwo);
                                logFileTwo[lenThree -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[3].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[3].c_str());
                                int lenTwo = (int)strlen(logFileOne);
                                logFileOne[lenTwo] = '.';
                                logFileOne[lenTwo + 1] = '1';
                                logFileOne[lenTwo + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 2:
                            if(3 == yearLogNum){

                                sprintf(logThreeSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileThree, "%s/%s", output->path,  sortFile[0].c_str());
                                if(2 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileThree);
                                    logFileThree[lenFive -1] = '3';
                                    FileStatus::CopyFile(logFileThree, logThreeSour);
                                }else {
                                    File::RemoveFile(logThreeSour);
                                }

                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileTwo);
                                logFileTwo[lenFour -1] = '2';
                                FileStatus::CopyFile(logFileTwo, logTwoSour);

                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[2].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[2].c_str());
                                int lenThree = (int)strlen(logFileOne);
                                logFileOne[lenThree] = '.';
                                logFileOne[lenThree + 1] = '1';
                                logFileOne[lenThree + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);

                            }
                        case 1:
                            if(2 == yearLogNum){
                                sprintf(logTwoSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileTwo, "%s/%s", output->path,  sortFile[0].c_str());
                                if(2 != output->rotation_count){
                                    int lenFive = (int)strlen(logFileTwo);
                                    logFileTwo[lenFive -1] = '2';
                                    FileStatus::CopyFile(logFileTwo, logTwoSour);
                                }else {
                                    File::RemoveFile(logTwoSour);
                                }


                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[1].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[1].c_str());
                                int lenFour = (int)strlen(logFileTwo);
                                logFileOne[lenFour] = '.';
                                logFileOne[lenFour + 1] = '1';
                                logFileOne[lenFour + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }
                        case 0:
                            if(1 == yearLogNum){
                                sprintf(logOneSour, "%s/%s", output->path,  sortFile[0].c_str());
                                sprintf(logFileOne, "%s/%s", output->path,  sortFile[0].c_str());
                                int lenOne = (int)strlen(logFileOne);
                                logFileOne[lenOne] = '.';
                                logFileOne[lenOne + 1] = '1';
                                logFileOne[lenOne + 2] = '\0';
                                FileStatus::CopyFile(logFileOne, logOneSour);
                            }

                    }
//                    if (6 == yearLogNum){
//                        char filePath[1024];
//                        sprintf(filePath, "%s/%s", output->path,  sortFile[0].c_str());
//                        File::RemoveFile(filePath);
//
//                        sprintf(logFiveSour, "%s/%s", output->path,  sortFile[1].c_str());
//                        sprintf(logFileFive, "%s/%s", output->path,  sortFile[1].c_str());
//                        int lenFive = (int)strlen(logFileFive);
//                        logFileFive[lenFive -1] = '5';
//                        FileStatus::CopyFile(logFileFive, logFiveSour);
//
//
//                        sprintf(logFourSour, "%s/%s", output->path,  sortFile[2].c_str());
//                        sprintf(logFileFour, "%s/%s", output->path,  sortFile[2].c_str());
//                        int lenFour = (int)strlen(logFileFour);
//                        logFileFour[lenFour -1] = '4';
//                        FileStatus::CopyFile(logFileFour, logFourSour);
//
//
//                        sprintf(logThreeSour, "%s/%s", output->path,  sortFile[3].c_str());
//                        sprintf(logFileThree, "%s/%s", output->path,  sortFile[3].c_str());
//                        int lenThree = (int)strlen(logFileThree);
//                        logFileThree[lenThree -1] = '3';
//                        FileStatus::CopyFile(logFileThree, logThreeSour);
//
//                        sprintf(logTwoSour, "%s/%s", output->path,  sortFile[4].c_str());
//                        sprintf(logFileTwo, "%s/%s", output->path,  sortFile[4].c_str());
//                        int lenTwo = (int)strlen(logFileTwo);
//                        logFileTwo[lenTwo -1] = '2';
//                        FileStatus::CopyFile(logFileTwo, logTwoSour);
//
//                        sprintf(logOneSour, "%s/%s", output->path,  sortFile[5].c_str());
//                        sprintf(logFileOne, "%s/%s", output->path,  sortFile[5].c_str());
//                        int lenOne = (int)strlen(logFileOne);
//                        logFileOne[lenOne] = '.';
//                        logFileOne[lenOne + 1] = '1';
//                        logFileOne[lenOne + 2] = '\0';
//                        FileStatus::CopyFile(logFileOne, logOneSour);
//
//                    }else if(5 == yearLogNum){
//
//                        sprintf(logFiveSour, "%s/%s", output->path,  sortFile[0].c_str());
//                        sprintf(logFileFive, "%s/%s", output->path,  sortFile[0].c_str());
//                        int lenFive = (int)strlen(logFileFive);
//                        logFileFive[lenFive -1] = '5';
//                        FileStatus::CopyFile(logFileFive, logFiveSour);
//
//                        sprintf(logFourSour, "%s/%s", output->path,  sortFile[1].c_str());
//                        sprintf(logFileFour, "%s/%s", output->path,  sortFile[1].c_str());
//                        int lenFour = (int)strlen(logFileFour);
//                        logFileFour[lenFour -1] = '4';
//                        FileStatus::CopyFile(logFileFour, logFourSour);
//
//                        sprintf(logThreeSour, "%s/%s", output->path,  sortFile[2].c_str());
//                        sprintf(logFileThree, "%s/%s", output->path,  sortFile[2].c_str());
//                        int lenThree = (int)strlen(logFileThree);
//                        logFileThree[lenThree -1] = '3';
//                        FileStatus::CopyFile(logFileThree, logThreeSour);
//
//                        sprintf(logTwoSour, "%s/%s", output->path,  sortFile[3].c_str());
//                        sprintf(logFileTwo, "%s/%s", output->path,  sortFile[3].c_str());
//                        int lenTwo = (int)strlen(logFileTwo);
//                        logFileTwo[lenTwo -1] = '2';
//                        FileStatus::CopyFile(logFileTwo, logTwoSour);
//
//                        sprintf(logOneSour, "%s/%s", output->path,  sortFile[4].c_str());
//                        sprintf(logFileOne, "%s/%s", output->path,  sortFile[4].c_str());
//                        int lenOne = (int)strlen(logFileOne);
//                        logFileOne[lenOne] = '.';
//                        logFileOne[lenOne + 1] = '1';
//                        logFileOne[lenOne + 2] = '\0';
//                        FileStatus::CopyFile(logFileOne, logOneSour);
//                    }else if(4 == yearLogNum){
//
//                        sprintf(logFourSour, "%s/%s", output->path,  sortFile[0].c_str());
//                        sprintf(logFileFour, "%s/%s", output->path,  sortFile[0].c_str());
//                        int lenFive = (int)strlen(logFileFour);
//                        logFileFour[lenFive -1] = '4';
//                        FileStatus::CopyFile(logFileFour, logFourSour);
//
//                        sprintf(logThreeSour, "%s/%s", output->path,  sortFile[1].c_str());
//                        sprintf(logFileThree, "%s/%s", output->path,  sortFile[1].c_str());
//                        int lenFour = (int)strlen(logFileThree);
//                        logFileThree[lenFour -1] = '3';
//                        FileStatus::CopyFile(logFileThree, logThreeSour);
//
//                        sprintf(logTwoSour, "%s/%s", output->path,  sortFile[2].c_str());
//                        sprintf(logFileTwo, "%s/%s", output->path,  sortFile[2].c_str());
//                        int lenThree = (int)strlen(logFileTwo);
//                        logFileTwo[lenThree -1] = '2';
//                        FileStatus::CopyFile(logFileTwo, logTwoSour);
//
//                        sprintf(logOneSour, "%s/%s", output->path,  sortFile[3].c_str());
//                        sprintf(logFileOne, "%s/%s", output->path,  sortFile[3].c_str());
//                        int lenTwo = (int)strlen(logFileOne);
//                        logFileOne[lenTwo] = '.';
//                        logFileOne[lenTwo + 1] = '1';
//                        logFileOne[lenTwo + 2] = '\0';
//                        FileStatus::CopyFile(logFileOne, logOneSour);
//
//                    }else if(3 == yearLogNum){
//
//                        sprintf(logThreeSour, "%s/%s", output->path,  sortFile[0].c_str());
//                        sprintf(logFileThree, "%s/%s", output->path,  sortFile[0].c_str());
//                        int lenFive = (int)strlen(logFileThree);
//                        logFileThree[lenFive -1] = '3';
//                        FileStatus::CopyFile(logFileThree, logThreeSour);
//
//                        sprintf(logTwoSour, "%s/%s", output->path,  sortFile[1].c_str());
//                        sprintf(logFileTwo, "%s/%s", output->path,  sortFile[1].c_str());
//                        int lenFour = (int)strlen(logFileTwo);
//                        logFileTwo[lenFour -1] = '2';
//                        FileStatus::CopyFile(logFileTwo, logTwoSour);
//
//                        sprintf(logOneSour, "%s/%s", output->path,  sortFile[2].c_str());
//                        sprintf(logFileOne, "%s/%s", output->path,  sortFile[2].c_str());
//                        int lenThree = (int)strlen(logFileOne);
//                        logFileOne[lenThree] = '.';
//                        logFileOne[lenThree + 1] = '1';
//                        logFileOne[lenThree + 2] = '\0';
//                        FileStatus::CopyFile(logFileOne, logOneSour);
//
//                    }else if(2 == yearLogNum){
//                        sprintf(logTwoSour, "%s/%s", output->path,  sortFile[0].c_str());
//                        sprintf(logFileTwo, "%s/%s", output->path,  sortFile[0].c_str());
//                        int lenFive = (int)strlen(logFileTwo);
//                        logFileTwo[lenFive -1] = '2';
//                        FileStatus::CopyFile(logFileTwo, logTwoSour);
//
//                        sprintf(logOneSour, "%s/%s", output->path,  sortFile[1].c_str());
//                        sprintf(logFileOne, "%s/%s", output->path,  sortFile[1].c_str());
//                        int lenFour = (int)strlen(logFileTwo);
//                        logFileOne[lenFour] = '.';
//                        logFileOne[lenFour + 1] = '1';
//                        logFileOne[lenFour + 2] = '\0';
//                        FileStatus::CopyFile(logFileOne, logOneSour);
//                    }else if(1 == yearLogNum){
//                        sprintf(logOneSour, "%s/%s", output->path,  sortFile[0].c_str());
//                        sprintf(logFileOne, "%s/%s", output->path,  sortFile[0].c_str());
//                        int lenOne = (int)strlen(logFileOne);
//                        logFileOne[lenOne] = '.';
//                        logFileOne[lenOne + 1] = '1';
//                        logFileOne[lenOne + 2] = '\0';
//                        FileStatus::CopyFile(logFileOne, logOneSour);
//                    }
                    File::RemoveFile(logOneSour);
                    sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                            dt.GetDay());
                }
            }else{
                sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                        dt.GetDay());
            }

            std::ofstream fout(acPath, std::ofstream::app | std::ofstream::binary);
            if (!fout) {
                return;
            }
            fout.write(log, strlen(log));
            fout.close();

        }
    }



    static void _asl_log_custom_output(asl_log_output_t* output, int level, const char* log){
        if(output->output_proc) {
            output->output_proc(level, log);
        }
    }
}
