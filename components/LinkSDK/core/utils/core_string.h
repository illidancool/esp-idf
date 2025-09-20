#ifndef _CORE_STRING_H_
#define _CORE_STRING_H_

#if defined(__cplusplus)
extern "C" {
#endif

#include "core_stdinc.h"
#include "aiot_state_api.h"
#include "aiot_sysdep_api.h"

typedef struct {
    uint32_t year;
    uint32_t mon;
    uint32_t day;
    uint32_t hour;
    uint32_t min;
    uint32_t sec;
    uint32_t msec;
} core_date_t;

int32_t core_str2uint8(char *input, uint8_t input_len, uint8_t *output);//#j添加

int32_t core_str2uint(char *input, uint8_t input_len, uint32_t *output);

int32_t core_str2uint64(char *input, uint8_t input_len, uint64_t *output);

int32_t core_uint2str(uint32_t input, char *output, uint8_t *output_len);

int32_t core_uint642str(uint64_t input, char *output, uint8_t *output_len);

int32_t core_int2str(int32_t input, char *output, uint8_t *output_len);

int32_t core_int2hexstr(int32_t input, char *output, uint8_t *output_len);

int32_t core_hex2str(uint8_t *input, uint32_t input_len, char *output, uint8_t lowercase);

int32_t core_str2hex(char *input, uint32_t input_len, uint8_t *output);

int32_t core_strdup(bo_sysdep_portfile_t *sysdep, char **dest, char *src, char *module_name);

int32_t core_sprintf(bo_sysdep_portfile_t *sysdep, char **dest, char *fmt, char *src[], uint8_t count,
                     char *module_name);

/**
 * @brief 从 JSON 字符串中提取指定键的值
 *
 * @param[in]  input      输入的 JSON 字符串
 * @param[in]  input_len  输入的 JSON 字符串长度
 * @param[in]  key        要提取的键
 * @param[in]  key_len    键的长度
 * @param[out] value      提取到的值
 * @param[out] value_len  提取到的值的长度
 *
 * @return int32_t        返回状态码
 */
int32_t core_json_value(const char *input, uint32_t input_len, const char *key, uint32_t key_len, char **value,
                        uint32_t *value_len);

int32_t core_utc2date(uint64_t utc, int8_t zone, core_date_t *date);

int32_t core_strcat(bo_sysdep_portfile_t *sysdep, char **dest, char *src1, char *src2, char *module_name);

#if defined(__cplusplus)
}
#endif

#endif

