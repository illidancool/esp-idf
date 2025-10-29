/**********************************Copyright (c)**********************************
**                       版权所有 (C), 2015-2020, intelligent iot
**
**                             intelligent iot
**
*********************************************************************************/
/**
 * @file    mod_api.c
 * @author  intelligent iot
 * @version v1.0.1
 * @date    2025.2.8
 * @brief   用户需要主动调用的函数都在该文件内
 */
#define MOD_API_GLOBAL

#include "core_sdk.h"
#include "log_tags.h"
#include "mem_pool.h"
#include "wifi.h"
#include <esp_task_wdt.h>
//#include "delay.h"
//#include "main.h"

extern uint16_t g_rx_value_len; /* 接受数据长度，单位：字节*/

/**
 * @brief  hex转bcd
 * @param[in] {Value_H} 高字节
 * @param[in] {Value_L} 低字节
 * @return 转换完成后数据
 */
uint8_t hex_to_bcd(uint8_t Value_H, uint8_t Value_L) {
    uint8_t bcd_value;

    if ((Value_H >= '0') && (Value_H <= '9'))
        Value_H -= '0';
    else if ((Value_H >= 'A') && (Value_H <= 'F'))
        Value_H = Value_H - 'A' + 10;
    else if ((Value_H >= 'a') && (Value_H <= 'f'))
        Value_H = Value_H - 'a' + 10;

    bcd_value = Value_H & 0x0f;

    bcd_value <<= 4;
    if ((Value_L >= '0') && (Value_L <= '9'))
        Value_L -= '0';
    else if ((Value_L >= 'A') && (Value_L <= 'F'))
        Value_L = Value_L - 'a' + 10;
    else if ((Value_L >= 'a') && (Value_L <= 'f'))
        Value_L = Value_L - 'a' + 10;

    bcd_value |= Value_L & 0x0f;

    return bcd_value;
}

/**
 * @brief  求字符串长度
 * @param[in] {str} 字符串地址
 * @return 数据长度
 */
uint32_t my_strlen(uint8_t *str) {
//uint32_t my_strlen(char *str) {
    uint32_t len = 0;
    if (str == NULL) {
        return 0;
    }

    for (len = 0; *str++ != '\0';) {
        len++;
    }

    return len;
}


/**
 * @brief  把src所指内存区域的前count个字节设置成字符c
 * @param[out] {src} 待设置的内存首地址
 * @param[in] {ch} 设置的字符
 * @param[in] {count} 设置的内存长度
 * @return 待设置的内存首地址
 */
void *my_memset(void *src, uint8_t ch, uint16_t count) {
    uint8_t *tmp = (uint8_t *) src;

    if (src == NULL) {
        return NULL;
    }

    while (count--) {
        *tmp++ = ch;
    }

    return src;
}

/**
 * @brief  内存拷贝
 * @param[out] {dest} 目标地址
 * @param[in] {src} 源地址
 * @param[in] {count} 拷贝数据个数
 * @return 数据处理完后的源地址
 */
void *my_memcpy(void *dest, const void *src, uint16_t count) {
    uint8_t *pdest = (uint8_t *) dest;
    const uint8_t *psrc = (const uint8_t *) src;
    uint16_t i;

    if (dest == NULL || src == NULL) {
        return NULL;
    }

    if ((pdest <= psrc) || (pdest > psrc + count)) {
        for (i = 0; i < count; i++) {
            pdest[i] = psrc[i];
        }
    } else {
        for (i = count; i > 0; i--) {
            pdest[i - 1] = psrc[i - 1];
        }
    }

    return dest;
}

/**
 * @brief  字符串拷贝
 * @param[in] {dest} 目标地址
 * @param[in] {src} 源地址
 * @return 数据处理完后的源地址
 */
char *my_strcpy(char *dest, const char *src) {
    if ((NULL == dest) || (NULL == src)) {
        return NULL;
    }

    char *p = dest;
    while (*src != '\0') {
        *dest++ = *src++;
    }
    *dest = '\0';
    return p;
}

/**
 * @brief  字符串比较
 * @param[in] {s1} 字符串 1
 * @param[in] {s2} 字符串 2
 * @return 大小比较值
 * -         0:s1=s2
 * -         <0:s1<s2
 * -         >0:s1>s2
 */
