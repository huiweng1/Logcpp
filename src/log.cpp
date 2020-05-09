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
#include "logapi.h"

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
        Datetime dt = Datetime::GetLocalTime();

        if (strcasecmp(output->rotation_period, "daily") == 0) {

            sprintf(acPath, "%s/%s_%4.4d-%2.2d-%2.2d.log", output->path, output->module, dt.GetYear(), dt.GetMonth(),
                    dt.GetDay());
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
