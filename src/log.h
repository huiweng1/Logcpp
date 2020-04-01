//
// Created by wenghui on 20-3-18.
//


#pragma once


#include <stdarg.h>
#include <unistd.h>
#include <sys/syscall.h>
#define gettid() syscall(SYS_gettid)
#define getpid() syscall(SYS_getpid)
#define getppid() syscall(SYS_getppid)
#define getuid() syscall(SYS_getuid)


#define ASL_LOG_MAX_OUTPUT_NUM 16
#define ASL_LOG_MAX_LENGTH (16 * 1024)


namespace ASL_NAMESPACE {
    /**
     * @brief 日志输出类型
     */
    typedef enum _asl_log_output_type_t {
        ALOT_STDOUT,    /*!< 标准输出 */
        ALOT_FILE,      /*!< 文件输出 */
        ALOT_CUSTOM     /*!< 自定义输出 */
    } asl_log_output_type_t;

    /**
     * @brief 日志输出函数
     * @param level 日志等级
     * @param log 日志
     */
    typedef void (*asl_log_output_proc_t)(int level, const char* log);

    /**
     * @brief 日志输出配置
     */
    typedef struct _asl_log_output_t {
        asl_log_output_type_t type;         /*!< 日志输出类型 */
        char path[1024];                    /*!< 输出路径(仅文件输出) */
        asl_log_output_proc_t output_proc;  /*!< 自定义输出函数(仅自定义输出) */
        int level;                      	/*!< 日志等级 */
        char module[1024];                  /*!< 模块名称 */
        int rotation_count;
        int rotation_size;
        char rotation_period[1024];
        char compression[1024];
    } asl_log_output_t;


    /**
     * @brief 初始化日志
     * @return 成功返回0，失败返回负数
     */
    int asl_log_init();

    /**
     * @brief 清理日志
     */
    void asl_log_release();

    /**
     * @brief 配置日志
     * @param outputs 输出配置列表
     * @param output_num 输出配置数
     */
    void asl_log_config(const asl_log_output_t* outputs, int output_num);

    /**
     * @brief 打印日志
     * @param level 日志等级
     * @param file 代码文件
     * @param line 代码行
     * @param fmt 格式化文本
     * @param args 参数列表
     */
    void asl_log_write2(int level, const char* file, int line, const char* func, const char* fmt, va_list args);

}