int my_strcmp(char *s1, char *s2) {
    while (*s1 && *s2 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return *s1 - *s2;
}

/**
 * @brief  将int类型拆分四个字节
 * @param[in] {number} 4字节原数据
 * @param[out] {value} 处理完成后4字节数据
 * @return Null
 */
void int_to_byte(uint32_t number, uint8_t value[4]) {
    value[0] = number >> 24;
    value[1] = number >> 16;
    value[2] = number >> 8;
    value[3] = number & 0xff;
}

/**
 * @brief  将4字节合并为1个32bit变量
 * @param[in] {value} 4字节数组
 * @return 合并完成后的32bit变量
 */
uint32_t byte_to_int(const uint8_t value[4]) {
    uint32_t nubmer = 0;

    nubmer = (uint32_t) value[0];
    nubmer <<= 8;
    nubmer |= (uint32_t) value[1];
    nubmer <<= 8;
    nubmer |= (uint32_t) value[2];
    nubmer <<= 8;
    nubmer |= (uint32_t) value[3];

    return nubmer;
}

/* ------------#j 消息上报云端相关函数，发布消息到对应的主题  开始------------------------- */
/**
 * @brief  raw型dp数据上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @param[in] {len} 数据长度
 * @return Null
 */
uint8_t mod_dp_raw_send(uint8_t dpid, const uint8_t value[], uint16_t len) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_RAW);
    //
    send_len = set_mod_uart_byte(send_len, len / 0x100);
    send_len = set_mod_uart_byte(send_len, len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len, (uint8_t *) value, len);

    mod_uart_write_frame(STATE_UPLOAD_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  bool型dp数据上报，发布消息到云端
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值
 * @return Null
 */
uint8_t mod_dp_bool_send(uint8_t dpid, uint8_t value) {
    uint64_t timestamp = get_millisecond_timestamp();
    char json_data[256];
    snprintf(json_data, sizeof(json_data),
             "{\"timer_sw\": {\"value\": 1, \"time\"=%"
             PRIu64
             "}, \"boost_sw\": {\"value\": 1, \"time\": "
             "%"
             PRIu64
             "}}",
             timestamp, timestamp);
//    ESP_LOGI(TAG_TEST, "#j core_sdk_esp32c3 line 3674 : JSON data=%s", json_data);
    printf("#j core_sdk_esp32c3 line 3674 : JSON data=%s\n", json_data);
//    demo_send_property_report(dm_handle, json_data);
    return SUCCESS;
}

/**
 * @brief  value型dp数据上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值
 * @return Null
 */
uint8_t mod_dp_value_send(uint8_t dpid, uint32_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_VALUE);
    //
    send_len = set_mod_uart_byte(send_len, 0);
    send_len = set_mod_uart_byte(send_len, 4);
    //
    send_len = set_mod_uart_byte(send_len, value >> 24);
    send_len = set_mod_uart_byte(send_len, value >> 16);
    send_len = set_mod_uart_byte(send_len, value >> 8);
    send_len = set_mod_uart_byte(send_len, value & 0xff);

    mod_uart_write_frame(STATE_UPLOAD_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  string型dp数据上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @param[in] {len} 数据长度
 * @return Null
 */
uint8_t mod_dp_string_send(uint8_t dpid, const uint8_t value[], uint16_t len) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_STRING);
    //
    send_len = set_mod_uart_byte(send_len, len / 0x100);
    send_len = set_mod_uart_byte(send_len, len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len, (uint8_t *) value, len);

    mod_uart_write_frame(STATE_UPLOAD_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  enum型dp数据上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值
 * @return Null
 */
uint8_t mod_dp_enum_send(uint8_t dpid, uint8_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_ENUM);
    //
    send_len = set_mod_uart_byte(send_len, 0);
    send_len = set_mod_uart_byte(send_len, 1);
    //
    send_len = set_mod_uart_byte(send_len, value);

    mod_uart_write_frame(STATE_UPLOAD_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  fault型dp数据上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值
 * @return Null
 */
uint8_t mod_dp_fault_send(uint8_t dpid, uint32_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_BITMAP);
    //
    send_len = set_mod_uart_byte(send_len, 0);

    if ((value | 0xff) == 0xff) {
        send_len = set_mod_uart_byte(send_len, 1);
        send_len = set_mod_uart_byte(send_len, value);
    } else if ((value | 0xffff) == 0xffff) {
        send_len = set_mod_uart_byte(send_len, 2);
        send_len = set_mod_uart_byte(send_len, value >> 8);
        send_len = set_mod_uart_byte(send_len, value & 0xff);
    } else {
        send_len = set_mod_uart_byte(send_len, 4);
        send_len = set_mod_uart_byte(send_len, value >> 24);
        send_len = set_mod_uart_byte(send_len, value >> 16);
        send_len = set_mod_uart_byte(send_len, value >> 8);
        send_len = set_mod_uart_byte(send_len, value & 0xff);
    }

    mod_uart_write_frame(STATE_UPLOAD_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

#ifdef MCU_DP_UPLOAD_SYN
/**
 * @brief  raw型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @param[in] {len} 数据长度
 * @return Null
 */-
uint8_t mcu_dp_raw_update_syn(uint8_t dpid,const uint8_t value[],uint16_t len)d
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_RAW);
    //
    send_len = set_mod_uart_byte(send_len,len / 0x100);
    send_len = set_mod_uart_byte(send_len,len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len,(uint8_t *)value,len);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}

/**
 * @brief  bool型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_bool_update_syn(uint8_t dpid,uint8_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_BOOL);
    //
    send_len = set_mod_uart_byte(send_len,0);
    send_len = set_mod_uart_byte(send_len,1);
    //
    if(value == FALSE) {
        send_len = set_mod_uart_byte(send_len,FALSE);
    }else {
        send_len = set_mod_uart_byte(send_len,1);
    }

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  value型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_value_update_syn(uint8_t dpid,uint32_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_VALUE);
    //
    send_len = set_mod_uart_byte(send_len,0);
    send_len = set_mod_uart_byte(send_len,4);
    //
    send_len = set_mod_uart_byte(send_len,value >> 24);
    send_len = set_mod_uart_byte(send_len,value >> 16);
    send_len = set_mod_uart_byte(send_len,value >> 8);
    send_len = set_mod_uart_byte(send_len,value & 0xff);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  string型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @param[in] {len} 数据长度
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_string_update_syn(uint8_t dpid,const uint8_t value[],uint16_t len)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_STRING);
    //
    send_len = set_mod_uart_byte(send_len,len / 0x100);
    send_len = set_mod_uart_byte(send_len,len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len,(uint8_t *)value,len);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}

/**
 * @brief  enum型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 */
uint8_t mcu_dp_enum_update_syn(uint8_t dpid,uint8_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_ENUM);
    //
    send_len = set_mod_uart_byte(send_len,0);
    send_len = set_mod_uart_byte(send_len,1);

    send_len = set_mod_uart_byte(send_len,value);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}

/**
 * @brief  fault型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 */
uint8_t mcu_dp_fault_update_syn(uint8_t dpid,uint32_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_BITMAP);
    //
    send_len = set_mod_uart_byte(send_len,0);

    if((value | 0xff) == 0xff) {
        send_len = set_mod_uart_byte(send_len,1);
        send_len = set_mod_uart_byte(send_len,value);
    }else if((value | 0xffff) == 0xffff) {
        send_len = set_mod_uart_byte(send_len,2);
        send_len = set_mod_uart_byte(send_len,value >> 8);
        send_len = set_mod_uart_byte(send_len,value & 0xff);
    }else {
        send_len = set_mod_uart_byte(send_len,4);
        send_len = set_mod_uart_byte(send_len,value >> 24);
        send_len = set_mod_uart_byte(send_len,value >> 16);
        send_len = set_mod_uart_byte(send_len,value >> 8);
        send_len = set_mod_uart_byte(send_len,value & 0xff);
    }

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}
#endif
/* ------------#j 消息上报云端相关函数，发布消息到对应的主题  结束------------------------- */

/* ------------#j 数据下发给MCU相关函数，发送串口协议数据给MCU  开始------------------------- */
/* raw型dp数据下发到设备mcu */
uint8_t mod_dp_raw_download(uint8_t dpid, const uint8_t value[], uint16_t len) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_RAW);
    //
    send_len = set_mod_uart_byte(send_len, len / 0x100);
    send_len = set_mod_uart_byte(send_len, len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len, (uint8_t *) value, len);

    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/* bool型dp数据下发到设备mcu*/
