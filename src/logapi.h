
/**
 * @file logapi.h
 * @brief 日志模块调用接口
 * @date 2020.03
 */

#pragma once

#include "config_file.h"
#include "log.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(WIN32)
#define LOG_API __declspec(dllexport)
#else
#define LOG_API
#endif

using namespace asl;
/**
 * @brief 写日志
*/
#define Trace(fmt, ...)  asl_log_trace(fmt, ##__VA_ARGS__)
#define Debug(fmt,...)  asl_log_debug(fmt, ##__VA_ARGS__)
#define Info(fmt, ...)  asl_log_info(fmt, ##__VA_ARGS__)
#define Warn(fmt, ...)  asl_log_warn(fmt, ##__VA_ARGS__)
#define Error(fmt, ...) asl_log_error(fmt, ##__VA_ARGS__)
#define Fatal(fmt, ...) asl_log_fatal(fmt, ##__VA_ARGS__)

/**
 * @brief 获取日志开关和级别
 * @param Enable 日志开关
 * @param szLevel  日志级别
*/
static int ParseLogLevel(const char* Enable, const char* szLevel);

/**
 * @brief 获取日志配置信息
 * @param szFilename 配置文件
 * @return 成功true, 失败false
 */
LOG_API bool
LoadLogConfig(const char* szFilename);

/**
 * @brief 日志初始化
 * @param moudle 服务模块名称
 * @return 成功true, 失败false
 */
LOG_API bool
InitLog(const char* moudle);




#ifdef __cplusplus
}
#endif