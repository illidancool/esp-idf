#ifndef _CORE_LOG_H_
#define _CORE_LOG_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include "core_stdinc.h"
#include "core_string.h"
#include "aiot_state_api.h"
#include "aiot_sysdep_api.h"

#define CORE_LOG_MODULE_NAME "LOG"
#define CORE_LOG_MAXLEN (160)

typedef struct {
    uint64_t time_start;
    uint64_t time_interval;
    uint64_t timestamp;
    uint8_t  log_stamp;
    uint8_t  log_date;
} core_log_t;

/*设置日志的时间戳，用于记录日志的起始时间。    */
void core_log_set_timestamp(bo_sysdep_portfile_t *sysdep, uint64_t timestamp);

/*获取当前日志的时间戳，用于计算日志的时间间隔或记录时间。*/
uint64_t core_log_get_timestamp(bo_sysdep_portfile_t *sysdep);

/*输出一条简单的日志信息，直接将 data 拼接到日志前缀后并输出。*/
void core_log(bo_sysdep_portfile_t *sysdep, int32_t code, char *data);

/*输出一条格式化的日志信息，使用格式化字符串 fmt 和一个数据参数 data 生成日志内容*/
void core_log1(bo_sysdep_portfile_t *sysdep, int32_t code, char *fmt, void *data);

/*输出一条格式化的日志信息，支持两个数据参数 data1 和 data2，用于动态生成日志内容。*/
void core_log2(bo_sysdep_portfile_t *sysdep, int32_t code, char *fmt, void *data1, void *data2);

/*输出一条格式化的日志信息，支持三个数据参数 data1、data2 和 data3，用于更复杂的日志内容。*/
void core_log3(bo_sysdep_portfile_t *sysdep, int32_t code, char *fmt, void *data1, void *data2, void *data3);

/*输出一条格式化的日志信息，支持四个数据参数 data1、data2、data3 和 data4，适用于更复杂的日志场*/
void core_log4(bo_sysdep_portfile_t *sysdep, int32_t code, char *fmt, void *data1, void *data2, void *data3, void *data4);

/*输出一段内存的十六进制转储（hexdump），用于调试二进制数据或内存内容。*/
void core_log_hexdump(int32_t code, char prefix, uint8_t *buffer, uint32_t len);

/*将时间戳格式化为日期字符串并附加到日志缓冲区中，用于日志的时间标记。*/
void _core_log_append_date(bo_sysdep_portfile_t *sysdep, uint64_t timestamp, char *buffer);


#if defined(__cplusplus)
}
#endif

#endif