uint8_t mod_dp_bool_download(uint8_t dpid, uint8_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_BOOL);
    //
    send_len = set_mod_uart_byte(send_len, 0);
    send_len = set_mod_uart_byte(send_len, 1);
    //
    if (value == FALSE) {
        send_len = set_mod_uart_byte(send_len, FALSE);
    } else {
        send_len = set_mod_uart_byte(send_len, 1);
    }

    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/* value型dp数据下发到设备mcu*/
uint8_t mod_dp_value_download(uint8_t dpid, uint32_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_VALUE);
    //
    send_len = set_mod_uart_byte(send_len, 0);
    send_len = set_mod_uart_byte(send_len, 4);
    //
    send_len = set_mod_uart_byte(send_len, value >> 24);
    send_len = set_mod_uart_byte(send_len, value >> 16);
    send_len = set_mod_uart_byte(send_len, value >> 8);
    send_len = set_mod_uart_byte(send_len, value & 0xff);

    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len);
    printf("%s[%d]: mod_dp_value_download finish. \n", __FILE_NAME__, __LINE__);//#j调试代码
    return SUCCESS;
}

/* string型dp数据下发到设备mcu*/
uint8_t mod_dp_string_download(uint8_t dpid, const uint8_t value[], uint16_t len) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len, dpid); //将dpid添加到 UART 发送缓冲区
    send_len = set_mod_uart_byte(send_len, DP_TYPE_STRING);//将dp类型添加到 UART 发送缓冲区
    //
    send_len = set_mod_uart_byte(send_len, len / 0x100);//将数据长度高位添加到 UART 发送缓冲区
    send_len = set_mod_uart_byte(send_len, len % 0x100);//将数据长度低位添加到 UART 发送缓冲区
    //
    send_len = set_mod_uart_buffer(send_len, (uint8_t *) value, len);//将数据添加到 UART 发送缓冲区

    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len); //发送帧数据到设备mcu串口

    return SUCCESS;
}

/* enum型dp数据下发到设备mcu*/
uint8_t mod_dp_enum_download(uint8_t dpid, uint8_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_ENUM);
    //
    send_len = set_mod_uart_byte(send_len, 0);
    send_len = set_mod_uart_byte(send_len, 1);
    //
    send_len = set_mod_uart_byte(send_len, value);

    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/* fault型dp数据下发到设备mcu*/
uint8_t mod_dp_fault_download(uint8_t dpid, uint32_t value) {
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len, dpid);
    send_len = set_mod_uart_byte(send_len, DP_TYPE_BITMAP);
    //
    send_len = set_mod_uart_byte(send_len, 0);

    if ((value | 0xff) == 0xff) {
        send_len = set_mod_uart_byte(send_len, 1);
        send_len = set_mod_uart_byte(send_len, value);
    } else if ((value | 0xffff) == 0xffff) {
        send_len = set_mod_uart_byte(send_len, 2);
        send_len = set_mod_uart_byte(send_len, value >> 8);
        send_len = set_mod_uart_byte(send_len, value & 0xff);
    } else {
        send_len = set_mod_uart_byte(send_len, 4);
        send_len = set_mod_uart_byte(send_len, value >> 24);
        send_len = set_mod_uart_byte(send_len, value >> 16);
        send_len = set_mod_uart_byte(send_len, value >> 8);
        send_len = set_mod_uart_byte(send_len, value & 0xff);
    }

    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/* 多dp数据下发到设备mcu */
uint16_t mod_multi_dp_download(dp_unit_t *dp_unit, uint8_t dp_count) {
//    printf("%s[%d]: mod_multi_dp_download start. \n", __FILE_NAME__, __LINE__);//#j调试代码
    //组装包含多个dpid的数据帧
    uint16_t send_len = 0;

    if (stop_update_flag == ENABLE) {
        printf("%s line %d :Data upload is stopped , return ERROR. \n", __FILE_NAME__, __LINE__);//#j调试代码
        return ERROR;
    }

    for (uint8_t i = 0; i < dp_count; i++) {
        send_len = set_mod_uart_byte(send_len, dp_unit[i].dpid); //将dpid添加到 UART 发送缓冲区
        send_len = set_mod_uart_byte(send_len, dp_unit[i].type); //将dpid添加到 UART 发送缓冲区
        send_len = set_mod_uart_byte(send_len, dp_unit[i].len / 0x100); //将数据长度高位添加到 UART 发送缓冲区
        send_len = set_mod_uart_byte(send_len, dp_unit[i].len % 0x100); //将数据长度低位添加到 UART 发送缓冲区

        switch (dp_unit[i].type) {
            case DP_TYPE_BOOL:
                if (dp_unit[i].value.bool_data == FALSE) {
                    send_len = set_mod_uart_byte(send_len, FALSE);
                } else {
                    send_len = set_mod_uart_byte(send_len, 1);
                }
                break;

            case DP_TYPE_VALUE:
                send_len = set_mod_uart_byte(send_len, dp_unit[i].value.value_data >> 24);
                send_len = set_mod_uart_byte(send_len, dp_unit[i].value.value_data >> 16);
                send_len = set_mod_uart_byte(send_len, dp_unit[i].value.value_data >> 8);
                send_len = set_mod_uart_byte(send_len, dp_unit[i].value.value_data & 0xff);
                break;

            case DP_TYPE_ENUM:
                send_len = set_mod_uart_byte(send_len, dp_unit[i].value.enum_data);
                break;

            case DP_TYPE_BITMAP:
                if (dp_unit[i].len == 1) {
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data);
                } else if (dp_unit[i].len == 2) {
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data >> 8);
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data & 0xff);
                } else {
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data >> 24);
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data >> 16);
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data >> 8);
                    send_len = set_mod_uart_byte(send_len, dp_unit[i].value.bitmap_data & 0xff);
                }
                break;

            case DP_TYPE_STRING:
                if (dp_unit[i].value.string_data != NULL) {
                    send_len = set_mod_uart_buffer(send_len, dp_unit[i].value.string_data, dp_unit[i].len);
                }
                break;

            case DP_TYPE_RAW:
                if (dp_unit[i].value.raw_data != NULL) {
                    send_len = set_mod_uart_buffer(send_len, dp_unit[i].value.raw_data, dp_unit[i].len);
                }
                break;

            default:
                // 处理未知类型
                printf("%s[%d]: dp type error. type=%d  \n", __FILE_NAME__, __LINE__, dp_unit[i].type);//错误日志：提示
                return ERROR;
                break;
        }
    }
    mod_uart_write_frame(DATA_QUERT_CMD, MCU_TX_VER, send_len); //发送帧数据到设备mcu串口
    return SUCCESS;
}


