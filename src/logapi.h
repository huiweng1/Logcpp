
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
 *  @brief 滚动周期
 */
 enum {
     daily /*!< 以天为周期 */
 } ;



/**
* @brief 日志等级
*/
#define LOGLEVEL_TRACE    0 /*!< 所有 */

#define LOGLEVEL_DEBUG  1 /*!< 调试 */
#define LOGLEVEL_INFO   2 /*!< 信息 */
#define LOGLEVEL_WARN   3 /*!< 警告 */
#define LOGLEVEL_ERROR  4 /*!< 错误 */
#define LOGLEVEL_FATAL  5 /*!<  致命错误*/

#define LOGLEVEL_NONE   6 /*!< 无 */


/**
 * @brief 写日志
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
 * @brief 打印日志
 * @param level 日志等级
 * @param file 代码文件
 * @param line 代码行
 * @param fmt 格式化文本
 */
LOG_API void
logcpp_write(int level, const char* file, int line, const char* func,  const char* fmt, ...);



/**
 * @brief 日志初始化
 * @param moudle 服务模块名称
 * @param enable 日志开关 1 为开，0为关
 * @param level 日志等级
 * @param mode 输出模式 1为文件模式，0为控制台模式，
 * @param files_path 日志文件存储路径，填NULL则默认为“/var/log/<moudle>”
 * @param rotation_count 滚动计数，滚动文件在滚动周期内保存的最大数量，大于0，填0则默认为3
 * @param rotation_size 滚动大小：日志文件滚动分割的大小，单位（MB）填0则默认为100
 * @param rotation_period 滚动周期：目前只支持“daily"
 * @param compression 日志压缩：1表示压缩，0表示不压缩
 * @return 成功true, 失败false
 */
LOG_API bool
InitLog(const char* module,
        int enable,
        int level,
        int mode,
        const char* files_path,
        int rotation_count,
        int rotation_size,
        int rotation_period,
        int compression);


/**
 * @brief 反日志初始化
 * @return 成功true, 失败false
 */
LOG_API void
UnInitLog();



#ifdef __cplusplus
}
#endif