
/**
 * @file logapi.h
 * @brief 日志模块调用接口
 * @date 2020.03
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#if defined(WIN32)
#define LOG_API __declspec(dllexport)
#else
#define LOG_API
#endif


/**
* @brief 日志等级
*/
#define ASL_LOGLEVEL_TRACE    0 /*!< 所有 */

#define ASL_LOGLEVEL_DEBUG  1 /*!< 调试 */
#define ASL_LOGLEVEL_INFO   2 /*!< 信息 */
#define ASL_LOGLEVEL_WARN   3 /*!< 警告 */
#define ASL_LOGLEVEL_ERROR  4 /*!< 错误 */
#define ASL_LOGLEVEL_FATAL  5 /*!<  致命错误*/

#define ASL_LOGLEVEL_NONE   6 /*!< 无 */

/**
 * @brief 写日志
*/

#define asl_log_print(level, fmt, ...) \
    asl_log_write(level, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__);

#define Debug(fmt, ...) \
	asl_log_print(ASL_LOGLEVEL_DEBUG, fmt, ##__VA_ARGS__)
#define Info(fmt, ...) \
	asl_log_print(ASL_LOGLEVEL_INFO, fmt, ##__VA_ARGS__)
#define Warn(fmt, ...) \
	asl_log_print(ASL_LOGLEVEL_WARN, fmt, ##__VA_ARGS__)
#define Error(fmt, ...) \
	asl_log_print(ASL_LOGLEVEL_ERROR, fmt, ##__VA_ARGS__)
#define Fatal(fmt, ...) \
	asl_log_print(ASL_LOGLEVEL_FATAL, fmt, ##__VA_ARGS__)
#define Trace(fmt, ...) \
	asl_log_print(ASL_LOGLEVEL_TRACE, fmt, ##__VA_ARGS__)


/**
 * @brief 打印日志
 * @param level 日志等级
 * @param file 代码文件
 * @param line 代码行
 * @param fmt 格式化文本
 */
LOG_API void
asl_log_write(int level, const char* file, int line, const char* func,  const char* fmt, ...);



/**
 * @brief 日志初始化
 * @param moudle 服务模块名称
 * @return 成功true, 失败false
 */
LOG_API bool
InitLog(char* module,
        char* enable,
        char* level,
        char* mode,
        char* files_path,
        int rotation_count,
        int rotation_size,
        char* rotation_period,
        char* compression);


/**
 * @brief 反日志初始化
 * @return 成功true, 失败false
 */
LOG_API bool
UnInitLog();



#ifdef __cplusplus
}
#endif