#ifdef MCU_DP_UPLOAD_SYN
/**
 * @brief  raw型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @param[in] {len} 数据长度
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_raw_download_syn(uint8_t dpid,const uint8_t value[],uint16_t len)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_RAW);
    //
    send_len = set_mod_uart_byte(send_len,len / 0x100);
    send_len = set_mod_uart_byte(send_len,len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len,(uint8_t *)value,len);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}

/**
 * @brief  bool型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_bool_download_syn(uint8_t dpid,uint8_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_BOOL);
    //
    send_len = set_mod_uart_byte(send_len,0);
    send_len = set_mod_uart_byte(send_len,1);
    //
    if(value == FALSE) {
        send_len = set_mod_uart_byte(send_len,FALSE);
    }else {
        send_len = set_mod_uart_byte(send_len,1);
    }

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  value型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_value_download_syn(uint8_t dpid,uint32_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_VALUE);
    //
    send_len = set_mod_uart_byte(send_len,0);
    send_len = set_mod_uart_byte(send_len,4);
    //
    send_len = set_mod_uart_byte(send_len,value >> 24);
    send_len = set_mod_uart_byte(send_len,value >> 16);
    send_len = set_mod_uart_byte(send_len,value >> 8);
    send_len = set_mod_uart_byte(send_len,value & 0xff);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD, MCU_TX_VER, send_len);

    return SUCCESS;
}

/**
 * @brief  string型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @param[in] {len} 数据长度
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_string_download_syn(uint8_t dpid,const uint8_t value[],uint16_t len)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;
    //
    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_STRING);
    //
    send_len = set_mod_uart_byte(send_len,len / 0x100);
    send_len = set_mod_uart_byte(send_len,len % 0x100);
    //
    send_len = set_mod_uart_buffer(send_len,(uint8_t *)value,len);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}

/**
 * @brief  enum型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_enum_download_syn(uint8_t dpid,uint8_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_ENUM);
    //
    send_len = set_mod_uart_byte(send_len,0);
    send_len = set_mod_uart_byte(send_len,1);

    send_len = set_mod_uart_byte(send_len,value);

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}

/**
 * @brief  fault型dp数据同步上传
 * @param[in] {dpid} dpid号
 * @param[in] {value} 当前dp值指针
 * @return Null
 * @note   Null
 */
uint8_t mcu_dp_fault_download_syn(uint8_t dpid,uint32_t value)
{
    uint16_t send_len = 0;

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    send_len = set_mod_uart_byte(send_len,dpid);
    send_len = set_mod_uart_byte(send_len,DP_TYPE_BITMAP);
    //
    send_len = set_mod_uart_byte(send_len,0);

    if((value | 0xff) == 0xff) {
        send_len = set_mod_uart_byte(send_len,1);
        send_len = set_mod_uart_byte(send_len,value);
    }else if((value | 0xffff) == 0xffff) {
        send_len = set_mod_uart_byte(send_len,2);
        send_len = set_mod_uart_byte(send_len,value >> 8);
        send_len = set_mod_uart_byte(send_len,value & 0xff);
    }else {
        send_len = set_mod_uart_byte(send_len,4);
        send_len = set_mod_uart_byte(send_len,value >> 24);
        send_len = set_mod_uart_byte(send_len,value >> 16);
        send_len = set_mod_uart_byte(send_len,value >> 8);
        send_len = set_mod_uart_byte(send_len,value & 0xff);
    }

    mod_uart_write_frame(STATE_UPLOAD_SYN_CMD,MCU_TX_VER,send_len);

    return SUCCESS;
}
#endif
/* ------------#j 数据下发给MCU相关函数，发送串口协议数据给MCU  结束------------------------- */

/* ------------#j 获取dp数值  开始------------------------- */
/**
 * @brief  mcu获取bool型下发dp值
 * @param[in] {value} dp数据缓冲区地址
 * @param[in] {len} dp数据长度
 * @return 当前dp值
 * @note   Null
 */
uint8_t mod_get_dp_bool(const uint8_t value[], uint16_t len) {
    return (value[0]);
}

/**
 * @brief  mcu获取enum型下发dp值
 * @param[in] {value} dp数据缓冲区地址
 * @param[in] {len} dp数据长度
 * @return 当前dp值
 * @note   Null
 */
uint8_t mod_get_dp_enum(const uint8_t value[], uint16_t len) {
    return (value[0]);
}

/**
 * @brief  mcu获取value型下发dp值
 * @param[in] {value} dp数据缓冲区地址
 * @param[in] {len} dp数据长度
 * @return 当前dp值
 * @note   Null
 */
uint32_t mod_get_dp_value(const uint8_t value[], uint16_t len) {
    return (byte_to_int(value));
}


/* ------------#j 获取dp数值  结束------------------------- */


/**
 * @brief  串口接收数据暂存处理
 * @param[in] {value} 串口收到的1字节数据
 * @return Null
 * @note   在设备mcu串口处理函数中调用该函数,并将接收到的数据作为参数传入
 */
void uart_receive_input(uint8_t value) {
//    #error "请在串口接收中断中调用uart_receive_input(value),串口数据由MCU_SDK处理,用户请勿再另行处理,完成后删除该行"

    if (1 == rx_buf_out - rx_buf_in) {
        //串口接收缓存已满
    } else if ((rx_buf_in > rx_buf_out) && ((rx_buf_in - rx_buf_out) >= sizeof(mod_uart_rx_buf))) {
        //串口接收缓存已满
    } else {
        //串口接收缓存未满
        if (rx_buf_in >= (uint8_t *) (mod_uart_rx_buf + sizeof(mod_uart_rx_buf))) {
            rx_buf_in = (uint8_t *) (mod_uart_rx_buf);
        }

        *rx_buf_in++ = value;
    }
}

/**
 * @brief  串口接收多个字节数据暂存处理
 * @param[in] {value} 串口要接收的数据的源地址
 * @param[in] {data_len} 串口要接收的数据的数据长度
 * @return Null
 * @note   如需要支持一次多字节缓存，可调用该函数
 */
