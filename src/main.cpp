#include <iostream>
#include "log.h"
#include "config_file.h"
#include "utils.h"
#include "thread.h"
#include "flags.h"
#include "file.h"
#include "text.h"

//todo
#include "time.h"

using namespace std;

string ConfigFileName = "/home/wenghui/ClionProjects/log318/config.yml";


void ParseFlags(int argc,const char** args){

    asl::Flags flags;
    flags.StringValue(ConfigFileName, "config", "c", "Config filename", ConfigFileName);
    if(!flags.Parse(argc, args)) {
        std::cout << "command format error!" << std::endl;
        flags.Usage();
        exit(-1);
    }
}

static int ParseLogLevel(const char* Enable, const char* szLevel) {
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


bool InitLog(const char* moudle, const LogConfig* pConfig) {
    if(asl::asl_log_init() < 0) {
        return false;
    }

   asl::asl_log_output_t opts[2];
    memset(opts, 0, sizeof(opts));
    int log_level = ASL_LOGLEVEL_WARN, cnt = 0;
    log_level = ParseLogLevel(pConfig->enable.c_str(), pConfig->level.c_str());

    bool to_console = true;
    if(to_console) {
        strcpy(opts[cnt].module, moudle);
        opts[cnt].type = asl::ALOT_STDOUT;
        opts[cnt].level = log_level;
        ++cnt;
    }

    if(pConfig->files_path != "") {
        strcpy(opts[cnt].module, moudle);
        opts[cnt].type = asl::ALOT_FILE;
        opts[cnt].level = log_level;
        strcpy(opts[cnt].path, pConfig->files_path.c_str());
        opts[cnt].rotation_count = pConfig->rotation_count;
        opts[cnt].rotation_size = pConfig->rotation_size;
        strcpy(opts[cnt].rotation_period, pConfig->rotation_period.c_str());
        strcpy(opts[cnt].compression, pConfig->compression.c_str());

        ++cnt;
        asl::Directory::MakeDirPath(pConfig->files_path.c_str());
    }

    asl_log_config(opts, cnt);

    asl::Datetime dt = asl::Datetime::GetLocalTime();


    // 周期为weekly，保留本周的滚动日志文件最多5个
    int nouTotalLog = pConfig->rotation_count + 1;
    if (strcasecmp(pConfig->rotation_period.c_str(), "weekly") == 0){
        int weekLogNum = 0;
        int acLogNum = 0;
        int dayOfMonth[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        int nowDaysOfYear = dt.GetDayOfYear();
        int numWeek = nowDaysOfYear/7 + ((nowDaysOfYear%7 == 0)? 0 : 1);
        vector<string> allFiles;
        allFiles = asl::FileStatus::GetAllFileName(pConfig->files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
            vector<string>ret = asl::FileStatus::FileNameSplit(*iter, "-");
            int sum = atoi(ret[2].c_str());
            int months = atoi(ret[1].c_str());
            vector<string>retTwo = asl::FileStatus::FileNameSplit(ret[0].c_str(), "_");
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
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[i].c_str());
                asl::File::RemoveFile(outLogPath);
            }

            for(int j = 0; j < nouTotalLog; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retThree = asl::FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024] = {0};
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[j].c_str());

                if (2 == retThree.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        asl::File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(pConfig->compression.c_str(), "yes") == 0){
                    if(3 == retThree.size()){
                        //压缩文件
                        asl::FileStatus::CompressionFile(outLogPath);
                    }
                }else{
                    if(4 == retThree.size()){
                        // 解压文件
                        asl::FileStatus::DecompressionFile(outLogPath);
                    }
                }
            }
        }else {
            for(int j = 0; j < weekLogNum; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retFour = asl::FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[j].c_str());

                if (2 == retFour.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        asl::File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(pConfig->compression.c_str(), "yes") == 0){
                    if(3 == retFour.size()){
                        // 压缩文件
                        asl::FileStatus::CompressionFile(outLogPath);
                    }
                }else{
                    if(4 == retFour.size()){
                        //解压文件
                        asl::FileStatus::DecompressionFile(outLogPath);
                    }
                }
            }
        }

    }



    // 周期为monthly，获取文件夹下所有日志文件名并从大到小排序, 保留本月的滚动日志文件最多5个
    if (strcasecmp(pConfig->rotation_period.c_str(), "monthly") == 0){
        int nowMonth = dt.GetMonth();
        int monthLogNum = 0;
        int acLogNum = 0;
       // string nowMonthStr = to_string(nowMonth);
        vector<string> allFiles;
        allFiles = asl::FileStatus::GetAllFileName(pConfig->files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
            vector<string>ret = asl::FileStatus::FileNameSplit(*iter, "-");
            if(nowMonth == atoi(ret[1].c_str())){
                monthLogNum++;
            }else{
                break;
            }
        }

        if (monthLogNum > nouTotalLog){
            for(int i = nouTotalLog; i <= monthLogNum; i++){
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[i].c_str());
                asl::File::RemoveFile(outLogPath);
            }

            for(int j = 0; j < nouTotalLog; j++){
                //活动日志文件个数，初始化时同一周的活动日志只保存最新的一个
                vector<string>retTwo = asl::FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[j].c_str());

                if(2 == retTwo.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        asl::File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(pConfig->compression.c_str(), "yes") == 0){
                    if(3 == retTwo.size()){
                        // 压缩文件
                        asl::FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retTwo.size()){
                    // 解压文件
                    asl::FileStatus::DecompressionFile(outLogPath);
                }
            }
        }else {
            for(int j = 0; j < monthLogNum; j++){
                //活动日志文件个数，初始化时同一月的活动日志只保存最新的一个
                vector<string>retThree = asl::FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[j].c_str());

                if (2 == retThree.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        asl::File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(pConfig->compression.c_str(), "yes") == 0){
                    if(3 == retThree.size()){
                        // 压缩文件
                        asl::FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retThree.size()){
                    // 解压文件
                    asl::FileStatus::DecompressionFile(outLogPath);
                }
            }
        }
    }


    //周期为yearly, 获取文件夹下所有日志文件名并从大到小排序，保留本年的滚动日志文件最多6个,
    if (strcasecmp(pConfig->rotation_period.c_str(), "yearly") == 0){
        int nowYear = dt.GetYear();
        int yearLogNum = 0;
        int acLogNum = 0;
       // string nowYearStr = to_string(nowYear);
        vector<string> allFiles;
        allFiles = asl::FileStatus::GetAllFileName(pConfig->files_path);
        for (auto iter = allFiles.cbegin(); iter != allFiles.cend(); iter++){
            vector<string>ret = asl::FileStatus::FileNameSplit(*iter, "_");
            vector<string>retTwo = asl::FileStatus::FileNameSplit(ret[1].c_str(), "-");

            if(nowYear == atoi(retTwo[0].c_str())){
                yearLogNum++;
            }else{
                break;
            }
        }

        if (yearLogNum > nouTotalLog){
            for(int i = nouTotalLog; i <= yearLogNum; i++){
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[i].c_str());
                asl::File::RemoveFile(outLogPath);
            }

            for(int j = 0; j < nouTotalLog; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retThree = asl::FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[j].c_str());

                if (2 == retThree.size()){
                    acLogNum++;
                    if(acLogNum > 1){

                        asl::File::RemoveFile(outLogPath);
                    }
                }

                if (strcasecmp(pConfig->compression.c_str(), "yes") == 0){
                    if(3 == retThree.size()){
                        // 压缩文件
                        asl::FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retThree.size()){
                    // 解压文件
                    asl::FileStatus::DecompressionFile(outLogPath);
                }
            }
        }else {
            for(int j = 0; j < yearLogNum; j++){
                //活动日志文件个数，初始化时同一年的活动日志只保存最新的一个
                vector<string>retFour = asl::FileStatus::FileNameSplit(allFiles[j].c_str(), ".");
                char outLogPath[1024];
                sprintf(outLogPath, "%s/%s", pConfig->files_path.c_str(), allFiles[j].c_str());

                if (2 == retFour.size()){
                    acLogNum++;
                    if(acLogNum > 1){
                        asl::File::RemoveFile(outLogPath);
                    }
                }


                if (strcasecmp(pConfig->compression.c_str(), "yes") == 0){
                    if(3 == retFour.size()){
                        asl::FileStatus::CompressionFile(outLogPath);
                    }
                }else if(4 == retFour.size()){
                    asl::FileStatus::DecompressionFile(outLogPath);
                }
            }
        }
    }

    return true;
}

int main(int argc, const char** args) {
    std::cout << "Hello, World!" << std::endl;

    ParseFlags(argc, args);

    if (!LoadConfig(ConfigFileName.c_str())) {
        std::cout << "load config file " << ConfigFileName << " failed!" << std::endl;
        return -1;
    }


    if (!InitLog("TTT", &g_cfgConfig.log)) {
        std::cout << "init log failed!" << std::endl;
        return -1;
    }
    asl::asl_log_release();
    for(int i = 0; i < 200000; i++){
        asl::asl_log_debug("service stopping ...");
        asl::asl_log_debug("werwgedgsdsdgdddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd");
        asl::asl_log_debug("werwgedgsdsdgdddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd");
        asl::asl_log_debug("werwgedgsdsdgdddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd");

    }
    asl::asl_log_debug("service stopping ...");

    //test();

    return 0;


}