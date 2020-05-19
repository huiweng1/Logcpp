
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
* @brief 日志开关
*/

#define ENABLE_NO   0  /*!< 日志开 */
#define ENABLE_YES  1  /*!< 日志关 */

/**
 * @brief 日志输出模式
 */

#define MODE_CONSOLE  0  /*!< 控制台输出 */
#define MODE_FILE     1  /*!< 文件输出 */


/**
* @brief 日志等级
*/
#define LOGLEVEL_TRACE  0   /*!< 所有 */

#define LOGLEVEL_DEBUG  1   /*!< 调试 */
#define LOGLEVEL_INFO   2   /*!< 信息 */
#define LOGLEVEL_WARN   3   /*!< 警告 */
#define LOGLEVEL_ERROR  4   /*!< 错误 */
#define LOGLEVEL_FATAL  5   /*!< 致命错误*/

#define LOGLEVEL_NONE   6   /*!< 无 */


/**
 * @brief 写日志,该函数为内部使用，不建议用户使用
*/

#define logcpp_print(level, fmt, ...) \
    logcpp_write(level, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__);

#define Debug(fmt, ...) \
    logcpp_print(LOGLEVEL_DEBUG, fmt, ##__VA_ARGS__)
#define Info(fmt, ...) \
    logcpp_print(LOGLEVEL_INFO, fmt, ##__VA_ARGS__)
#define Warn(fmt, ...) \
    logcpp_print(LOGLEVEL_WARN, fmt, ##__VA_ARGS__)
#define Error(fmt, ...) \
    logcpp_print(LOGLEVEL_ERROR, fmt, ##__VA_ARGS__)
#define Fatal(fmt, ...) \
    logcpp_print(LOGLEVEL_FATAL, fmt, ##__VA_ARGS__)
#define Trace(fmt, ...) \
    logcpp_print(LOGLEVEL_TRACE, fmt, ##__VA_ARGS__)


/**
 * @brief 打印日志,该函数为内部使用，不建议用户使用
 * @param level 日志等级
 * @param file 代码文件
 * @param line 代码行
 * @param fmt 格式化文本
 */
LOG_API void
logcpp_write(int level, const char *file, int line, const char *func, const char *fmt, ...);



/**
 * @brief 日志初始化
 * @param enable 日志开关,参数参见 ENABLE*
 * @param moudle 服务模块名称
 * @param level 日志等级,参数参见 LOGLEVEL*
 * @param mode 输出模式,参数参见 MODE*
 * @param files_path 日志文件存储路径
 * @return 成功0, 失败-1
 */
LOG_API int
InitLog(int enable,
        const char *module,
        int level,
        int mode,
        const char *files_path);


/**
 * @brief 日志反初始化
 */
LOG_API void
UnInitLog();


#ifdef __cplusplus
}
#endif