void uart_receive_buff_input(uint8_t value[], uint16_t data_len) {
//    #error "请在需要一次缓存多个字节串口数据处调用此函数,串口数据由MCU_SDK处理,用户请勿再另行处理,完成后删除该行"

    uint16_t i = 0;
    for (i = 0; i < data_len; i++) {
        uart_receive_input(value[i]);
    }
}

/**
 * @brief  模组串口数据处理服务 原名：wifi_uart_service ，wifi串口接收数据处理服务
 * @param  Null
 * @return Null
 * @note   在模组主函数while循环中，或者在模组的串口任务中调用该函数
 */
void mod_uart_service(void *handle) {
//    LOGD_DEBUG(TAG_UART,"mod_uart_service started");//#j调试代码
//    #error "请直接在main函数的while(1){}或者在串口接收任务中添加mod_uart_service(),调用该函数不要加任何条件判断,完成后删除该行"
    static uint16_t rx_in = 0;
    uint16_t offset = 0; //数据偏移
    uint16_t rx_value_len = 0;

    while ((rx_in < sizeof(mod_data_process_buf)) && with_data_rxbuff() > 0) {
        mod_data_process_buf[rx_in++] = take_byte_rxbuff();
    }

    if (rx_in < PROTOCOL_HEAD)
        return;

    while ((rx_in - offset) >= PROTOCOL_HEAD) {
        if (mod_data_process_buf[offset + HEAD_FIRST] != FRAME_FIRST) {
            offset++;
            continue;
        }

        if (mod_data_process_buf[offset + HEAD_SECOND] != FRAME_SECOND) {
            offset++;
            continue;
        }

        if (mod_data_process_buf[offset + PROTOCOL_VERSION] != MCU_RX_VER) {
            offset += 2;
            continue;
        }
        /* #j 以上3个if用于判断帧数据是否符合格式；
       * 在 while 循环中，if 语句添加 continue 的作用是跳过当前循环迭代的剩余部分，直接进入下一次迭代。
       * 具体来说，当条件 mod_data_process_buf[offset + HEAD_FIRST] != FRAME_FIRST 为真时，
       * offset 增加 1，然后 continue 语句会使程序跳过当前循环的其余部分，立即开始下一次循环迭代。
       * 这种做法通常用于在某些条件不满足时跳过不必要的处理，从而提高代码的效率和可读性。
       * */

        rx_value_len = mod_data_process_buf[offset + LENGTH_HIGH] * 0x100;
        rx_value_len += (mod_data_process_buf[offset + LENGTH_LOW] + PROTOCOL_HEAD);
        if (rx_value_len > sizeof(mod_data_process_buf) + PROTOCOL_HEAD) {
            offset += 3;
            continue;
        }

        if ((rx_in - offset) < rx_value_len) {
            break;
        }

        //数据接收完成
        if (get_check_sum((uint8_t *) mod_data_process_buf + offset, rx_value_len - 1) !=
            mod_data_process_buf[offset + rx_value_len - 1]) {
            //校验出错
            printf("crc error (crc:0x%X  but data:0x%X)\n",
                   get_check_sum((uint8_t *) mod_data_process_buf + offset, rx_value_len - 1),
                   mod_data_process_buf[offset + rx_value_len - 1]);
            offset += 3;
            continue;
        }
        /* 将mod_data_process_buf接收到的数据长度rx_value_len的数值赋值给g_rx_value_len这个全局变量，之后再oled显示mod_data_show_buf时使用，#j*/
        g_rx_value_len = rx_value_len;
        my_memcpy((char *) mod_data_show_buf, (const char *) mod_data_process_buf, rx_value_len);//数据传到数据显示缓存 #j
        //数据帧处理函数
        mod_data_handle(offset, handle);
        offset += rx_value_len;
    }//end while

    rx_in -= offset;
    if (rx_in > 0) {
        my_memcpy((char *) mod_data_process_buf, (const char *) mod_data_process_buf + offset, rx_in);
    }
//    LOGD_DEBUG(TAG_UART, " rx_in=%d", rx_in);//#j调试代码
}

/**
 * @brief  串口通信协议初始化函数
 * @param  Null
 * @return Null
 * @note   在MCU初始化代码中调用该函数
 */
void mod_protocol_init(void) {
//    #error " 请在main函数中添加wifi_protocol_init()完成串口通信协议初始化,并删除该行"
    rx_buf_in = (uint8_t *) mod_uart_rx_buf;
    rx_buf_out = (uint8_t *) mod_uart_rx_buf;

    stop_update_flag = DISABLE; //初始化停止更新标志位(ENABLE:停止一切数据上传  DISABLE:恢复一切数据上传)

#ifndef WIFI_CONTROL_SELF_MODE
    wifi_work_state = WIFI_SATE_UNKNOW;
#endif
}

/* ---------- 1 以下为 模组API 相关函数 ----------  */

utils_err_t reset_dynamic(EventGroupHandle_t event_group) {
    utils_err_t ret;
    if (write_is_dynregmq_to_nvs(event_group, 0) == UTILS_OK) { //将动态注册状态写入NVS
        LOGD_DEBUG(TAG_DYNREGMQ, "write_is_dynregmq_to_nvs success"); //#j调试代码
        ret = UTILS_OK;
    } else {
        LOGE_DEBUG(TAG_DYNREGMQ, "write_is_dynregmq_to_nvs failed"); //错误日志：提示
        ret = UTILS_FAIL; //写入NVS失败，返回错误
    }
    return ret;
}

/* ---------- 1.1 以下为 单通信模组 API 相关函数 ----------  */

/* #API：通信(1/2 发送)：单通信模组 DP上报处理函数  */
/* 说明：
 *  dp_data_set_t *dp_data_set : 包含dp_unit 指针 和 dp_cnt 数量，而 dp_unit 指向包含多个数据点的结构体指针
 *  遍历处理每个数据点，根据数据点类型构造数据，并调用dp_send_common_handle上报数据
 *  不是批量上报，而是循环上报，当前函数处理方式为：一个dp点调用一次dp_send_common_handle进行上报
 * */
uint8_t mod_dp_send_common_handle(dp_data_set_t *dp_data_set, void *handle) {
    LOGD_DEBUG(TAG_API, "mod_dp_send_common_handle started, count=%d", dp_data_set->dp_unit_cnt); //#j调试代码
    uint8_t ret = 0;
    // 静态缓冲区，避免频繁分配和释放栈空间
//    static uint8_t value[256];

    uint8_t value[256];

    // 检查输入参数有效性
    if (dp_data_set == NULL || handle == NULL || dp_data_set->dp_unit_cnt == 0) {
        LOGE_DEBUG("mod_dp_send_common_handle", "Invalid parameters");
        return ret;
    }

    dp_data_set_t dp_data_set_cache = {0};
    copy_dp_data_set(dp_data_set, &dp_data_set_cache);

    // 遍历处理每个数据点
    for (uint8_t i = 0; i < dp_data_set_cache.dp_unit_cnt; i++) {

        uint16_t length = dp_data_set_cache.dp_unit[i].len;
//        uint8_t value[256] = {0}; // 假设最大数据长度为256
//        uint8_t *value = (uint8_t *)malloc(length); // 动态分配内存
        uint8_t type = get_dp_type_by_dpid(dp_data_set_cache.dp_unit[i].dpid);
        uint8_t cache_dpid = dp_data_set_cache.dp_unit[i].dpid;

        // 检查当前数据点有效性
        if (dp_data_set_cache.dp_unit[i].dpid == 0) {
            LOGE_DEBUG(TAG_API, "Invalid dpid at index %d", i);
            continue;
        }


        // 根据数据点类型构造数据
        switch (type) {
            case DP_TYPE_BOOL:
                value[0] = dp_data_set_cache.dp_unit[i].value.bool_data;
                break;

            case DP_TYPE_VALUE:
                value[0] = (dp_data_set_cache.dp_unit[i].value.value_data >> 24) & 0xFF; // 高字节
                value[1] = (dp_data_set_cache.dp_unit[i].value.value_data >> 16) & 0xFF;
                value[2] = (dp_data_set_cache.dp_unit[i].value.value_data >> 8) & 0xFF;
                value[3] = dp_data_set_cache.dp_unit[i].value.value_data & 0xFF;         // 低字节
                break;

            case DP_TYPE_ENUM:
                value[0] = dp_data_set_cache.dp_unit[i].value.enum_data;
                break;

            case DP_TYPE_BITMAP:
                if (length == 1) {
                    value[0] = dp_data_set_cache.dp_unit[i].value.bitmap_data & 0xFF;
                } else if (length == 2) {
                    value[0] = (dp_data_set_cache.dp_unit[i].value.bitmap_data >> 8) & 0xFF;
                    value[1] = dp_data_set_cache.dp_unit[i].value.bitmap_data & 0xFF;
                } else if (length == 4) {
                    value[0] = (dp_data_set_cache.dp_unit[i].value.bitmap_data >> 24) & 0xFF;
                    value[1] = (dp_data_set_cache.dp_unit[i].value.bitmap_data >> 16) & 0xFF;
                    value[2] = (dp_data_set_cache.dp_unit[i].value.bitmap_data >> 8) & 0xFF;
                    value[3] = dp_data_set_cache.dp_unit[i].value.bitmap_data & 0xFF;
                }
                break;

            case DP_TYPE_STRING:
                for (uint16_t j = 0; j < length; j++) {
                    value[j] = dp_data_set_cache.dp_unit[i].value.string_data[length - 1 - j];
                }
                break;

            case DP_TYPE_RAW:
                for (uint16_t j = 0; j < length; j++) {
                    value[j] = dp_data_set_cache.dp_unit[i].value.raw_data[length - 1 - j];
                }
                break;

            default:
                LOGE_DEBUG(TAG_API, "unknown dp func_type !!! . func_type=%d", type);
                continue;
        }

        // 调用dp_send_common_handle上报数据，执行完成后dp_unit的值会被清空
        ret = dp_send_common_handle(dp_data_set_cache.dp_unit[i].dpid, value, length, handle);
        if (ret == 0) {
            LOGE_DEBUG(TAG_API, "dp_send_common_handle failed for dpid=%d", cache_dpid);
            break;  //错误日志：发生错误时退出循环
        }
//        vTaskDelay(pdMS_TO_TICKS(50));   //延时50毫秒
        LOGI_DEBUG(TAG_API, "dp_send_common_handle success for dpid=%d \n", cache_dpid); //#j调试代码
    }

//    LOGD_DEBUG(TAG_API, "free_mem_dp_unit_contig_pool start"); //#j调试代码
    free_mem_dp_unit_contig_pool(dp_data_set_cache.dp_unit, dp_data_set_cache.dp_unit_cnt);
//    LOGD_DEBUG(TAG_API, "free_mem_dp_unit_contig_pool done"); //#j调试代码
    return ret;
}

/* #API：重置wifii ，进入blufi配网模式  */
uint8_t mod_blufi_wifi_reset_handle(void) {
    LOGD_DEBUG(TAG_API, "mod_blufi_wifi_reset_handle started, blufi_start_bit=%d", BLUFI_START_BIT); //#j调试代码
    uint8_t ret = 0;
    xEventGroupSetBits(s_func_evt_grp, BLUFI_START_BIT);
//    g_blufi_states = TRUE; //蓝牙配网状态 ，false: blufi已关闭 true:blufi配网进行中

    if (ESP_OK == send_net_status_to_queue(WIFI_FAST_PROVISIONING)) //发送网络状态触发的队列消息
    {
//        mod_uart_write_frame(WIFI_RESET_CMD, MCU_TX_VER, 0); //发送重置wifi成功，模组进入BLUFI配网状态
        ret = 1; //成功
    } else {
        ESP_LOGE(TAG_UART, "send_net_status_to_queue failed"); //错误日志：提示
    }
    return ret;
}

/* #API：更新 运行时数据点单元表中 数据点的数值*/
void mod_update_dp_entry_by_dds(dp_data_set_t *dp_data_set) {
    LOGD_DEBUG(TAG_API, "mod_update_dp_entry_by_dds started, count=%d", dp_data_set->dp_unit_cnt); //#j调试代码
    if (dp_data_set == NULL || dp_data_set->dp_unit_cnt == 0) {
        return;
    }

    for (uint8_t i = 0; i < dp_data_set->dp_unit_cnt; i++) {
        // 调用更新函数
        update_dp_entry_by_dpid((dp_entry_t *) &dp_data_set->dp_unit[i]);
//        LOGD_DEBUG(TAG_API, "mod_update_dp_entry_by_dds dpid=%d done", dp_data_set->dp_unit[i].dpid); //#j调试代码
    }
}

/* #API：获取运行时数据点单元表中指定 DPID 的数据点单元 */
dp_entry_t mod_get_dp_entry_by_dpid(uint8_t dpid) {
    LOGD_DEBUG(TAG_API, "mod_get_dp_entry_by_dpid started, dpid=%d", dpid); //#j调试代码
    dp_entry_t empty_entry = {0}; // 定义一个空的 dp_entry_t 作为默认返回值

    if (dpid == 0) {
        return empty_entry; // 如果 dpid 为 0，返回空的 dp_entry_t
    }

    dp_entry_t *dp_entry = get_dp_entry_by_dpid(dpid, g_dp_entry, g_dp_entry_cnt); // 获取运行时数据点单元表
    if (dp_entry != NULL) {
        return *dp_entry; // 返回副本数据
    } else {
        return empty_entry; // 如果未找到，返回空的 dp_entry_t
    }
}

/* ---------- 1.1 以上为 单通信模组 API 相关函数 ----------  */
/* ---------- 1.2 以下为 MCU/SOC+通信模组 API 相关函数 ----------  */

/* ---------- 1.2 以上为 MCU/SOC+通信模组 API 相关函数 ----------  */
/* ---------- 1 以上为 模组 API 相关函数 ----------  */
#ifdef SUPPORT_GREEN_TIME
/**
 * @brief  MCU获取格林时间
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_get_green_time(void)
{
    wifi_uart_write_frame(GET_ONLINE_TIME_CMD, MCU_TX_VER, 0);
}
#endif

#ifdef SUPPORT_MCU_RTC_CHECK

/**
 * @brief  MCU获取系统时间,用于校对本地时钟
 * @param  Null
 * @return Null
 * @note   MCU主动调用完成后在mcu_write_rtctime函数内校对rtc时钟
 */
void mcu_get_system_time(void) {
    wifi_uart_write_frame(GET_LOCAL_TIME_CMD, MCU_TX_VER, 0);
}

#endif


#ifdef WIFI_TEST_ENABLE

/**
 * @brief  mcu发起wifi功能测试
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_start_wifitest(void) {
    mod_uart_write_frame(WIFI_TEST_CMD, MCU_TX_VER, 0);
}

#endif

#ifdef WIFI_HEARTSTOP_ENABLE
/**
 * @brief  通知WIFI模组关闭心跳
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void wifi_heart_stop(void)
{
    wifi_uart_write_frame(HEAT_BEAT_STOP, MCU_TX_VER, 0);
}
#endif

#ifdef GET_WIFI_STATUS_ENABLE
/**
 * @brief  获取当前wifi联网状态
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_get_wifi_connect_status(void)
{
    wifi_uart_write_frame(GET_WIFI_STATUS_CMD, MCU_TX_VER, 0);
}
#endif

#ifdef WIFI_STREAM_ENABLE
/**
 * @brief  流服务发送
 * @param[in] {id} ID号
 * @param[in] {buffer} 发送包的地址
 * @param[in] {buf_len} 发送包长度
 * @return 流服务传输结果
 * -           0(ERROR): 失败
 * -           1(SUCCESS): 成功
 * @note   MCU需要自行实现该功能
 */
uint8_t stream_trans_send(unsigned int id, uint8_t *buffer, uint32_t buf_len)
{
    uint32_t map_offset = 0;
    unsigned int pack_num = 0;
    unsigned int rest_length = 0;

    if(stop_update_flag == ENABLE)
        return ERROR;

    pack_num = buf_len / STREM_PACK_LEN;
    rest_length = buf_len - pack_num * STREM_PACK_LEN;
    if (rest_length > 0) {
        pack_num++;
    }

    int this_len = STREM_PACK_LEN;
    for (int cnt = 0; cnt < pack_num; cnt++,map_offset += this_len) {
        if (cnt == pack_num - 1 && rest_length > 0) {
            this_len = rest_length;
        }else {
            this_len = STREM_PACK_LEN;
        }

        if(ERROR == stream_trans(id, map_offset, buffer + map_offset, this_len)) {
            //mcu正在升级中，不可以进行流服务传输
            //printf("is upgrade\n");
            return ERROR;
        }

#error "请根据提示，自行完善流服务发送代码，完成后请删除该行"
        /*  如果MCU可以使用多进程或多线程，可以将此函数放在一个单独的进程或线程里执行，并打开下面所示的代码  */
        /*
        while(0xff == stream_status); //等待模组回复

        if(0x00 != stream_status) {
            //失败  可在 stream_trans_send_result 函数中查看错误码
            return ERROR;
        }
        */

        /*  如果MCU不支持多进程或多线程，使用此函数时每次只发一包（数据长度不大于STREM_PACK_LEN），
        发送完之后在 stream_trans_send_result 函数中处理模组返回的结果，发送成功时再次调用此函数发送下一包，注意包偏移要增加  */
    }

    return SUCCESS;
}

/**
 * @brief  多地图流服务发送
 * @param[in] {id} 地图流服务会话ID
 * @param[in] {sub_id} 子地图ID
 * @param[in] {sub_id_pro_mode} 子地图ID数据处理方式
 * @ref       0x00: 继续累加
 * @ref       0x01: 清除上传的数据
 * @param[in] {buffer} 数据包发送的地址
 * @param[in] {buf_len} 数据包发送的长度
 * @return 流服务传输结果
 * -           0(ERROR): 失败
 * -           1(SUCCESS): 成功
 * @note   MCU需要自行实现该功能
 */
uint8_t maps_stream_trans_send(unsigned int id, uint8_t sub_id, uint8_t sub_id_pro_mode, uint8_t *buffer, uint32_t buf_len)
{
    uint32_t map_offset = 0;
    unsigned int pack_num = 0;
    unsigned int rest_length = 0;
    uint8_t pro_ver = 0; //地图服务协议版本 默认为0

    if(stop_update_flag == ENABLE)
        return SUCCESS;

    pack_num = buf_len / STREM_PACK_LEN;
    rest_length = buf_len - pack_num * STREM_PACK_LEN;
    if (rest_length > 0) {
        pack_num++;
    }

    int this_len = STREM_PACK_LEN;
    for (int cnt = 0; cnt < pack_num; cnt++,map_offset += this_len) {
        if (cnt == pack_num - 1 && rest_length > 0) {
            this_len = rest_length;
        }else {
            this_len = STREM_PACK_LEN;
        }

        if(ERROR == maps_stream_trans(pro_ver, id, sub_id, sub_id_pro_mode, map_offset, buffer + map_offset, this_len)) {
            //mcu正在升级中，不可以进行流服务传输
            //printf("is upgrade\n");
            return ERROR;
        }

#error "请根据提示，自行完善流服务发送代码，完成后请删除该行"
        /*  如果MCU可以使用多进程或多线程，可以将此函数放在一个单独的进程或线程里执行，并打开下面所示的代码  */
        /*
        while(0xff == maps_stream_status); //等待模组回复

        if(0x00 != maps_stream_status) {
            //失败  可在 maps_stream_trans_send_result 函数中查看错误码
            return ERROR;
        }
        */

        /*  如果MCU不支持多进程或多线程，使用此函数时每次只发一包（数据长度不大于STREM_PACK_LEN），
        发送完之后在 maps_stream_trans_send_result 函数中处理模组返回的结果，发送成功时再次调用此函数发送下一包，注意包偏移要增加  */
    }

    return SUCCESS;
}
#endif

#ifdef WIFI_CONNECT_TEST_ENABLE
/**
 * @brief  mcu发起wifi功能测试(连接指定路由)
 * @param[in] {ssid_buf} 存放路由器名称字符串数据的地址(ssid长度最大支持32个字节)
 * @param[in] {passwd_buffer} 存放路由器名称字符串数据的地址(passwd长度最大支持64个字节)
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_start_connect_wifitest(uint8_t *ssid_buf,uint8_t *passwd_buffer)
{
    uint16_t send_len = 0;

    if( my_strlen(ssid_buf) > 32 || my_strlen(passwd_buffer) > 64) {
        //printf("ssid_buf or passwd_buffer is too long!");
        return;
    }

    send_len = set_wifi_uart_buffer(send_len, "{\"ssid\":\"", my_strlen("{\"ssid\":\""));
    send_len = set_wifi_uart_buffer(send_len,ssid_buf,my_strlen(ssid_buf));
    send_len = set_wifi_uart_buffer(send_len, "\",\"password\":\"", my_strlen("\",\"password\":\""));
    send_len = set_wifi_uart_buffer(send_len,passwd_buffer,my_strlen(passwd_buffer));
    send_len = set_wifi_uart_buffer(send_len, "\"}", my_strlen("\"}"));

    wifi_uart_write_frame(WIFI_CONNECT_TEST_CMD, MCU_TX_VER, send_len);
}
#endif

#ifdef GET_MODULE_MAC_ENABLE
/**
 * @brief  获取模组MAC
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_get_module_mac(void)
{
    wifi_uart_write_frame(GET_MAC_CMD, MCU_TX_VER, 0);
}
#endif

#ifdef IR_TX_RX_TEST_ENABLE
/**
 * @brief  mcu发起红外进入收发产测
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_start_ir_test(void)
{
    wifi_uart_write_frame(IR_TX_RX_TEST_CMD, MCU_TX_VER, 0);
}
#endif

#ifdef MODULE_EXPANDING_SERVICE_ENABLE
/**
 * @brief  打开模组时间服务通知
 * @param[in] {time_type} 时间类型
 * @ref       0x00: 格林时间
 * @ref       0x01: 本地时间
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void open_module_time_serve(uint8_t time_type)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, 0x01);
    send_len = set_wifi_uart_byte(send_len, time_type);
    wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  主动请求天气服务数据
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void request_weather_serve(void)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, 0x03);
    wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  打开模组重置状态通知
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void open_module_reset_state_serve(void)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, 0x04);
    wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
}
#endif

#ifdef BLE_RELATED_FUNCTION_ENABLE
/**
 * @brief  mcu发起蓝牙功能性测试（扫描指定蓝牙信标）
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void mcu_start_BLE_test(void)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, 0x01);
    wifi_uart_write_frame(BLE_TEST_CMD, MCU_TX_VER, send_len);
}
#endif

#ifdef VOICE_MODULE_PROTOCOL_ENABLE
/**
 * @brief  获取语音状态码
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void get_voice_state(void)
{
    wifi_uart_write_frame(GET_VOICE_STATE_CMD, MCU_TX_VER, 0);
}

/**
 * @brief  MIC静音设置
 * @param[in] {set_val} 静音设置值
 * @ref       0x00: mic开启
 * @ref       0x01: mic静音
 * @ref       0xA0: 查询静音状态
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void set_voice_MIC_silence(uint8_t set_val)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, set_val);
    wifi_uart_write_frame(MIC_SILENCE_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  speaker音量设置
 * @param[in] {set_val} 音量设置值
 * @ref       0~10: 音量范围
 * @ref       0xA0: 查询音量值
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void set_speaker_voice(uint8_t set_val)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, set_val);
    wifi_uart_write_frame(SET_SPEAKER_VOLUME_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  音频产测
 * @param[in] {set_val} 音频产测值
 * @ref       0x00: 关闭音频产测
 * @ref       0x01: mic1音频环路测试
 * @ref       0x02: mic2音频环路测试
 * @ref       0xA0: 查询当前产测状态
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void voice_test(uint8_t test_val)
{
    uint16_t send_len = 0;
    send_len = set_wifi_uart_byte(send_len, test_val);
    wifi_uart_write_frame(VOICE_TEST_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  唤醒产测
 * @param  Null
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void voice_awaken_test(void)
{
    wifi_uart_write_frame(VOICE_AWAKEN_TEST_CMD, MCU_TX_VER, 0);
}

/**
 * @brief  语音模组MCU功能设置
 * @param[in] {play} 播放/暂停功能 1(播放) / 0(暂停)
 * @param[in] {bt_play} 蓝牙开关功能 1(开) / 0(关)
 * @return Null
 * @note   MCU需要自行调用该功能
 */
void voice_mcu_fun_set(uint8_t play, uint8_t bt_play)
{
    uint16_t send_len = 0;
    uint8_t str[50];
    
    //MCU设置暂仅支持”播放/暂停” ”蓝牙开关”
    
    sprintf((char*)str,"{\"play\"=%s,\"bt_play\"=%s}", play?"true":"false", bt_play?"true":"false");
    
    send_len = set_wifi_uart_byte(send_len, 0x00);
    send_len = set_wifi_uart_buffer(send_len, str, my_strlen(str));
    wifi_uart_write_frame(VOICE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
}
#endif


