/**********************************Copyright (c)**********************************
**                       版权所有 (C), 2015-2020, intelligent iot
**
**                             intelligent iot
**
*********************************************************************************/
/**
 * @file    protocol.c
 * @author  intelligent iot
 * @version v1.0.0
 * @date    2024.7.23
 * @brief                
 *                       *******非常重要，一定要看哦！！！********
 *          1. 用户在此文件中实现数据下发/上报功能
 *          2. DP的ID/TYPE及数据处理函数都需要用户按照实际定义实现
 *          3. 当开始某些宏定义后需要用户实现代码的函数内部有#err提示,完成函数后请删除该#err
 */

/******************************************************************************
                                说明
1:模组在mod_uart_task任务while中调用mod_api.c内的mod_uart_service()函数
2:程序正常初始化完成后,建议不进行关串口中断,如必须关中断,关中断时间必须短,关中断会引起串口数据包丢失
3:请勿在中断/定时器中断内调用上报函数
******************************************************************************/

#include "bo_dm_api.h"
#include "core_mqtt.h"
#include "core_sdk.h"
#include "dm_private.h"
#include "mem_pool.h"
#include "rtc.h"
#include "wifi.h"
#include <sys/errno.h>

#ifdef WEATHER_ENABLE
/**
 * @var    weather_choose
 * @brief  天气数据参数选择数组
 * @note   用户可以自定义需要的参数，注释或者取消注释即可，注意更改
 */
const char *weather_choose[WEATHER_CHOOSE_CNT] = {
    "temp",
    "humidity",
    "condition",
    "pm25",
    /*"pressure",
    "realFeel",
    "uvi",
    "tips",
    "windDir",
    "windLevel",
    "windSpeed",
    "sunRise",
    "sunSet",
    "aqi",
    "so2 ",
    "rank",
    "pm10",
    "o3",
    "no2",
    "co",
    "conditionNum",*/
};
#endif

/******************************************************************************
                              第一步:初始化
1:在需要使用到wifi相关文件的文件中include "wifi.h"
2:在模组初始化中调用mod_api.c文件中的wifi_protocol_init()函数
3:将模组串口单字节发送函数填入protocol.c文件中uart_transmit_output函数内,并删除#error
4:在模组串口接收函数中调用mod_api.c文件内的uart_receive_input函数,并将接收到的字节作为参数传入
5:模组mod_uart_task任务中调用mod_api.c文件内的mod_uart_service)函数
******************************************************************************/

/******************************************************************************
                        1:dp数据点序列类型对照表
******************************************************************************/

// 数据点映射表（全局变量），每个元素包含：dpid、数据类型、数据点名称（键名）、功能类型、数据传输类型，33个DP：2服务标识属性 19属性 5事件标识属性 5事件 2服务
const dp_mapping_t g_dp_mapping[] = {
        {DPID_PMP_ST,           DP_TYPE_BOOL,  "pmp_st",           DP_FUNC_TYPE_SRV_IDENT_PROP, DP_TRANSFER_TYPE_RW},                   //水泵状态，布尔类型
        {DPID_HT_ST,            DP_TYPE_BOOL,  "ht_st",            DP_FUNC_TYPE_SRV_IDENT_PROP, DP_TRANSFER_TYPE_RW},                         //即热状态，布尔类型
        {DPID_SET_TMP,          DP_TYPE_VALUE, "set_tmp",          DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                       //设定温度，数值类型
        {DPID_CUR_TMP,          DP_TYPE_VALUE, "cur_tmp",          DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RO},                      //当前温度，数值类型
        {DPID_WORK_DLY,         DP_TYPE_VALUE, "work_dly",         DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                   //工作延时，数值类型
        {DPID_FLOW_T_MAX,       DP_TYPE_VALUE, "flow_t_max",       DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},               //最大流量时间，数值类型
        {DPID_FLOW_T_MIN,       DP_TYPE_VALUE, "flow_t_min",       DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                 //最小流量时间，数值类型
        {DPID_T1_ST,            DP_TYPE_VALUE, "t1_st",            DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                               //时间段1开始，数值类型
        {DPID_T1_ED,            DP_TYPE_VALUE, "t1_ed",            DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                             //时间段1结束，数值类型
        {DPID_T2_ST,            DP_TYPE_VALUE, "t2_st",            DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                               //时间段2开始，数值类型
        {DPID_T2_ED,            DP_TYPE_VALUE, "t2_ed",            DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                             //时间段2结束，数值类型
        {DPID_T3_ST,            DP_TYPE_VALUE, "t3_st",            DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                               //时间段3开始，数值类型
        {DPID_T3_ED,            DP_TYPE_VALUE, "t3_ed",            DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                             //时间段3结束，数值类型
        {DPID_TMR_SW,           DP_TYPE_BOOL,  "tmr_sw",           DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                        //自检保护开关，布尔类型
        {DPID_WS_PROT_SW,       DP_TYPE_BOOL,  "ws_prot_sw",       DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                //缺水保护开关，布尔类型
        {DPID_AF_PROT_SW,       DP_TYPE_BOOL,  "af_prot_sw",       DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                  //低温保护开关，布尔类型
        {DPID_SELF_CHK_PROT_SW, DP_TYPE_BOOL,  "self_chk_prot_sw", DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},       //超时保护开关，布尔类型
        {DPID_SYS_MD,           DP_TYPE_ENUM,  "sys_md",           DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                       //系统模式，枚举类型
        {DPID_INTV_T,           DP_TYPE_VALUE, "intv_t",           DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                             //间隔时间，数值类型
        {DPID_WS_ST,            DP_TYPE_BOOL,  "ws_st",            DP_FUNC_TYPE_EVT_IDENT_PROP, DP_TRANSFER_TYPE_RO},                       //缺水状态，布尔类型
        {DPID_LT_ST,            DP_TYPE_BOOL,  "lt_st",            DP_FUNC_TYPE_EVT_IDENT_PROP, DP_TRANSFER_TYPE_RO},                           //低温状态，布尔类型
        {DPID_OT_ST,            DP_TYPE_BOOL,  "ot_st",            DP_FUNC_TYPE_EVT_IDENT_PROP, DP_TRANSFER_TYPE_RO},                        //超时状态，布尔类型
        {DPID_DEV_ST,           DP_TYPE_BOOL,  "dev_st",           DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                           //设备状态，布尔类型
        {DPID_FS_FLT_ST,        DP_TYPE_BOOL,  "fs_flt_st",        DP_FUNC_TYPE_EVT_IDENT_PROP, DP_TRANSFER_TYPE_RO},                       //流量开关故障状态，布尔类型
        {DPID_T_FLT_ST,         DP_TYPE_BOOL,  "t_flt_st",         DP_FUNC_TYPE_EVT_IDENT_PROP, DP_TRANSFER_TYPE_RO},                        //温感故障状态，布尔类型
        {DPID_SC_DUR,           DP_TYPE_VALUE, "sc_dur",           DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                           //自检运行时长，数值类型
        {DPID_TO_DUR,           DP_TYPE_VALUE, "to_dur",           DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RW},                          //超时运行时长，数值类型
        {DPID_PMP_SPD,          DP_TYPE_VALUE, "pmp_spd",          DP_FUNC_TYPE_PROPERTY,       DP_TRANSFER_TYPE_RO},                     //水泵转速，数值类型
        {DPID_WS_EVT,           DP_TYPE_BOOL,  "ws_evt",           DP_FUNC_TYPE_EVENT,          DP_TRANSFER_TYPE_RO},                                 //缺水事件，布尔类型
        {DPID_LT_EVT,           DP_TYPE_BOOL,  "lt_evt",           DP_FUNC_TYPE_EVENT,          DP_TRANSFER_TYPE_RO},                                    //低温事件，布尔类型
        {DPID_OT_EVT,           DP_TYPE_BOOL,  "ot_evt",           DP_FUNC_TYPE_EVENT,          DP_TRANSFER_TYPE_RO},                                   //超时事件，布尔类型
        {DPID_FS_FLT_EVT,       DP_TYPE_BOOL,  "fs_flt_evt",       DP_FUNC_TYPE_EVENT,          DP_TRANSFER_TYPE_RO},                               //流量开关故障事件，布尔类型
        {DPID_T_FLT_EVT,        DP_TYPE_BOOL,  "t_flt_evt",        DP_FUNC_TYPE_EVENT,          DP_TRANSFER_TYPE_RO},                                //温感故障事件，布尔类型
        {DPID_ST_PMP_SRV,       DP_TYPE_BOOL,  "st_pmp_srv",       DP_FUNC_TYPE_SERVICE,        DP_TRANSFER_TYPE_WO},                     //启泵服务，布尔类型
        {DPID_ONE_CLK_HT_SRV,   DP_TYPE_BOOL,  "one_clk_ht_srv",   DP_FUNC_TYPE_SERVICE,        DP_TRANSFER_TYPE_WO}                //一键即热服务，布尔类型
};

const uint8_t g_dp_mapping_cnt = sizeof(g_dp_mapping) / sizeof(g_dp_mapping[0]); // 数据点映射表中元素数量，表示数据点名称与对应的 DPID数组的映射数量

// 数据点数值表（全局变量，出厂原始默认值），每个元素包含：dpid、数据点值
const dp_value_t g_dp_value[] = {
        {DPID_PMP_ST, .value.bool_data = 1},       // 水泵状态，布尔类型
        {DPID_HT_ST, .value.bool_data = 1},       // 即热状态，布尔类型
        {DPID_SET_TMP, .value.value_data = 45},   // 设定温度，摄氏度，数值类型
        {DPID_CUR_TMP, .value.value_data = 31},   // 当前温度，摄氏度，数值类型
        {DPID_WORK_DLY, .value.value_data = 120}, // 工作延时，秒，数值类型
        {DPID_FLOW_T_MAX, .value.value_data = 7}, // 最大流量时间，秒，数值类型
        {DPID_FLOW_T_MIN, .value.value_data = 3}, // 最小流量时间，秒，数值类型
        {DPID_T1_ST, .value.value_data = 1536},   // 时间段1开始，秒，数值类型
        {DPID_T1_ED, .value.value_data = 2048},   // 时间段1结束，秒，数值类型
        {DPID_T2_ST, .value.value_data = 2846},   // 时间段2开始，秒，数值类型
        {DPID_T2_ED, .value.value_data = 3102},   // 时间段2结束，秒，数值类型
        {DPID_T3_ST, .value.value_data = 4608},   // 时间段3开始，秒，数值类型
        {DPID_T3_ED, .value.value_data = 5947},   // 时间段3结束，秒，数值类型
        {DPID_TMR_SW, .value.bool_data = 1},      // 自检保护开关，布尔类型
        {DPID_WS_PROT_SW, .value.bool_data = 1},  // 缺水保护开关，布尔类型
        {DPID_AF_PROT_SW, .value.bool_data = 1},  // 低温保护开关，布尔类型
        {DPID_SELF_CHK_PROT_SW, .value.bool_data = 1}, // 超时保护开关，布尔类型
        {DPID_SYS_MD, .value.value_data = 0},     // 系统模式，枚举类型
        {DPID_INTV_T, .value.value_data = 8},     // 间隔时间，秒，数值类型
        {DPID_WS_ST, .value.bool_data = 0},       // 缺水状态，布尔类型
        {DPID_LT_ST, .value.bool_data = 0},       // 低温状态，布尔类型
        {DPID_OT_ST, .value.bool_data = 0},       // 超时状态，布尔类型
        {DPID_DEV_ST, .value.bool_data = 1},      // 设备状态，布尔类型
        {DPID_FS_FLT_ST, .value.bool_data = 0},   // 流量开关故障状态，布尔类型
        {DPID_T_FLT_ST, .value.bool_data = 0},    // 温感故障状态，布尔类型
        {DPID_SC_DUR, .value.value_data = 10},     // 自检运行时长，秒，数值类型
        {DPID_TO_DUR, .value.value_data = 60},     // 超时运行时长，分钟，数值类型
        {DPID_PMP_SPD, .value.value_data = 30}    // 水泵转速，百分比，数值类型
};
const uint8_t g_dp_value_cnt = sizeof(g_dp_value) / sizeof(g_dp_value[0]); // 数据点数值表中元素数量，表示数据点名称与对应的 DPID 数组的映射数量

#define G_DP_ENTRY_CNT (sizeof(g_dp_value) / sizeof(g_dp_value[0])) // 运行时数据点单元表中元素数量，表示数据点名称与对应的 DPID 数组的映射数量


// 运行时数据点单元表（全局变量），每个元素包含：dpid、数值长度、数据点值
dp_entry_t g_dp_entry[G_DP_ENTRY_CNT];
const uint8_t g_dp_entry_cnt = g_dp_value_cnt; // 运行时数据点单元表中元素数量，表示数据点名称与对应的 DPID 数组的映射数量
SemaphoreHandle_t g_dp_entry_mutex = NULL; // 运行时数据点单元表互斥锁

/* ---------- 本代码段：定义 事件 映射表 ---------- */
//定义“缺水事件、参数映射数组”：缺水事件对应哪些参数的dpid，当前ws_evt事件，包含参数：缺水状态
const uint8_t ws_evt[] = {DPID_WS_ST};
//const uint8_t ws_evt[] = {DPID_WS_ST, DPID_CUR_TMP}; //测试使用：临时，包含参数：缺水状态、当前温度
//定义“低温事件、参数映射数组”：低温报警事件对应哪些参数的dpid，当前lt_evt事件，包含参数：低温状态
const uint8_t lt_evt[] = {DPID_LT_ST};
//定义“超时事件、参数映射数组”：超时事件对应哪些参数的dpid，当前ot_evt事件，包含参数：超时状态
const uint8_t ot_evt[] = {DPID_OT_ST};
//定义“流量开关故障事件、参数映射数组”：流量开关故障事件对应哪些参数的dpid，当前fs_flt_evt事件，包含参数：流量开关故障状态
const uint8_t fs_flt_evt[] = {DPID_FS_FLT_ST};
//定义“温感故障事件、参数映射数组”：温感故障事件对应哪些参数的dpid，当前t_flt_evt事件，包含参数：温感故障状态
const uint8_t t_flt_evt[] = {DPID_T_FLT_ST};
//定义“事件标识符 - 数据点数组映射表“：包含事件标识符、参数映射数组、dpid数组元素数量
const code_dp_mapping_t g_event_dp_mapping[] = {
        {"ws_evt",     ws_evt,     sizeof(ws_evt) / sizeof(ws_evt[0])},
        {"lt_evt",     lt_evt,     sizeof(lt_evt) / sizeof(lt_evt[0])},
        {"ot_evt",     ot_evt,     sizeof(ot_evt) / sizeof(ot_evt[0])},
        {"fs_flt_evt", fs_flt_evt, sizeof(fs_flt_evt) / sizeof(fs_flt_evt[0])},
        {"t_flt_evt",  t_flt_evt,  sizeof(t_flt_evt) / sizeof(t_flt_evt[0])}
};
// “事件标识符 - 数据点数组映射表” 的元素数量，表示事件名称与对应的 DPID 数组的映射数量
const uint8_t g_event_dp_mapping_cnt = sizeof(g_event_dp_mapping) / sizeof(g_event_dp_mapping[0]);

/* ---------- 本代码段：定义 服务 映射表 ---------- */
//定义“启泵服务、参数映射数组”：启泵服务对应哪些参数的dpid，当前st_pmp_srv服务，包含参数：水泵状态、设定温度
const uint8_t st_pmp_srv[] = {DPID_PMP_ST};
//const uint8_t st_pmp_srv[] = {DPID_PMP_ST, DPID_SET_TMP, DPID_PMP_SPD, DPID_T1_ST}; //测试使用：临时，包含参数：水泵状态、设定温度、水泵转速、时间段1开始
//定义“一键即热服务、参数映射数组”：即热服务对应哪些参数的dpid，当前one_clk_ht_srv服务，包含参数：即热状态、设定温度
const uint8_t one_clk_ht_srv[] = {DPID_HT_ST,};
//定义“服务标识符 - 数据点数组映射表“：包含服务标识符、参数映射数组、数组元素数量
const code_dp_mapping_t g_service_dp_mapping[] = {
        {"st_pmp_srv",     st_pmp_srv,     sizeof(st_pmp_srv) / sizeof(st_pmp_srv[0])},
        {"one_clk_ht_srv", one_clk_ht_srv, sizeof(one_clk_ht_srv) / sizeof(one_clk_ht_srv[0])}
};
//“服务标识符 - 数据点数组映射表”中元素数量，表示服务名称与对应的 DPID 数组的映射数量
const uint8_t g_service_dp_mapping_cnt = sizeof(g_service_dp_mapping) / sizeof(g_service_dp_mapping[0]);

//static const char *TAG_PROT = "PROTOCOL";             // 协议相关日志标签

/* ---------- 1 以下为 测试专用代码 ---------- */
#if TEST_TASK_EN
/* --- 1.1 以下为 混合  数据点 的 “运行时数据点单元表“ ---  */
// 测试代码：全部28个 数据点 的 “运行时数据点单元表”，21属性、2服务标识属性、5事件标识属性
dp_entry_t all_28_de[] = {
        {DPID_PMP_ST,           DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 水泵状态，布尔类型
        {DPID_HT_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 即热状态，布尔类型
        {DPID_SET_TMP,          DP_TYPE_VALUE, 4, .value.value_data = 45},  // 设定温度，摄氏度，数值类型
        {DPID_CUR_TMP,          DP_TYPE_VALUE, 4, .value.value_data = 31},  // 当前温度，摄氏度，数值类型
        {DPID_WORK_DLY,         DP_TYPE_VALUE, 4, .value.value_data = 120}, // 工作延时，秒，数值类型
        {DPID_FLOW_T_MAX,       DP_TYPE_VALUE, 4, .value.value_data = 7},   // 最大流量时间，秒，数值类型
        {DPID_FLOW_T_MIN,       DP_TYPE_VALUE, 4, .value.value_data = 3},   // 最小流量时间，秒，数值类型
        {DPID_T1_ST,            DP_TYPE_VALUE, 4, .value.value_data = 1536},// 时间段1开始，秒，数值类型
        {DPID_T1_ED,            DP_TYPE_VALUE, 4, .value.value_data = 2048},// 时间段1结束，秒，数值类型
        {DPID_T2_ST,            DP_TYPE_VALUE, 4, .value.value_data = 2846},// 时间段2开始，秒，数值类型
        {DPID_T2_ED,            DP_TYPE_VALUE, 4, .value.value_data = 3102},// 时间段2结束，秒，数值类型
        {DPID_T3_ST,            DP_TYPE_VALUE, 4, .value.value_data = 4608},// 时间段3开始，秒，数值类型
        {DPID_T3_ED,            DP_TYPE_VALUE, 4, .value.value_data = 5947},// 时间段3结束，秒，数值类型
        {DPID_TMR_SW,           DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 自检保护开关，布尔类型
        {DPID_WS_PROT_SW,       DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 缺水保护开关，布尔类型
        {DPID_AF_PROT_SW,       DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 低温保护开关，布尔类型
        {DPID_SELF_CHK_PROT_SW, DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 超时保护开关，布尔类型
        {DPID_SYS_MD,           DP_TYPE_ENUM,  1, .value.enum_data = 0},    // 系统模式，无单位，枚举类型
        {DPID_INTV_T,           DP_TYPE_VALUE, 4, .value.value_data = 8},   // 间隔时间，秒，数值类型
        {DPID_WS_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 0},    // 缺水状态，布尔类型
        {DPID_LT_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 0},    // 低温状态，布尔类型
        {DPID_OT_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 0},    // 超时状态，布尔类型
        {DPID_DEV_ST,           DP_TYPE_BOOL,  1, .value.bool_data = 1},    // 设备状态，布尔类型
        {DPID_FS_FLT_ST,        DP_TYPE_BOOL,  1, .value.bool_data = 0},    // 流量开关故障状态，布尔类型
        {DPID_T_FLT_ST,         DP_TYPE_BOOL,  1, .value.bool_data = 0},    // 温感故障状态，布尔类型
        {DPID_SC_DUR,           DP_TYPE_VALUE, 4, .value.value_data = 10},  // 自检运行时长，秒，数值类型
        {DPID_TO_DUR,           DP_TYPE_VALUE, 4, .value.value_data = 60},  // 超时运行时长，分钟，数值类型
        {DPID_PMP_SPD,          DP_TYPE_VALUE, 4, .value.value_data = 30}   // 水泵转速，数值类型
};
const uint8_t all_28_de_cnt = sizeof(all_28_de) / sizeof(all_28_de[0]); // 运行时数据点单元表中元素数量，表示数据点名称与对应的

// 测试代码：20个 数据点 的 “运行时数据点单元表“，16属性、2服务标识属性、2事件标识属性
dp_entry_t prop_svr_evt_20_de[] = {
        {DPID_PMP_ST,           DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 水泵状态，布尔类型
        {DPID_HT_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 即热状态，布尔类型
        {DPID_SET_TMP,          DP_TYPE_VALUE, 4, .value.value_data = 45},     // 设定温度，摄氏度，数值类型
        {DPID_CUR_TMP,          DP_TYPE_VALUE, 4, .value.value_data = 31},     // 当前温度，摄氏度，数值类型
        {DPID_WORK_DLY,         DP_TYPE_VALUE, 4, .value.value_data = 120},    // 工作延时，秒，数值类型
        {DPID_FLOW_T_MAX,       DP_TYPE_VALUE, 4, .value.value_data = 7},      // 最大流量时间，秒，数值类型
        {DPID_FLOW_T_MIN,       DP_TYPE_VALUE, 4, .value.value_data = 3},      // 最小流量时间，秒，数值类型
        {DPID_T1_ST,            DP_TYPE_VALUE, 4, .value.value_data = 1536},   // 时间段1开始，秒，数值类型
        {DPID_T1_ED,            DP_TYPE_VALUE, 4, .value.value_data = 2048},   // 时间段1结束，秒，数值类型
        {DPID_T2_ST,            DP_TYPE_VALUE, 4, .value.value_data = 2846},   // 时间段2开始，秒，数值类型
        {DPID_T2_ED,            DP_TYPE_VALUE, 4, .value.value_data = 3102},   // 时间段2结束，秒，数值类型
        {DPID_T3_ST,            DP_TYPE_VALUE, 4, .value.value_data = 4608},   // 时间段3开始，秒，数值类型
        {DPID_T3_ED,            DP_TYPE_VALUE, 4, .value.value_data = 5947},   // 时间段3结束，秒，数值类型
        {DPID_WS_PROT_SW,       DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 缺水保护开关，布尔类型
        {DPID_AF_PROT_SW,       DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 低温保护开关，布尔类型
        {DPID_SELF_CHK_PROT_SW, DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 超时保护开关，布尔类型
        {DPID_SYS_MD,           DP_TYPE_ENUM,  1, .value.enum_data = 0},       // 系统模式，无单位，枚举类型
        {DPID_INTV_T,           DP_TYPE_VALUE, 4, .value.value_data = 8},      // 间隔时间，秒，数值类型
        {DPID_LT_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 0},       // 低温状态，布尔类型
        {DPID_OT_ST,            DP_TYPE_BOOL,  1, .value.bool_data = 0}        // 超时状态，布尔类型
};
const uint8_t prop_svr_evt_20_de_cnt = sizeof(prop_svr_evt_20_de) / sizeof(prop_svr_evt_20_de[0]);

/* --- 1.1 以上为 混合  数据点 的 “运行时数据点单元表“ ---  */
/* --- 1.2 以下为 服务标识属性  数据点 的 “运行时数据点单元表“ ---  */
// 测试代码：1个 数据点 的 “运行时数据点单元表”，1服务标识属性
dp_entry_t svr_1_de[] = {
        {DPID_PMP_ST, DP_TYPE_BOOL, 1, .value.bool_data = 1}    // 水泵状态，布尔类型
};
const uint8_t svr_1_de_cnt = 1;

// 测试代码：2个 数据点 的 “运行时数据点单元表”，2服务标识属性
dp_entry_t svr_2_de[] = {
        {DPID_PMP_ST, DP_TYPE_BOOL, 1, .value.bool_data = 1},   // 水泵状态，布尔类型
        {DPID_HT_ST,  DP_TYPE_BOOL, 1, .value.bool_data = 1}    // 即热状态，布尔类型
};
const uint8_t svr_2_de_cnt = sizeof(svr_2_de) / sizeof(svr_2_de[0]);

/* --- 1.2 以上为 服务标识属性  数据点 的 “运行时数据点单元表“ ---  */
/* --- 1.3 以下为 属性  数据点 的 “运行时数据点单元表“ ---  */
// 测试代码：1个 数据点 的 “运行时数据点单元表”，1属性
dp_entry_t prop_1_de[] = {
        {DPID_SET_TMP, DP_TYPE_VALUE, 4, .value.value_data = 45}          // 设定温度，摄氏度，数值类型
};
const uint8_t prop_1_de_cnt = 1;

// 测试代码：5个 数据点 的 “运行时数据点单元表”，5属性
dp_entry_t prop_5_de[] = {
        {DPID_SET_TMP,    DP_TYPE_VALUE, 4, .value.value_data = 45},         // 设定温度，摄氏度，数值类型
        {DPID_CUR_TMP,    DP_TYPE_VALUE, 4, .value.value_data = 31},       // 当前温度，摄氏度，数值类型
        {DPID_WORK_DLY,   DP_TYPE_VALUE, 4, .value.value_data = 120},     // 工作延时，秒，数值类型
        {DPID_FLOW_T_MIN, DP_TYPE_VALUE, 4, .value.value_data = 3},      // 最小流量时间，秒，数值类型
        {DPID_T1_ST,      DP_TYPE_VALUE, 4, .value.value_data = 1536}   // 时间段1开始，秒，数值类型
};
const uint8_t prop_5_de_cnt = sizeof(prop_5_de) / sizeof(prop_5_de[0]);

// 测试代码：10个 数据点 的 “运行时数据点单元表”，10属性
dp_entry_t prop_10_de[] = {
        {DPID_SET_TMP,    DP_TYPE_VALUE, 4, .value.value_data = 45},     // 设定温度，摄氏度，数值类型
        {DPID_CUR_TMP,    DP_TYPE_VALUE, 4, .value.value_data = 31},     // 当前温度，摄氏度，数值类型
        {DPID_WORK_DLY,   DP_TYPE_VALUE, 4, .value.value_data = 120},    // 工作延时，秒，数值类型
        {DPID_FLOW_T_MAX, DP_TYPE_VALUE, 4, .value.value_data = 7},    // 最大流量时间，秒，数值类型
        {DPID_FLOW_T_MIN, DP_TYPE_VALUE, 4, .value.value_data = 3},    // 最小流量时间，秒，数值类型
        {DPID_T1_ST,      DP_TYPE_VALUE, 4, .value.value_data = 1536},   // 时间段1开始，秒，数值类型
        {DPID_T1_ED,      DP_TYPE_VALUE, 4, .value.value_data = 2048},   // 时间段1结束，秒，数值类型
        {DPID_T2_ST,      DP_TYPE_VALUE, 4, .value.value_data = 2846},     // 时间段2开始，秒，数值类型
        {DPID_T2_ED,      DP_TYPE_VALUE, 4, .value.value_data = 3102},   // 时间段2结束，秒，数值类型
        {DPID_T3_ST,      DP_TYPE_VALUE, 4, .value.value_data = 4608}  // 时间段3开始，秒，数值类型
};
const uint8_t prop_10_de_cnt = sizeof(prop_10_de) / sizeof(prop_10_de[0]);

// 测试代码：19个 数据点 的 “运行时数据点单元表”，19属性（不含服务标识属性、事件标识属性）
dp_entry_t prop_19_de[] = {
        {DPID_SET_TMP,          DP_TYPE_VALUE, 4, .value.value_data = 45},     // 设定温度，摄氏度，数值类型
        {DPID_CUR_TMP,          DP_TYPE_VALUE, 4, .value.value_data = 31},     // 当前温度，摄氏度，数值类型
        {DPID_WORK_DLY,         DP_TYPE_VALUE, 4, .value.value_data = 120},    // 工作延时，秒，数值类型
        {DPID_FLOW_T_MAX,       DP_TYPE_VALUE, 4, .value.value_data = 7},      // 最大流量时间，秒，数值类型
        {DPID_FLOW_T_MIN,       DP_TYPE_VALUE, 4, .value.value_data = 3},      // 最小流量时间，秒，数值类型
        {DPID_T1_ST,            DP_TYPE_VALUE, 4, .value.value_data = 1536},   // 时间段1开始，秒，数值类型
        {DPID_T1_ED,            DP_TYPE_VALUE, 4, .value.value_data = 2048},   // 时间段1结束，秒，数值类型
        {DPID_T2_ST,            DP_TYPE_VALUE, 4, .value.value_data = 2846},   // 时间段2开始，秒，数值类型
        {DPID_T2_ED,            DP_TYPE_VALUE, 4, .value.value_data = 3102},   // 时间段2结束，秒，数值类型
        {DPID_T3_ST,            DP_TYPE_VALUE, 4, .value.value_data = 4608},   // 时间段3开始，秒，数值类型
        {DPID_T3_ED,            DP_TYPE_VALUE, 4, .value.value_data = 5947},   // 时间段3结束，秒，数值类型
        {DPID_TMR_SW,           DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 自检保护开关，布尔类型
        {DPID_WS_PROT_SW,       DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 缺水保护开关，布尔类型
        {DPID_AF_PROT_SW,       DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 低温保护开关，布尔类型
        {DPID_SELF_CHK_PROT_SW, DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 超时保护开关，布尔类型
        {DPID_SYS_MD,           DP_TYPE_ENUM,  1, .value.enum_data = 0},       // 系统模式，无单位，枚举类型
        {DPID_INTV_T,           DP_TYPE_VALUE, 4, .value.value_data = 8},      // 间隔时间，秒，数值类型
        {DPID_DEV_ST,           DP_TYPE_BOOL,  1, .value.bool_data = 1},       // 设备状态，布尔类型
        {DPID_PMP_SPD,          DP_TYPE_VALUE, 4, .value.value_data = 30}      // 水泵转速，数值类型
};
const uint8_t prop_19_de_cnt = sizeof(prop_19_de) / sizeof(prop_19_de[0]);
/* --- 1.3 以上为 属性  数据点 的 “运行时数据点单元表“ ---  */
/* --- 1.4 以下为 事件标识属性 数据点 的 “运行时数据点单元表“ ---  */
// 测试代码：1个 数据点 的 “运行时数据点单元表”，1事件标识属性
dp_entry_t evt_1_de[] = {
        {DPID_LT_ST, DP_TYPE_BOOL, 1, .value.bool_data = 1}       // 缺水状态，布尔类型
};
const uint8_t evt_1_de_cnt = sizeof(evt_1_de) / sizeof(evt_1_de[0]);

// 测试代码：2个 数据点 的 “运行时数据点单元表”，2事件标识属性
dp_entry_t evt_2_de[] = {
        {DPID_LT_ST, DP_TYPE_BOOL, 1, .value.bool_data = 1},       // 低温状态，布尔类型
        {DPID_OT_ST, DP_TYPE_BOOL, 1, .value.bool_data = 1}        // 超时状态，布尔类型
};
const uint8_t evt_2_de_cnt = sizeof(evt_2_de) / sizeof(evt_2_de[0]);

// 测试代码：5个 数据点 的 “运行时数据点单元表”，5事件标识属性 1个附加属性
dp_entry_t evt_5_de[] = {
        {DPID_WS_ST,     DP_TYPE_BOOL,  1, .value.bool_data = 0},       // 缺水状态，布尔类型
        {DPID_CUR_TMP,   DP_TYPE_VALUE, 4, .value.value_data = 31},      // 当前温度，摄氏度，数值类型
        {DPID_LT_ST,     DP_TYPE_BOOL,  1, .value.bool_data = 0},       // 低温状态，布尔类型
        {DPID_OT_ST,     DP_TYPE_BOOL,  1, .value.bool_data = 0},       // 超时状态，布尔类型
        {DPID_FS_FLT_ST, DP_TYPE_BOOL,  1, .value.bool_data = 0},       // 流量开关故障状态，布尔类型
        {DPID_T_FLT_ST,  DP_TYPE_BOOL,  1, .value.bool_data = 0}        // 温感故障状态，布尔类型
};
const uint8_t evt_5_de_cnt = sizeof(evt_5_de) / sizeof(evt_5_de[0]);

// 测试代码：2个 数据点 的 “运行时数据点单元表”，1事件标识属性 1个附加属性
dp_entry_t evt_prop_2_de[] = {
        {DPID_WS_ST,   DP_TYPE_BOOL,  1, .value.bool_data = 1},        // 缺水状态，布尔类型
        {DPID_CUR_TMP, DP_TYPE_VALUE, 4, .value.value_data = 31}      // 当前温度，摄氏度，数值类型
};
const uint8_t evt_prop_2_de_cnt = 2;
/* --- 1.4 以上为 事件标识属性 数据点 的 “运行时数据点单元表“ ---  */
#endif
/* ---------- 1 以上为 测试专用代码 ---------- */

/******************************************************************************
                           2:串口单字节发送函数
将模组串口发送函数填入该函数内,并将接收到的数据作为参数传入串口发送函数
******************************************************************************/

/**
 * @brief  串口发送数据
 * @param[in] {value} 串口要发送的1字节数据
 * @return Null
 */
void uart_transmit_output(unsigned char value) {
//    #error "请将模组串口发送函数填入该函数,并删除该行"
//    HAL_UART_Transmit_DMA(&huart1,&value,sizeof value);
//    LOGD_DEBUG(TAG_UART,"uart_transmit_output=%02X",value); //#j调试代码
//    HAL_Delay(10);
//    int uart_write_bytes(uart_port_t uart_num, const void *src, size_t size)
    uart_write_bytes(UART_NUM_1, &value, 1);

// 运行时数据点单元表（全局变量），每个元素包含：dpid、数值长度、数据点值
dp_entry_t g_dp_entry[G_DP_ENTRY_CNT];
const uint8_t g_dp_entry_cnt = g_dp_value_cnt; // 运行时数据点单元表中元素数量，表示数据点名称与对应的 DPID 数组的映射数量
SemaphoreHandle_t g_dp_entry_mutex = NULL; // 运行时数据点单元表互斥锁

/*
    //Example:
    extern void Uart_PutChar(unsigned char value);
    Uart_PutChar(value);	                                //串口发送函数
*/
}

/* ---------- 2 以下DP操作的相关函数 ---------- */
/* @brief   属性上报 所有数据点 实现APP和设备数据同步（ 仅在使用“单通信模组”实现功能时使用，如果使用“MCU/SOC+通信模组”方式，此函数功能由 设备mcu 实现）*/
void all_property_report(void *handle) {

//    #error "请在此处理可下发可上报数据及只上报数据示例,处理完成后删除该行"
/*
    mod_dp_bool_send(DPID_PMP_ST, 1); //BOOL型数据消息发布;
    mod_dp_fault_send(DPID_FAULT, 0xFFFFFFF1); //故障型消息发布;
    mod_dp_value_send(DPID_CUR_CURRENT, 0x00000012); //VALUE型数据上报;
    mod_dp_value_send(DPID_CUR_VOLTAGE, 0x000000DC); //VALUE型数据上报;
    mod_dp_value_send(DPID_CUR_POWER, 0x00000869); //VALUE型数据上报;
    mod_dp_value_send(DPID_WATER_PRESSURE, 0x00000029); //VALUE型数据上报;
    mod_dp_value_send(DPID_PERCENT_CONTROL, 0x00000064); //VALUE型数据上报; 阀门开度100%
    mod_dp_value_send(DPID_WATER_ONCE, 0x00000716); //VALUE型数据上报;
    mod_dp_value_send(DPID_USE_TIME, 0x00000606); //VALUE型数据上报; 1542小时
    mod_dp_value_send(DPID_PMP_HEAD, 0x00000029); //VALUE型数据上报;
    mod_dp_value_send(DPID_PRESSURE_VALUE, 0x00000029); //VALUE型数据上报;
    mod_dp_value_send(DPID_WATER_FLOW, 0x00000029); //VALUE型数据上报;
    mod_dp_value_send(DPID_WATER_CURRENT, 0x00000029); //VALUE型数据上报;
    mod_dp_value_send(DPID_WATER_TEMP, 0x00000029); //VALUE型数据上报;
    mod_dp_enum_send(DPID_B_AC, 0x01); //枚举型数据上报;
    mod_dp_value_send(DPID_APPOINTMENT_TIME, 0x00000029); //VALUE型数据上报;
*/
    LOGD_DEBUG(TAG_SEND_MSG, "all_property_report start !!!"); //#j调试代码
    ht_node_t *node = NULL;
    uint64_t msgid = 0;
    bo_sysdep_portfile_t *sysdep = bo_sysdep_get_portfile();
    dp_unit_t *dp_unit = NULL;
    uint8_t dp_cnt = g_dp_value_cnt; // dp数量

    dp_unit = convert_g_dp_entry_to_dp_unit(g_dp_entry, G_DP_ENTRY_CNT); // 将 g_dp_entry 转换为 dp_unit 数组

//    print_dp_unit(dp_unit, dp_cnt); // 打印生成的 dp_unit 数组内容，调试使用


    msgid = gen_unique_msgid(sysdep);// 生成唯一的msgid
    node = add_ht_ptr(&g_md_ht, msgid, BO_DMMSG_PROPERTY_REPORT, ACK_REQUIRED, dp_cnt, dp_unit);
    if (node == NULL) {
        LOGE_DEBUG(TAG_SEND_MSG,
                   "Failed to add hash table node based on msgid, g_cur_node is NULL"); //错误日志：提示
    }

    create_timeout_for_data_recv(msgid, RLY_TIMEOUT_SECONDS, handle_prop_rpt_timeout);
//    print_dp_unit(dp_unit, dp_cnt); // 打印生成的 dp_unit 数组内容，调试使用
    send_msg_rpt(node, handle); //发送主动json数据到云端：属性上报
    LOGD_DEBUG(TAG_SEND_MSG, "send_msg_property_report success !!!"); //#j调试代码
//    free_ht_node(&node); // 释放哈希表节点
    node = NULL; // 重置哈希表节点指针
}

/* #j 获取 数据点映射表 的大小（dp命令总和）*/
uint8_t get_g_dp_mapping_total(void) {
    return g_dp_mapping_cnt;
}

/* #j 根据 dpid  在  数据点映射表 中查找对应的数据类型 */
uint8_t get_dp_type_by_dpid(uint8_t dpid) {
    for (int i = 0; i < g_dp_mapping_cnt; i++) {
        if (g_dp_mapping[i].dpid == dpid) {
            return g_dp_mapping[i].type;
        }
    }
    return 0xFF; // 返回一个无效的类型值，表示未找到
}

/* #j 根据 dpid 查找其在数据点映射表中的位置地址，用于获取其相关的所有数据 */
const dp_mapping_t *get_dp_mapping_by_dpid(uint8_t dpid) {
    for (int i = 0; i < g_dp_mapping_cnt; i++) {
        if (g_dp_mapping[i].dpid == dpid) {
            return &g_dp_mapping[i]; // 返回指向全局数据点映射表中与入参dpid 匹配的 dp_mapping_t 结构体的指针
        }
    }
    return NULL; // 返回 NULL 表示未找到
}

/* #j 根据数据点名称（键名）查找其在数据点映射表中的位置地址，用于获取其相关的所有数据 */
const dp_mapping_t *get_dp_mapping_by_key(const char *key) {
    for (int i = 0; i < g_dp_mapping_cnt; i++) {
        if (strcmp(g_dp_mapping[i].key, key) == 0) {
//            LOGD_DEBUG(TAG_INFO, "dp name=%s", key); //#j调试代码
            return &g_dp_mapping[i];
        }
    }
    LOGD_DEBUG(TAG_INFO, "Get dp_mapping by key is end !!!"); //#j调试代码
    return NULL; // 返回 NULL 表示未找到
}

/* #j 根据 数据点名称（键名） 在  数据点映射表 中查找对应的 dpid */
uint8_t get_dpid_by_key(const char *key) {
    for (int i = 0; i < g_dp_mapping_cnt; i++) {
        if (strcmp(g_dp_mapping[i].key, key) == 0) {
            return g_dp_mapping[i].dpid;
        }
    }
    return 0;
}

/* #j 根据 dpid 在 数据点映射表 中查找对应的 数据点名称（键名） */
const char *get_key_by_dpid(uint8_t dpid) {
    for (int i = 0; i < g_dp_mapping_cnt; i++) {
        if (g_dp_mapping[i].dpid == dpid) {
            return g_dp_mapping[i].key;
        }
    }
    return NULL;
}

/* #j 根据 dpid 查找其在““事件标识符 - 数据点数组映射表” 中的位置地址，可以用于获取其相关的所有数据 */
const code_dp_mapping_t *get_evt_dp_mapping_by_dpid(uint8_t dpid) {
    // 遍历全局“事件标识符 - 数据点数组映射表”
    for (int i = 0; i < g_event_dp_mapping_cnt; i++) {
        const code_dp_mapping_t *mapping = &g_event_dp_mapping[i];
        // 遍历当前事件的参数映射数组
        for (int j = 0; j < mapping->params_dpid_cnt; j++) {
            if (mapping->params_dpid[j] == dpid) {
                return mapping; // 返回匹配的“事件标识符 - 数据点数组映射表” 指针
            }
        }
    }
    return NULL; // 未找到匹配的 dpid，返回 NULL
}

/* #j 发送xx标识属性 到云端 可能在事件上报流程修改后取消使用*/
void send_msg_rpt_ident_prop(ht_node_t *ht_node, void *handle, uint64_t msg_id) {
    if (ht_node == NULL || handle == NULL) {
        LOGE_DEBUG(TAG_SEND_MSG, "Invalid input: node or handle is NULL"); // 错误日志：提示
        return;
    }
//    ht_node ->type = BO_DMMSG_PROPERTY_REPORT;
    // 创建临时哈希表节点
    ht_node_t *first_node = create_node_with_first_dp_unit(ht_node, msg_id);
    if (first_node == NULL) {
        LOGE_DEBUG(TAG_SEND_MSG, "Failed to create first_node"); // 错误日志：提示
        return;
    }

    // 设置消息类型为属性上报
    first_node->type = BO_DMMSG_PROPERTY_REPORT;
    // 设置消息 ID
//    first_node->msg_id = msg_id;
    create_timeout_for_data_recv(first_node->msg_id, RLY_TIMEOUT_SECONDS, handle_prop_rpt_timeout);
    // 发送 JSON 数据到云端
    if (send_msg_rpt(first_node, handle) == STATE_SUCCESS) {
        LOGD_DEBUG(TAG_SEND_MSG, "send_msg_rpt success");
    } else {
        LOGE_DEBUG(TAG_SEND_MSG, "send_msg_rpt failed");
    }

    // 释放临时创建的哈希表节点
//    free_mem_ht_node_contig_pool(first_node, 1);
//    free_ht_node(&first_node);
    LOGD_DEBUG(TAG_SEND_MSG, "free_ht_node success");
}





/* ---------- 2 以上DP操作的相关函数 ---------- */
/******************************************************************************
                           第二步:实现具体用户函数
1:APP下发数据处理
2:数据上报处理
******************************************************************************/

/******************************************************************************
                            1:所有数据上报处理
当前函数处理全部数据上报(包括可下发/可上报和只上报)
  需要用户按照实际情况实现:
  1:需要实现可下发/可上报数据点上报
  2:需要实现只上报数据点上报
此函数为MCU内部必须调用(此句失效）
用户也可调用此函数实现全部数据上报（暂不需要）
******************************************************************************/

/******************************************************************************
                                WARNING!!!
                            2:所有数据上报处理
自动化代码模板函数,具体请用户自行实现数据处理
******************************************************************************/

/* ---------- 3 #J 以下为 ilpt2100 产品的所有DP点的处理函数 ---------- */



/* dp上报云端的代码实现方案 第一种：dp_send_handle + 多个独立的 dp_send_xx_handle（xx表示dp的名称），为没一个dp创建一个dp_send_xx_handle处理函数； */
#if SINGLE_DP_HANDLE_ENABLE
/**
 * @brief  处理水泵状态的数据上报和响应，属性
 * @param[in] {value} 数据源数据
 * @param[in] {length} 数据长度
 * @param[in] {handle} 数据模型句柄
 * @return 成功返回：SUCCESS / 失败返回：ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成  首个服务调用中包含的属性参数的处理函数，保留调试内容，后续函数参照此函数但删除调试内容
static unsigned char dp_send_st_pmp_handle(const uint8_t value[], uint16_t length, void *handle) {
    printf("%s[%d]:  dp_send_st_pmp_handle begin !!!  \n", __FILE_NAME__, __LINE__); //#j调试代码
    unsigned char ret;
    bo_dm_msg_t msg = {0};
    uint8_t value_data;
    int8_t index = -1;
    char json_data[256];

//    memset(&msg, 0, sizeof(bo_dm_msg_t)); //将 msg 结构体的内存区域初始化为 0
    index = find_queue_by_dpid(DPID_PMP_ST); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报
//    printf("%s[%d]:  dp_send_st_pmp_handle index=%d  \n", __FILE_NAME__, __LINE__, index); //#j调试代码
    printf("%s[%d]: queue index=%d \n", __FILE_NAME__, __LINE__, index); //#j调试代码
    if (index != -1) { // 响应上报
        printf("%s[%d]: reply update begin, index=%d \n", __FILE_NAME__, __LINE__, index); //#j调试代码
        /* 响应上报：为 BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY 类型的消息的各个成员进行赋值*/
        msg.type = BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY;
        msg.data.async_service_invoke_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.async_service_invoke_reply.code = CODE_SUCCESS;
        msg.data.async_service_invoke_reply.data = g_md_cq.md_map[index].data;

        del_circular_queue(&g_md_cq, DPID_PMP_ST); //删除队列中的数据
//        monitor_circular_queue(&g_md_cq);//#j调试代码：打印添加队列的内容
        ret = bo_dm_send(handle, &msg, NULL);
        if (ret != STATE_SUCCESS)
            printf("%s[%d]:  Reply update data fail !!!， ret=%d , index=%d\n", __FILE_NAME__, __LINE__, ret,
                   index); //错误日志：提示
    }

    value_data = mod_get_dp_bool(value, length);
    uint64_t timestamp = get_millisecond_timestamp();


    snprintf(json_data, sizeof(json_data), "{\"pmp_st\": {\"value\"=%hhu, \"time\"=%llu}}", value_data,
             timestamp);

    /* 属性上报：为 BO_DMMSG_PROPERTY_REPORT类型的消息的各个成员进行赋值*/
    msg.type = BO_DMMSG_PROPERTY_REPORT;
    msg.data.property_report.data = json_data; //数据上报

    ret = bo_dm_send(handle, &msg, NULL);

    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_PMP_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理即热状态的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型,需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_ht_st_handle(const uint8_t value[], uint16_t length, void *handle) {
    unsigned char ret;
    bo_dm_msg_t msg = {0};
    uint8_t value_data;
    int8_t index = -1;
    char json_data[256];

    index = find_queue_by_dpid(DPID_HT_ST); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index != -1) { // 响应上报
        /* 响应上报：为 BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY 类型的消息的各个成员进行赋值*/
        msg.type = BO_DMMSG_ASYNC_SERVICE_INVOKE_REPLY;
        msg.data.async_service_invoke_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.async_service_invoke_reply.code = CODE_SUCCESS;
        msg.data.async_service_invoke_reply.data = g_md_cq.md_map[index].data;

        del_circular_queue(&g_md_cq, DPID_HT_ST); //删除队列中的数据
//        monitor_circular_queue(&g_md_cq);//#j调试代码：打印添加队列的内容
        ret = bo_dm_send(handle, &msg, NULL);
        if (ret != STATE_SUCCESS) {
            printf("%s[%d]: Send msg failed !!! ,DPID_HT_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
            return ERROR;
        }
    }

    value_data = mod_get_dp_bool(value, length);
    uint64_t timestamp = get_millisecond_timestamp();

    snprintf(json_data, sizeof(json_data), "{\"ht_st\": {\"value\"=%hhu, \"time\"=%llu}}", value_data,
             timestamp);

    /* 属性上报：为 BO_DMMSG_PROPERTY_REPORT类型的消息的各个成员进行赋值*/
    msg.type = BO_DMMSG_PROPERTY_REPORT;
    msg.data.property_report.data = json_data; //数据上报

    ret = bo_dm_send(handle, &msg, NULL);

    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_HT_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }


}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理设定温度的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 */
//完成 首个属性上报处理函数，保留调试内容，后续函数参照此函数但删除调试内容
static unsigned char dp_send_set_tmp_handle(const uint8_t value[], uint16_t length, void *handle) {
    printf("%s[%d]:  dp_send_set_tmp_handle begin !!! \n", __FILE_NAME__, __LINE__); //#j调试代码
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_value(value, length);
    index = find_queue_by_dpid(DPID_SET_TMP); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报
//    printf("%s[%d]:  dp_send_set_tmp_handle index=%d \n", __FILE_NAME__, __LINE__, index); //#j调试代码

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"set_tmp\": {\"value\"=%lu, \"time\"=%llu}}",
                 value_data, timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
        /*使用add_circular_queue(...)函数添加映射关系，在_dm_send_blink_report_mod(...)函数中完成 */
    } else {//响应上报：需要为后续函数提供type、msg_id、code，data不需要提供timestamp
        monitor_circular_queue(&g_md_cq);//#j调试代码：打印添加队列的内容
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id; // 设置消息 ID
        msg.data.property_set_reply.code = CODE_SUCCESS; // 设置响应代码为成功
        msg.data.property_set_reply.data = (char *) malloc(g_md_cq.md_map[index].data_len); // 为响应数据分配内存
        if (msg.data.property_set_reply.data != NULL) {
            memcpy(msg.data.property_set_reply.data, g_md_cq.md_map[index].data, g_md_cq
                    .md_map[index].data_len); // 设置响应数据
        } else {
            // 处理内存分配失败的情况
            printf("%s[%d]: Memory allocation failed\n", __FILE_NAME__, __LINE__); //错误日志：提示
        }
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        printf("%s[%d]: data=%s \n", __FILE_NAME__, __LINE__, msg.data.property_set_reply.data); //#j调试代码
        del_circular_queue(&g_md_cq, DPID_SET_TMP); //删除队列中的数据
//        monitor_circular_queue(&g_md_cq);//#j调试代码：打印添加队列的内容
        printf("%s[%d]: msgid=%llu,msg type=%d,code=%lu,data=%s \n", __FILE_NAME__, __LINE__,
               msg.data.property_set_reply.msg_id, msg.type, msg.data.property_set_reply.code,
               msg.data.property_set_reply.data);
    }
    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_SET_TMP \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理当前温度的数据上报，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_cur_tmp_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_value(value, length);
//    printf("%s[%d]: dp_send_cur_tmp_handle index=%d \n", __FILE_NAME__, __LINE__, index); //#j调试代码

    // 主动上报
    char json_data[256];
    uint64_t timestamp = get_millisecond_timestamp();
    snprintf(json_data, sizeof(json_data), "{\"cur_tmp\": {\"value\"=%lu, \"time\"=%llu}}",
             value_data, timestamp);
    /*添加msg消息数据*/
    msg.type = BO_DMMSG_PROPERTY_REPORT;
    msg.data.property_report.data = json_data; //数据上报

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_WORK_DLY  \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief 处理当前温度的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_work_dly_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_value(value, length);
    index = find_queue_by_dpid(DPID_WORK_DLY); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报


    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"work_dly\": {\"value\"=%lu, \"time\"=%llu}}",
                 value_data, timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id; // 设置消息 ID
        msg.data.property_set_reply.code = CODE_SUCCESS;// 设置响应代码为成功
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_WORK_DLY); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_WORK_DLY \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理水流量最大时间的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_flow_t_max_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_value(value, length);
    index = find_queue_by_dpid(DPID_FLOW_T_MAX); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"flow_t_max\": {\"value\"=%lu, \"time\"=%llu}}",
                 value_data, timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_FLOW_T_MAX); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_FLOW_T_MAX \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理水流时间最小值的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_flow_t_min_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_value(value, length);
    index = find_queue_by_dpid(DPID_FLOW_T_MIN); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报
    printf("%s[%d]:  dp_send_flow_t_min_handle index=%d \n", __FILE_NAME__, __LINE__, index); //#j调试代码
    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"flow_t_min\": {\"value\"=%lu, \"time\"=%llu}}",
                 value_data, timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_FLOW_T_MIN); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_FLOW_T_MIN \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理时间段1开始的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_t1_st_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t dec_data; //存储value转化后的十进制数据
    char value_data[6]; // 分配足够的内存来存储结果字符串

    dec_data = value_to_dec(value, length); //将value转换为十进制数据
    dec_to_time_string(dec_data, value_data); //将十进制数据转换为时间字符串

//    convert_hex_to_time(value, value_data); //将十六进制数据转换为时间字符串

    index = find_queue_by_dpid(DPID_T1_ST); //基于dpid是否 在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"t1_st\": {\"value\":\"%s\", \"time\"=%llu}}", value_data,
                 timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_T1_ST); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_T1_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  针对时间1结束的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型,需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_t1_ed_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t dec_data; //存储value转化后的十进制数据
    char value_data[6]; // 分配足够的内存来存储结果字符串

    dec_data = value_to_dec(value, length); //将value转换为十进制数据
    dec_to_time_string(dec_data, value_data);
    index = find_queue_by_dpid(DPID_T1_ED); //基于dpid是否 在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"t1_ed\": {\"value\":\"%s\", \"time\"=%llu}}", value_data,
                 timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_T1_ED); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_T1_ED \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理时间2开始的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_t2_st_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t dec_data; //存储value转化后的十进制数据
    char value_data[6]; // 分配足够的内存来存储结果字符串

    dec_data = value_to_dec(value, length); //将value转换为十进制数据
    dec_to_time_string(dec_data, value_data);
    index = find_queue_by_dpid(DPID_T2_ST); //基于dpid是否 在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"t2_st\": {\"value\":\"%s\", \"time\"=%llu}}", value_data,
                 timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_T2_ST); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_T2_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  针对时间2结束的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型,需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_t2_ed_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t dec_data; //存储value转化后的十进制数据
    char value_data[6]; // 分配足够的内存来存储结果字符串

    dec_data = value_to_dec(value, length); //将value转换为十进制数据
    dec_to_time_string(dec_data, value_data);
    index = find_queue_by_dpid(DPID_T2_ED); //基于dpid是否 在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"t2_ed\": {\"value\":\"%s\", \"time\"=%llu}}", value_data,
                 timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_T2_ED); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_T2_ED \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理时间3开始的数据上报和响应，属性
 * @param[in]  value  数据源数据
 * @param[in]  length 数据长度
 * @param[in]  handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_t3_st_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t dec_data; //存储value转化后的十进制数据
    char value_data[6]; // 分配足够的内存来存储结果字符串

    dec_data = value_to_dec(value, length); //将value转换为十进制数据
    dec_to_time_string(dec_data, value_data);
    index = find_queue_by_dpid(DPID_T3_ST); //基于dpid是否 在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"t3_st\": {\"value\":\"%s\", \"time\"=%llu}}", value_data,
                 timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_T3_ST); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_T3_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理时间3结束的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_t3_ed_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t dec_data; //存储value转化后的十进制数据
    char value_data[6]; // 分配足够的内存来存储结果字符串

    dec_data = value_to_dec(value, length); //将value转换为十进制数据
    dec_to_time_string(dec_data, value_data);
    index = find_queue_by_dpid(DPID_T3_ED); //基于dpid是否 在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];
        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"t3_ed\": {\"value\":\"%s\", \"time\"=%llu}}", value_data,
                 timestamp);
        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_T3_ED); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_T3_ED \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理定时开关的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_tmr_sw_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_bool(value, length);
    index = find_queue_by_dpid(DPID_TMR_SW); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"tmr_sw\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
                 timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_TMR_SW); //删除队列中的数据
    }
    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_TMR_SW \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理缺水保护开关的下发和上报，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_ws_prot_sw_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_bool(value, length);
    index = find_queue_by_dpid(DPID_WS_PROT_SW); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"ws_prot_sw\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
                 timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_WS_PROT_SW); //删除队列中的数据
    }
    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_WS_PROT_SW \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理防冻保护开关的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 *///完成
static unsigned char dp_send_af_prot_sw_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_bool(value, length);
    index = find_queue_by_dpid(DPID_AF_PROT_SW); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"af_prot_sw\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
                 timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_AF_PROT_SW); //删除队列中的数据
    }
    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_AF_PROT_SW \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理 超时保护开关 的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回SUCCESS，失败返回ERROR
 *///完成
static unsigned dp_send_self_chk_prot_sw_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_bool(value, length);
    index = find_queue_by_dpid(DPID_SELF_CHK_PROT_SW); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"self_chk_prot_sw\": {\"value\"=%lu, \"time\"=%llu}}",
                 value_data, timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_SELF_CHK_PROT_SW); //删除队列中的数据
    }
    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_SELF_CHK_PROT_SW \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理系统模式的DP点，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_sys_md_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_enum(value, length);
    index = find_queue_by_dpid(DPID_SYS_MD); //基于dpid是否在 循环队列gg_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"sys_md\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
                 timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_SYS_MD); //删除队列��的数据
    }
    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_SYS_MD \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理DPID_INTV_T的数据上报和响应，属性
 * @param[in] value 数据源数据
 * @param[in] length 数据长度
 * @param[in] handle 数据模型句柄
 * @return 成功��回SUCCESS，失败返回ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至app
 *///完成
static unsigned char dp_send_intv_t_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};

    value_data = mod_get_dp_value(value, length);
    index = find_queue_by_dpid(DPID_INTV_T); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"intv_t\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
                 timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_INTV_T); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_INTV_T \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理缺水报警数据点 ，事件
 * @param[in]  value  数据源数据
 * @param[in]  length 数据长度
 * @param[in]  handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_ws_al_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    uint32_t value_data;
    bo_dm_msg_t msg = {0};
    char json_data[256];

    value_data = mod_get_dp_bool(value, length);

// 主动上报
    uint64_t timestamp = get_millisecond_timestamp();
    snprintf(json_data, sizeof(json_data), "{\"ws_al\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
             timestamp);
    /*添加msg消息数据*/
    msg.type = BO_DMMSG_EVENT_REPORT;
    msg.data.event_report.data = json_data; //数据上报

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_WS_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理低温报警数据点 ，事件
 * @param[in]  value  数据源数据
 * @param[in]  length 数据长度
 * @param[in]  handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_lt_al_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    uint8_t value_data;
    bo_dm_msg_t msg = {0};
    char json_data[256];

    value_data = mod_get_dp_bool(value, length);

// 主动上报
    uint64_t timestamp = get_millisecond_timestamp();
    snprintf(json_data, sizeof(json_data), "{\"lt_al\": {\"value\"=%hhu, \"time\"=%llu}}", value_data,
             timestamp);
    /*添加msg消息数据*/
    msg.type = BO_DMMSG_EVENT_REPORT;
    msg.data.event_report.data = json_data; //数据上报

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_LT_ST \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  处理 水泵转速  的数据上报，属性
 * @param[in]  value  数据源数据
 * @param[in]  length 数据长度
 * @param[in]  handle 数据模型句柄
 * @return 成功返回 SUCCESS，失败返回 ERROR
 * @note   可下发可上报类型，需要在处理完数据后上报处理结果至 app
 *///完成
static unsigned char dp_send_pmp_spd_handle(const uint8_t value[], uint16_t length, void *handle) {
    uint8_t ret;
    int8_t index = -1;
    bo_dm_msg_t msg = {0};
    uint32_t value_data;

    value_data = mod_get_dp_value(value, length);
    index = find_queue_by_dpid(DPID_PMP_SPD); //基于dpid是否在 循环队列g_md_cq中存在，存在为响应上报

    if (index == -1) { // 主动上报
        char json_data[256];

        uint64_t timestamp = get_millisecond_timestamp();
        snprintf(json_data, sizeof(json_data), "{\"pmp_spd\": {\"value\"=%lu, \"time\"=%llu}}", value_data,
                 timestamp);

        /*添加msg消息数据*/
        msg.type = BO_DMMSG_PROPERTY_REPORT;
        msg.data.property_report.data = json_data; //数据上报
    } else {//响应上报：需要为后续函数提供type、msg_id、code，不需要提供timestamp
        msg.type = BO_DMMSG_PROPERTY_SET_REPLY;
        msg.data.property_set_reply.msg_id = g_md_cq.md_map[index].msg_id;
        msg.data.property_set_reply.code = CODE_SUCCESS;
        msg.data.property_set_reply.data = g_md_cq.md_map[index].data; // 设置响应数据
        del_circular_queue(&g_md_cq, DPID_PMP_SPD); //删除队列中的数据
    }

    ret = bo_dm_send(handle, &msg, NULL); //发送消息到云端
    if (ret == STATE_SUCCESS) {
        return SUCCESS;
    } else {
        printf("%s[%d]: Send msg failed !!! ,DPID_PMP_SPD \n", __FILE_NAME__, __LINE__); //错误日志：提示
        return ERROR;
    }
}
/* --------------------------------------------------------------------------*/
/**
 * @brief  dp上报处理函数（可能发布数据到指定主题），处理来自mcu的串口协议数据（<状态上报> 0x07命令字）
 * @param[in] {dpid} dpid 序号
 * @param[in] {value} dp数据缓冲区地址
 * @param[in] {length} dp数据长度
 * @return dp处理结果
 * -           0(ERROR): 失败
 * -           1(SUCCESS): 成功
 * @note   该函数用户不能修改
 */
//uint8_t dp_send_handle(uint8_t dpid, const uint8_t value[], uint16_t length, void *handle) {
//    /*********************************
//    当前函数处理可下发/可上报数据调用
//    具体函数内需要实现下发数据处理
//    完成用需要将处理结果反馈至APP端,否则APP会认为下发失败
//    ***********************************/
//    unsigned char ret = ERROR; // 初始化 ret 变量
//    switch (dpid) {
//        case DPID_PMP_ST:                   //水泵状态处理函数
//            printf("%s[%d]: case DPID_PMP_ST = dp_send_st_pmp_handle.  \n", __FILE_NAME__, __LINE__); //#j调试代码
//            //value是dpid数据的起始地址，length是dpid数据的长度,handle是dm_handle物模型句柄
//            ret = dp_send_st_pmp_handle(value, length, handle);
//            break;
//
//        case DPID_HT_ST:            //即热状态处理函数
//            printf("%s[%d]: case DPID_HT_ST = dp_send_ht_st_handle.  \n", __FILE_NAME__,
//                   __LINE__);//#j调试代码
//            ret = dp_send_ht_st_handle(value, length, handle);
//            break;
//
//        case DPID_SET_TMP:               //设定温度处理函数
//            printf("%s[%d]: case DPID_SET_TMP = dp_send_cur_tmp_handle.  \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_set_tmp_handle(value, length, handle);
//            break;
//
//        case DPID_CUR_TMP:            // 当前温度处理函数
//            printf("%s[%d]:  case DPID_CUR_TMP = dp_send_cur_tmp_handle.  \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_cur_tmp_handle(value, length, handle);
//            break;
//        case DPID_WORK_DLY:            // 工作延时处理函数
//            printf("%s[%d]: case DPID_WORK_DLY =  dp_send_work_dly_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_work_dly_handle(value, length, handle);
//            break;
//
//        case DPID_FLOW_T_MAX:            // 水流时间最大值处理函数
//            printf("%s[%d]: case DPID_FLOW_T_MAX = dp_send_flow_t_max_handle. \n", __FILE_NAME__,
//                   __LINE__); //#j调试代码
//            ret = dp_send_flow_t_max_handle(value, length, handle);
//            break;
//
//        case DPID_FLOW_T_MIN:            // 水流时间最小值处理函数
//            printf("%s[%d]: case DPID_FLOW_T_MIN = dp_send_flow_t_min_handle. \n", __FILE_NAME__,
//                   __LINE__);  //#j调试代码
//            ret = dp_send_flow_t_min_handle(value, length, handle);
//            break;
//
//        case DPID_T1_ST:            // 时间1开始处理函数
//            printf("%s[%d]: case DPID_T1_ST = dp_send_t1_st_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_t1_st_handle(value, length, handle);
//            break;
//
//        case DPID_T1_ED:            // 时间1结束处理函数
//            printf("%s[%d]: case DPID_T1_ED: = dp_send_t1_ed_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_t1_ed_handle(value, length, handle);
//            break;
//
//        case DPID_T2_ST:            // 时间2开始处理函数
//            printf("%s[%d]:  case DPID_T2_ST = dp_send_t2_st_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_t2_st_handle(value, length, handle);
//            break;
//
//        case DPID_T2_ED:            // 时间2结束处理函数
//            printf("%s[%d]:  case DPID_T2_ED = dp_send_t2_ed_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_t2_ed_handle(value, length, handle);
//            break;
//
//        case DPID_T3_ST:            // 时间3开始处理函数
//            printf("%s[%d]:  case DPID_T3_ST = dp_send_t3_st_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_t3_st_handle(value, length, handle);
//            break;
//
//        case DPID_T3_ED:            // 时间3结束处理函数
//            printf("%s[%d]:  case DPID_T3_ED = dp_send_t3_ed_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_t3_ed_handle(value, length, handle);
//            break;
//
//        case DPID_TMR_SW:            // 定时开关处理函数
//            printf("%s[%d]:  case DPID_TMR_SW = dp_send_tmr_sw_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_tmr_sw_handle(value, length, handle);
//            break;
//
//        case DPID_WS_PROT_SW:            // 缺水保护开关处理函数
//            printf("%s[%d]:  case DPID_WS_PROT_SW = dp_send_ws_prot_sw_handle. \n", __FILE_NAME__,
//                   __LINE__); //#j调试代码
//            ret = dp_send_ws_prot_sw_handle(value, length, handle);
//            break;
//
//        case DPID_AF_PROT_SW:            // 防冻保护开关处理函数
//            printf("%s[%d]: case DPID_AF_PROT_SW: = dp_send_af_prot_sw_handle. \n", __FILE_NAME__,
//                   __LINE__); //#j调试代码
//            ret = dp_send_af_prot_sw_handle(value, length, handle);
//            break;
//
//        case DPID_SYS_MD:            // 系统模式处理函数
//            printf("%s[%d]:  case DPID_SYS_MD = dp_send_sys_md_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_sys_md_handle(value, length, handle);
//            break;
//
//        case DPID_INTV_T:            // 间隔时间处理函数
//            printf("%s[%d]:  case DPID_INTV_T = dp_send_intv_t_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_intv_t_handle(value, length, handle);
//            break;
//
//        case DPID_WS_ST:            // 缺水报警处理函数
//            printf("%s[%d]:  DPID_WS_ST = dp_send_ws_al_handle.  \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_ws_al_handle(value, length, handle);
//            break;
//
//        case DPID_LT_ST:            // 低温报警处理函数
//            printf("%s[%d]: DPID_LT_ST= dp_send_lt_al_handle. \n", __FILE_NAME__, __LINE__); //#j调试代码
//            ret = dp_send_lt_al_handle(value, length, handle);
//            break;
//
//        default:                             //未知dpid处理
//            printf("%s[%d]: default = dpid error, in file !!! \n", __FILE_NAME__, __LINE__); //错误日志：提示
//            ret = ERROR;
//            break;
//    }
//    return ret;
//}
#endif

/* dp上报云端的代码实现方案 第二种：dp_send_common_handle，通过内部逻辑自动判断 处理方式； */
/*dp数据上报处理函数  (处理所有 功能类型 数据点) */
uint8_t dp_send_common_handle(uint8_t dpid, const uint8_t value[], uint16_t length, void *handle) {
    LOGD_DEBUG(TAG_SEND_MSG, "dp_send_common_handle started, dpid=%u, value=%p, length=%u, handle=%p",
               dpid, value, length, handle); //#j调试代码
    unsigned char ret = SUCCESS; // 初始化 ret 变量
//    unsigned char ret = ERROR; // 初始化 ret 变量
    uint64_t msg_id = 0;
//    bo_dm_msg_t msg = {0};
    const dp_mapping_t *dp_mapping = NULL;
    const code_dp_mapping_t *event_dp_mapping = NULL;
    static uint64_t cached_msgid = 0; // 队头消息ID缓存：用于缓存简单循环队列中队头的msgid
    uint8_t dp_cnt = 0; // dp数量
    dp_unit_t *dp_unit = NULL; // 数据点单元结构体
    bo_sysdep_portfile_t *sysdep = bo_sysdep_get_portfile();

    // P2md-1、P4md-1、模组初始化“队头消息ID缓存”：模组接收到设备mcu发送的hex数据时。
    // P2md-1.1、P4md-1.1、判断 cached_msgid 为空，则调用函数获取并缓存简单循环队列的队头消息 ID到cached_msgid中；
    if (cached_msgid == 0) {

//        monitor_simple_circular_queue(&g_simple_cq);//#j调试代码：打印简单循环队列的内容

        if (get_simple_circular_queue_front(&g_simple_cq, &cached_msgid)) {
            // 成功获取队头 msgid，打印调试信息
//            LOGD_DEBUG(TAG_SEND_MSG, "get_simple_circular_queue_front success, cached_msgid=%llu",cached_msgid);  //#j调试代码
        }
        //因为简单循环队列为空，所以 cached_msgid 仍然为 0
    }
//    LOGD_DEBUG(TAG_SEND_MSG, "started cached_msgid=%llu", cached_msgid); //#j调试代码
    // P2md-2、P4md-2、模组判断上报“交互类型”：模组根据cached_msgid是否为0，判断设备mcu上报的hex数据 是主动或响应；
    // ### 判定分界：主动 or 响应： 主动包括：属性上报、事件上报、属性设置响应、服务调用响应
/*
 *   P1md-1、设备mcu发送hex数据给模组，模组使用if (cached_msgid != 0)作为主动和被动的判断依据，当 “cached_msgid” 为 0 时，表示没有缓存的`msgid`，模组没有接收过云端主动下发的json数据，说明当前处理的是设备mcu主动上报的hex数据；
 *   P3md-1、设备mcu发送hex数据给模组，模组使用if (cached_msgid != 0)作为主动和被动的判断依据，当 `cached_msgid ` 为 0 时，表示没有缓存的 `msgid`，模组没有接收过云端主动下发的json数据，说明当前处理的是设备mcu主动上报的hex数据；
 *   P2md-2、模组判断上报“交互类型”：模组根据cached_msgid是否为0，判断设备mcu上报的hex数据 是主动或响应；
 *   P4md-2、模组判断上报“交互类型”：模组根据cached_msgid是否为0，判断设备mcu上报的hex数据 是主动或响应；
*/
/*  ---------- 以下为 1 响应 上报处理逻辑 ： 属性设置、 服务调用 --------- */
    if (cached_msgid != 0) { //第一层判断：响应上报 来自mcu的hex数据 dpid处理代码 (L1：1-1/2）
        //P2md-3、P4md-3、模组获取“响应缓存哈希表节点”：
        //P2md-3.1、P4md-3.1、判断为 首次接收到该消息 ID 的 hex 数据且 g_cur_node 为空时；
        if (g_cur_node == NULL) {
            LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node is NULL, get rly_cached_node started !!!"); //#j调试代码
            //P2md-3.2、P4md-3.2、则根据cached_msgid获取对应的哈希表节点，并存储到g_cur_node；
            find_node_by_msgid(&g_md_ht, cached_msgid,
                               &g_cur_node);  //根据cached_msgid获取对应的哈希表节点的指针地址，并存储到g_cur_node中
        }

        //P2md-4、P4md-5、模组更新“响应缓存哈希表节点”中dp_unit数组：模组循环接收设备mcu发送的hex数据，更新“响应缓存哈希表节点”中dp_unit数组，包括标记接收状态和更新接收计数；
        /**详细说明：
         * 遍历当前哈希表节点的 dp_unit 数组，查找与 dpid 匹配的单元
         * 如果找到匹配的 dpid，则标记该单元为已接收，并增加接收计数
         * 找到后立即退出循环
         * 遍历 dp_unit 数组，更新dpid接收数量，更新dpid接收状态
         */
        //更新当前哈希表节点的 dp_unit 数组状态
        if (update_node_status(g_cur_node, dpid)) {
            // 更新失败的处理逻辑
            LOGE_DEBUG("TAG", "Failed to update node status for dpid=%d", dpid);
        } else {
            // 更新成功的处理逻辑
            LOGI_DEBUG("TAG", "Successfully updated node status for dpid=%d", dpid);
        }
/*
        //更新当前哈希表节点的 dp_unit 数组状态
        for (int i = 0; i < g_cur_node->dp_cnt; i++) {
            if (g_cur_node->dp_unit[i].dpid == dpid) {
                g_cur_node->dp_unit[i].is_recv = 1; // 标记为已接收
                g_cur_node->dp_recv_cnt++; // 接收 dp 计数加 1
                monitor_ht(&g_md_ht); //#j调试代码：打印哈希表的内容
                break;
            }
        }
*/
        //P2md-5、模组上报“响应结果”到云端：判断是否已接收完所有dpid数据，如果接收完成，模组生成响应成功的json数据并发送到云端；

        if (g_cur_node->dp_recv_cnt == g_cur_node->dp_cnt) { //判断接收到设备mcu返回的所有响应数据的dp
            //模组发送响应成功json数据到云端，当前函数处理属性设置响应和服务调用响应，第1个参数为0表示成功，为9表示失败（超时）
            send_msg_rly(g_cur_node, handle, RESPONSE_SUCCESS); //发送响应成功json数据到云端
            //P2md-6、P4md-6、模组“清理资源”：
            //P2md-6.1、P4md-6.1、删除简单循环队列的队头数据 del_simple_circular_queue_front(&g_simple_cq) ；
            del_simple_circular_queue_front(&g_simple_cq);
            LOGD_DEBUG(TAG_SEND_MSG, "msgid=%llu", g_cur_node->msg_id); //#j调试代码
            //P2md-6.2、P4md-6.2、删除当前 msgid 对应的响应缓存哈希表节点；
            del_ht_node_by_msgid(&g_md_ht, g_cur_node->msg_id);
            //P2md-6.3、P4md-6.3、删除基于 cached_msgid 的"响应超时定时器"，避免资源占用；
            del_timeout_for_data_recv(cached_msgid);
            //P2md-6.4、P4md-6.4、重置“当前哈希表节点”指针；
            g_cur_node = NULL;
            //P2md-6.5、P4md-6.5、重置“队头消息ID缓存” cached_msgid = 0；
            cached_msgid = 0;
//            monitor_simple_circular_queue(&g_simple_cq);//#j调试代码：打印简单循环队列的内容
//            monitor_ht(&g_md_ht); //#j调试代码：打印哈希表的内容
        }
/*  ---------- 以上为 1 响应 上报处理逻辑 ： 属性设置、 服务调用 --------- */

/* ---------- 以下为 2 主动 上报处理逻辑 ：属性上报 、 事件上报 --------- */
    } else {// 第一层判断 ：主动上报 来自mcu的hex数据 dpid处理代码 (L1：1-2/2）

        //根据dpid获取在全局数据点映射表中的匹配元素的地址（即 dp_mapping_t 结构体的指针地址）
        //P1md-2、P3md-2、模组根据收到hex数据的dpid获取在“数据点映射表”中的匹配元素的地址；
        dp_mapping = get_dp_mapping_by_dpid(dpid);

        // 检查 dpid是否在全局数据点映射表中有匹配的元素，如果为空表示没有找到dpid对应的元素，则打印调试信息并返回错误
        if (dp_mapping == NULL) {
            LOGD_DEBUG(TAG_SEND_MSG, "dp_mapping is NULL "); //#j调试代码
            return ERROR;
        }

        //P1md-3、P3md-3、模组功能类型多分支选择：根据功能类型，调用不同的处理逻辑：（属性 或者 事件属性标志）
        switch (dp_mapping->func_type) {

            //P1md-3.1 功能类型：属性（DP_FUNC_TYPE_PROPERTY）
            //第二层多分支选择：功能类型为“属性” (L2:1-2-1/2）
            case DP_FUNC_TYPE_SRV_IDENT_PROP:  // ① 功能类型：服务标识属性
            case DP_FUNC_TYPE_PROPERTY:  // ② 功能类型：属性
                LOGD_DEBUG(TAG_SEND_MSG, "dp_mapping->func_type = DP_FUNC_TYPE_PROPERTY , case DP_FUNC_TYPE_PROPERTY "
                                         "started."); //#j调试代码

                // ### 判定分界：“属性上报”  or    “事件上报后的关联属性接收阶段”
                //P1md-3.1.1、判断“当前处理哈希表节点”为空，表示为 属性上报:
                /**设计:
                 * 1、设备mcu仅使用单dpid上报数据数据，后续设备mcu的sdk   是否支持生成“单帧多dpid”，根据情况再定
                 * 2、模模组端已支持来自设备mcu的“单帧多dpid”上报数据
                */
                if (g_cur_node == NULL) {//第三层判断：接收数据为 “”属性上报“ (L3:1-2-1-1/2）
//                    LOGD_DEBUG(TAG_SEND_MSG,"g_cur_node is NULL"); //#j调试代码

                    //P1md-3.1.1.1、模组创建“dp_unit数组”：
                    //P1md-3.1.1.1.1、使用dpid, value, length, handle变量，创建 dp_uint 数组；
                    gen_single_dpid_to_dp_unit(dpid, value, length, &dp_unit, &dp_cnt); //生成 dp_unit 数组
                    //P1md-3.1.1.2、模组创建“主动缓存哈希表节点”：
                    //P1md-3.1.1.2.1、模组生成msgid；
                    msg_id = gen_unique_msgid(sysdep);// 生成唯一的msgid
                    //P1md-3.1.1.2.2、模组基于msgid创建“主动缓存哈希表节点”，模组属性上报数据以哈希表节点的数据结构添加到哈希表的桶中，包括：*table、msg_id、type、ack、dp_cnt、*dp_unit；（创建节点失败时，free(dp_unit);//释放分配的内存）；
                    //P1md-3.1.1.2.3、返回“主动缓存哈希表节点”指针地址给“当前处理哈希表节点”(g_cur_node)；
                    g_cur_node = add_ht_ptr(&g_md_ht, msg_id, BO_DMMSG_PROPERTY_REPORT, ACK_REQUIRED, dp_cnt, dp_unit);

//                    print_mem_pool_info("g_ht_node_contig_pool", &g_ht_node_contig_pool); //#j调试代码：打印哈希表节点内存池的内容

                    // 此段代码增加程序的健壮性，如果发生此错误，属于系统级别错误，可能是内存不足或哈希表操作失败，小概率
                    if (g_cur_node == NULL) {
                        LOGE_DEBUG(TAG_SEND_MSG,
                                   "Failed to add hash table node based on msgid, g_cur_node is NULL"); //错误日志：提示
                    }
                    //（被代替）P1md-3.1.1.3、模组创建“响应超时定时器”：基于msgid创建“响应超时定时器”，启用等待超时机制；
                    //P1md-3.1.1.3、模组创建“响应超时数据”：基于msgid建用于等待响应返回的数据 并插入到 响应超时轮询表 中；
//                    print_timeout_poll_map(); // #j调试代码:打印当前所有待处理的请求
                    create_timeout_for_data_recv(msg_id, RLY_TIMEOUT_SECONDS, handle_prop_rpt_timeout);
#if ENABLE_PRINT_TIMEOUT_POLL_MAP
                    print_timeout_poll_map(); //#j调试代码：打印当前所有未响应的请求
#endif
                    //P1md-3.1.1.4、模组上报“属性json数据”到云端：
                    //P1md-3.1.1.4.1、模组发送属性上报json数据到云端；
//                    print_dp_unit(dp_unit, dp_cnt); // 打印生成的 dp_unit 数组内容，调试使用

                    send_msg_rpt(g_cur_node, handle); //发送主动json数据到云端：属性上报
//                    LOGD_DEBUG(TAG_SEND_MSG, "send_msg_property_report success !!!"); //#j调试代码
                    //P3md-3.1.1.5、模组“清理资源”：
                    //P3md-3.1.1.5.1、重置“当前哈希表节点”指针g_cur_node=NULL；
                    g_cur_node = NULL; // 重置当前节点指针，表示响应缓存哈希表节点已处理完响应
                }
                    //P3md-3.1.1、判断“哈希表节点”不为空，表示为“事件上报后的关联属性接收阶段”（因为g_cur_node不为空，说明已经被“事件标识属性”触发事件上报功能，需要根据“xx事件、参数映射数组”中的dpid循环接收设备mcu 上报的hex数据）
                else { //第三层判断：接收数据为 “”事件上报后的关联属性接收阶段“ (L3:1-2-2/2）
                    LOGD_DEBUG(TAG_SEND_MSG, "The stage of receiving associated attributes after event reporting "
                                             "started."); //#j调试代码
                    // P3md-3.1.1.1、模组更新“主动缓存哈希表节点”中dp_unit数组：模组循环接收设备mcu发送的事件的hex数据，更新“主动缓存哈希表节点”中dp_unit数组，包括：value、is_recv、dp_recv_cnt；
                    // （g_cur_node：指向当前需要处理的“主动缓存哈希表节点”）；dp_recv_cnt: 4, dp_cnt: 0
                    print_hash_node(g_cur_node); //#j调试代码：打印当前哈希表节点的内容

                    // 遍历当前哈希表节点的 dp_unit 数组，查找与 dpid 匹配的单元
                    for (int i = 0; i < g_cur_node->dp_cnt; i++) {
                        LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_unit[%d].dpid=%d , dp_recv_cnt=%d",
                                   i, g_cur_node->dp_unit[i].dpid, g_cur_node->dp_recv_cnt); //#j调试代码
                        // 如果 dpid 匹配，则更新对应的 dp_unit
                        if (g_cur_node->dp_unit[i].dpid == dpid) {
                            // 根据数据类型赋值
                            switch (g_cur_node->dp_unit[i].type) {
                                case DP_TYPE_BOOL:
                                    g_cur_node->dp_unit[i].value.bool_data = mod_get_dp_bool(value, length);
                                    LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_unit[%d].value.bool_data=%d",
                                               i, g_cur_node->dp_unit[i].value.bool_data); //#j调试代码
                                    break;

                                case DP_TYPE_VALUE:
                                    g_cur_node->dp_unit[i].value.value_data = mod_get_dp_value(value, length);
                                    LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_unit[%d].value.value_data=%lu",
                                               i, g_cur_node->dp_unit[i].value.value_data); //#j调试代码
                                    break;

                                case DP_TYPE_ENUM:
                                    g_cur_node->dp_unit[i].value.enum_data = mod_get_dp_enum(value, length);
                                    LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_unit[%d].value.enum_data=%d",
                                               i, g_cur_node->dp_unit[i].value.enum_data); //#j调试代码
                                    break;

                                case DP_TYPE_STRING:
                                    if (g_cur_node->dp_unit[i].value.string_data) {
                                        free(g_cur_node->dp_unit[i].value.string_data); // 释放旧字符串
                                        g_cur_node->dp_unit[i].value.string_data = NULL; // 避免悬空指针
                                    }
//                                    g_cur_node->dp_unit[i].value.string_data =  (uint8_t *) strdup((const char *) value); // 分配新字符串： value 的长度是可控的，且一定以 \0 结尾，可以使用 strdup。
                                    g_cur_node->dp_unit[i].value.string_data = (uint8_t *) strndup((const char *)
                                                                                                           value,
                                                                                                   length);// 分配新字符串 ： value 的长度不确定，或者需要限制复制长度，建议使用 strndup。
                                    LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_unit[%d].value.string_data=%s",
                                               i,
                                               g_cur_node->dp_unit[i].value.string_data
                                               ? (char *) g_cur_node->dp_unit[i].value.string_data
                                               : "NULL"); //#j调试代码
                                    break;

                                case DP_TYPE_RAW:
                                    if (g_cur_node->dp_unit[i].value.raw_data) {
                                        free(g_cur_node->dp_unit[i].value.raw_data); // 释放旧数据
                                        g_cur_node->dp_unit[i].value.raw_data = NULL; // 避免悬空指针
                                    }
                                    g_cur_node->dp_unit[i].value.raw_data = malloc(length);
                                    memcpy(g_cur_node->dp_unit[i].value.raw_data, value, length); // 更新数据
                                    LOGD_DEBUG(TAG_SEND_MSG, "new_raw_length=%d, new_raw_data=%p",
                                               length,
                                               g_cur_node->dp_unit[i].value.raw_data); //#j调试代码
                                    break;

                                default:
                                    LOGI_DEBUG(TAG_SEND_MSG, "Unknown DP_TYPE for dpid %d.", dpid);
                                    break;
                            }
                            LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_unit[%d].type=%d",
                                       i, g_cur_node->dp_unit[i].type); //#j调试代码
                            g_cur_node->dp_unit[i].is_recv = 1; // 标记为已接收
                            g_cur_node->dp_recv_cnt++; // 接收 dp 计数加 1
                            break;
                        }
                    }

                    LOGD_DEBUG(TAG_SEND_MSG,
                               "g_cur_node->dp_recv_cnt=%d, g_cur_node->dp_cnt=%d",
                               g_cur_node->dp_recv_cnt, g_cur_node->dp_cnt); //#j调试代码

                    // P3md-3.1.1.2、模组上报“事件json数据”到云端：判断是否完成所有dpid数据的接收，完成则：
                    // 如果接收到的 dp 数量等于 dp_cnt，则表示所有 dp 都已接收完成
                    if (g_cur_node->dp_recv_cnt == g_cur_node->dp_cnt) { //判断模组已经接收到设备mcu返回的所有主动数据的dp（事件相关属性）
                        LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_recv_cnt == g_cur_node->dp_cnt"); //#j调试代码
//                        print_dp_unit(dp_unit, dp_cnt); // 打印生成的 dp_unit 数组内容，调试使用
                        //P3md-3.1.1.2.1、模组发送“事件上报”json数据到云端；
                        send_msg_rpt(g_cur_node, handle); //发送主动json数据到云端：事件上报
                        //P3md-3.1.1.2.2、 模组发送“事件标识属性”上报json数据到云端：事件状态属性；（临时约定）
                        msg_id = gen_unique_msgid(sysdep);// 生成唯一的msgid
//                        create_timeout_for_data_recv(msgid, RLY_TIMEOUT_SECONDS, handle, handle_property_report_timeout);
                        send_msg_rpt_ident_prop(g_cur_node, handle, msg_id); //发送主动json数据到云端：事件标识属性上报

//                        ht_node_t *first_node = create_node_with_first_dp_unit(g_cur_node);
//                        first_node->type = BO_DMMSG_PROPERTY_REPORT; // 设置消息类型为属性上报
//                        send_msg_rpt(first_node, handle); //发送主动json数据到云端：属性上报   待改造
//                        LOGD_DEBUG(TAG_SEND_MSG, "send_msg_rpt success"); //#j调试代码
//                        // 释放临时创建的哈希表节点
//                        free_ht_node(&first_node);
//                        LOGD_DEBUG(TAG_SEND_MSG, "free_ht_node success"); //#j调试代码

                        //P3md-3.1.1.3、模组“清理资源”：
                        //P3md-3.1.1.3.1、 重置“当前哈希表节点”指针 g_cur_node=NULL；
                        g_cur_node = NULL; // 重置当前节点指针，表示响应缓存哈希表节点已处理完响应
                    }
                }
                break;

                //P3md-3.2 功能类型：事件标识属性  （DP_FUNC_TYPE_EVT_IDENT_PROP）
                //第二层多分支选择： 功能类型为“事件标识属性”(L2:1-2-2/2）
            case DP_FUNC_TYPE_EVT_IDENT_PROP:    // ③ 功能类型：事件标识属性
                LOGD_DEBUG(TAG_SEND_MSG,
                           "dp_mapping->func_type = DP_FUNC_TYPE_EVT_IDENT_PROP , case DP_FUNC_TYPE_EVT_IDENT_PROP "
                           "started."); //#j调试代码
                //P3md-3.2.1、 模组创建“dp_unit数组”：
                //P3md-3.2.1.1、根据“事件标识属性”dpid获取其在“事件标识符 - 数据点数组映射表”中匹配元素的指针地址，指向一个“xx事件、参数映射数组”；
                event_dp_mapping = find_evt_dp_mapping_ptr_by_dpid(dp_mapping->dpid,
                                                                   g_event_dp_mapping,
                                                                   g_event_dp_mapping_cnt);

                LOGD_DEBUG(TAG_SEND_MSG, "event_dp_mapping length=%d",
                           event_dp_mapping->params_dpid_cnt); //#j调试代码：打印“xx事件、参数映射数组”的长度，xx为事件标识属性的dpid对应的事件名称，例如：缺水事件、低温事件等

                // P3md-3.2.1.2、根据“事件标识符 - 数据点数组映射表”中“xx事件、参数映射数组”生成“dp_uint数组”，value使用预定义临时占位数据，在之后接收到设备mcu的hex数据后再更新为实际数据；
                gen_code_dp_mapping_to_dp_unit(event_dp_mapping, &dp_unit, &dp_cnt);
//                print_dp_unit(dp_unit, dp_cnt); // 打印生成的 dp_unit 数组内容，调试使用

                //P3md-3.2.2、模组创建“主动缓存哈希表节点”：
                //P3md-3.2.2.1、模组生成msgid；
                msg_id = gen_unique_msgid(sysdep);// 生成唯一的msgid
                //P3md-3.2.2.2、模组基于msgid创建“主动缓存哈希表节点”，模组事件待接收数据以哈希表节点的数据结构添加到哈希表的桶中，包括：*table、msg_id、type、ack、dp_cnt、*dp_unit；（创建节点失败时，free(dp_unit);//释放分配的内存）；
                // P3md-3.2.2.3、返回“主动缓存哈希表节点”指针地址给“当前处理哈希表节点”(g_cur_node)；
                g_cur_node = add_ht_ptr(&g_md_ht, msg_id, BO_DMMSG_EVENT_REPORT, ACK_REQUIRED, dp_cnt, dp_unit);

//                print_mem_pool_info("g_dp_unit_contig_pool", &g_dp_unit_contig_pool);//#j调试代码：打印数据点单元内存池的内容
//                print_mem_pool_info("g_ht_node_contig_pool", &g_ht_node_contig_pool);//#j调试代码：打印哈希表节点内存池的内容


                // 检查上一步创建的“主动缓存哈希表节点”是否成功，若为空则表示创建节点失败，给出提示
                // 此段代码增加程序的健壮性，如果发生此错误，属于系统级别错误，可能是内存不足或哈希表操作失败，小概率
                if (g_cur_node == NULL) {
                    LOGE_DEBUG(TAG_SEND_MSG,
                               "Failed to add hash table node based on msgid, g_cur_node is NULL"); //错误日志：提示
                }
                //P3md-3.2.2.4、更新“主动缓存哈希表节点”中的 dp_unit 数组中第一个元素的数值，dp_unit 数组中第一个元素为 事件标识属性；
                g_cur_node->dp_unit[0].value.bool_data = mod_get_dp_bool(value, length);
                //P3md-3.2.2.5、更新“主动缓存哈希表节点”中的 dp_unit 数组 is_recv 为1；
                g_cur_node->dp_unit[0].is_recv = 1; // 标记为已接收
                //P3md-3.2.2.6、更新“主动缓存哈希表节点”中的dp_recv_cnt已接收的dpid数量+1；
                g_cur_node->dp_recv_cnt++; // 接收 dp 计数加 1
                // P3md-3.2.3、 模组创建“响应超时定时器”：基于msgid的响应超时定时器，启用等待超时机制；
                // P3t-1、开始计时：启动定时器，记录当前 msgid 的超时时间；在dm_recv_event_report_reply_multi()函数中删除超时事件；
                create_timeout_for_data_recv(msg_id, RLY_TIMEOUT_SECONDS, handle_evt_rpt_timeout);
#if ENABLE_PRINT_TIMEOUT_POLL_MAP
                print_timeout_poll_map(); //#j调试代码：打印当前所有未响应的请求
#endif
//                print_dp_unit(dp_unit, dp_cnt); // 打印生成的 dp_unit 数组内容，调试使用
                //P3md-3.2.4、 判断“事件标识符 - 数据点数组映射表” 中“xx事件、参数映射数组”的长度为1时，表示只有一个参数，无需等待其他参数，直接发送事件上报json数据到云端；
                if (g_cur_node->dp_cnt == 1) {
//                if (event_dp_mapping->params_dpid_cnt == 1) {
                    LOGD_DEBUG(TAG_SEND_MSG, "g_cur_node->dp_cnt == 1"); //#j调试代码
                    //P3md-3.2.4.1、模组发送“事件上报”json数据到云端；
                    //P3md-3.2.4.1.1、模组发送“事件上报”json数据到云端；
                    send_msg_rpt(g_cur_node, handle); //发送主动json数据到云端：事件上报
                    LOGD_DEBUG(TAG_SEND_MSG, "send_msg_event_report success !!!"); //#j调试代码
                    //P3md-3.2.4.1.2、模组发送“事件标识属性”上报json数据到云端：事件状态属性；（临时约定）
                    msg_id = gen_unique_msgid(sysdep);// 生成唯一的msgid
                    send_msg_rpt_ident_prop(g_cur_node, handle, msg_id); //发送主动json数据到云端：事件标识属性上报
                    // P3md-3.2.4.2、模组“清理资源”：
                    //P3md-3.2.4.2.1、 重置“当前哈希表节点”指针 g_cur_node=NULL；
                    g_cur_node = NULL; // 重置当前节点指针，表示响应缓存哈希表节点已处理完响应
                }
                break;

            default:
                LOGI_DEBUG(TAG_SEND_MSG, "dp_mapping->func_type = default");
                break;
        }
    }
/* ---------- 以上为 2 主动 上报处理逻辑 ：属性上报 、 事件上报 --------- */
    if (ret == ERROR) {
        LOGE_DEBUG(TAG_SEND_MSG, "Send msg failed !!! , ret=%d", ret); //错误日志：提示
    }
//    LOGD_DEBUG(TAG_SEND_MSG, "the end cached_msgid=%llu", cached_msgid); //#j调试代码
    return
            ret; // 返回处理结果
}

/* ---------- 3 #J 以上为 ilpt2100 产品的所有DP点的处理函数 ---------- */
/* ---------- 4 以下为 运行时数据点单元表 相关函数 ---------- */
/* 初始化 运行时数据点单元表  */
void init_g_dp_entry() {
    LOGD_DEBUG(TAG_PROT, "init_g_dp_entry started."); //#j调试代码
    if (g_dp_entry_mutex == NULL) {
        LOGE_DEBUG(TAG_PROT, "g_dp_entry_mutex is not initialized");
        return;
    }

    xSemaphoreTake(g_dp_entry_mutex, portMAX_DELAY); // 加锁
    for (int i = 0; i < g_dp_value_cnt; i++) {
        g_dp_entry[i].dpid = g_dp_value[i].dpid;
        g_dp_entry[i].is_recv = 0; // 初始化 is_recv 为 0，表示未接收
        // 根据 dpid 在 g_dp_mapping 中查找对应的映射
        const dp_mapping_t *mapping = get_dp_mapping_by_dpid(g_dp_entry[i].dpid);
        if (mapping == NULL) {
            g_dp_entry[i].len = 0; // 未知类型，长度设置为 0
            continue;
        }

        char value_str[64] = {0}; //#j调试代码：用于存储格式化后的值字符串

        // 动态处理 value 、length、type
        switch (mapping->type) {
            case DP_TYPE_RAW:
                g_dp_entry[i].len = strlen((const char *) g_dp_value[i].value.raw_data); // 获取原始数据的长度
                memcpy(g_dp_entry[i].value.raw_data, g_dp_value[i].value.raw_data, g_dp_entry[i].len); // 拷贝原始数据
                g_dp_entry[i].value.raw_data = g_dp_value[i].value.raw_data; // 获取原始数据
                g_dp_entry[i].type = DP_TYPE_RAW; // 设置类型为 DP_TYPE_RAW
//                snprintf(value_str, sizeof(value_str), "%s", g_dp_entry[i].value.raw_data);//#j调试代码
                break;

            case DP_TYPE_BOOL:
                g_dp_entry[i].len = 1; // 布尔类型长度固定为 1
                g_dp_entry[i].value.bool_data = g_dp_value[i].value.bool_data; // 获取布尔值
                g_dp_entry[i].type = DP_TYPE_BOOL; // 设置类型为 DP_TYPE_BOOL
//                snprintf(value_str, sizeof(value_str), "%s", g_dp_entry[i].value.bool_data ? "true" : "false");//#j调试代码
                break;

            case DP_TYPE_VALUE:
                g_dp_entry[i].len = 4;
                g_dp_entry[i].value.value_data = g_dp_value[i].value.value_data;
                g_dp_entry[i].type = DP_TYPE_VALUE; // 设置类型为 DP_TYPE_VALUE
//                snprintf(value_str, sizeof(value_str), "%lu", g_dp_entry[i].value.value_data);//#j调试代码
                break;

            case DP_TYPE_STRING:
                g_dp_entry[i].len = strlen((const char *) g_dp_entry[i].value.string_data);
                strncpy((char *) g_dp_entry[i].value.string_data, (const char *) g_dp_value[i].value.string_data,
                        g_dp_entry[i].len);
                g_dp_entry[i].type = DP_TYPE_STRING; // 设置类型为 DP_TYPE_STRING
//                snprintf(value_str, sizeof(value_str), "%s", g_dp_entry[i].value.string_data);//#j调试代码
                break;

            case DP_TYPE_ENUM:
                g_dp_entry[i].len = 1;
                g_dp_entry[i].value.enum_data = g_dp_value[i].value.enum_data;
                g_dp_entry[i].type = DP_TYPE_ENUM; // 设置类型为 DP_TYPE_ENUM
//                snprintf(value_str, sizeof(value_str), "%u", g_dp_entry[i].value.enum_data);//#j调试代码
                break;

            case DP_TYPE_BITMAP:
                g_dp_entry[i].len = get_bitmap_cnt(g_dp_entry[i].value.bitmap_data);
                g_dp_entry[i].value.bitmap_data = g_dp_value[i].value.bitmap_data;
                g_dp_entry[i].type = DP_TYPE_BITMAP; // 设置类型为 DP_TYPE_BITMAP
//                snprintf(value_str, sizeof(value_str), "%lu", g_dp_entry[i].value.bitmap_data);//#j调试代码
                break;

            default:
                LOGW_DEBUG(TAG_PROT, "Unknown type for dpid %d", g_dp_entry[i].dpid); // 警告日志：提示
                g_dp_entry[i].len = 0; // 未知类型，长度设置为 0
                snprintf(value_str, sizeof(value_str), "unknown"); //#j调试代码
        }

//        // 打印日志
//        LOGD_DEBUG(TAG_INFO,
//                   "g_dp_entry[%d] dpid=%d, type=%d, length=%d, value=%s",
//                   i,
//                   g_dp_entry[i].dpid,
//                   get_dp_type_by_dpid(g_dp_entry[i].dpid),
//                   g_dp_entry[i].length,
//                   value_str);
    }
    xSemaphoreGive(g_dp_entry_mutex); // 解锁
//    print_g_dp_entry(); // #j 调试代码：打印 g_dp_entry 的内容
}

/* 根据 dpid 更新运行时数据点单元表中的值 */
dp_entry_t *update_dp_entry_by_dpid(dp_entry_t *dp_entry) {
    LOGD_DEBUG(TAG_PROT, "update_dp_entry_by_dpid started. dpid=%d", dp_entry->dpid); //#j调试代码
    if (dp_entry == NULL) {
        LOGE_DEBUG(TAG_PROT, "Input parameter is NULL");
        return NULL;
    }

    xSemaphoreTake(g_dp_entry_mutex, portMAX_DELAY); // 加锁
    for (int i = 0; i < G_DP_ENTRY_CNT; i++) {
        if (g_dp_entry[i].dpid == dp_entry->dpid) {

            // 检查运行时数据点的类型是否与传入的 dp_unit 类型一致
            if (g_dp_entry[i].type != dp_entry->type) {
                LOGE_DEBUG(TAG_PROT, "Type mismatch for dpid %d: expected %d, got %d", dp_entry->dpid,
                           g_dp_entry[i].type, dp_entry->type);
                xSemaphoreGive(g_dp_entry_mutex); // 解锁
                return NULL;
            }

            // 检查运行时数据点的长度是否与传入的 dp_unit 长度一致
            if (g_dp_entry[i].len != dp_entry->len) {
                LOGE_DEBUG(TAG_PROT, "Length mismatch for dpid %d: expected %d, got %d", dp_entry->dpid,
                           g_dp_entry[i].len, dp_entry->len);
                xSemaphoreGive(g_dp_entry_mutex); // 解锁
                return NULL;
            }

            // 根据类型更新值
            switch (dp_entry->type) {
                case DP_TYPE_RAW:
                    memcpy(g_dp_entry[i].value.raw_data, dp_entry->value.raw_data, dp_entry->len);
                    break;

                case DP_TYPE_BOOL:
                    g_dp_entry[i].value.bool_data = dp_entry->value.bool_data;
                    break;

                case DP_TYPE_VALUE:
                    g_dp_entry[i].value.value_data = dp_entry->value.value_data;
                    break;

                case DP_TYPE_STRING:
                    strncpy((char *) g_dp_entry[i].value.string_data, (const char *) dp_entry->value.string_data,
                            dp_entry->len);
                    break;

                case DP_TYPE_ENUM:
                    g_dp_entry[i].value.enum_data = dp_entry->value.enum_data;
                    break;

                case DP_TYPE_BITMAP:
                    g_dp_entry[i].value.bitmap_data = dp_entry->value.bitmap_data;
                    break;

                default:
                    LOGW_DEBUG(TAG_PROT, "Unknown type for dpid %d", dp_entry->dpid);
                    g_dp_entry[i].len = 0;
                    return NULL;
            }
            xSemaphoreGive(g_dp_entry_mutex); // 解锁
            return &g_dp_entry[i];
        }
    }
    xSemaphoreGive(g_dp_entry_mutex); // 解锁
    return NULL;
}

/* 根据 dpid 查找其在 运行时数据点单元表 中的位置地址，用于获取其相关的所有数据 */
dp_entry_t *get_dp_entry_by_dpid(uint8_t dpid, dp_entry_t *dp_entry, uint8_t dp_entry_cnt) {
    LOGD_DEBUG(TAG_PROT, "get_dp_entry_by_dpid started. dpid=%d", dpid); //#j调试代码
    if (g_dp_entry_mutex == NULL) {
        LOGE_DEBUG(TAG_PROT, "g_dp_entry_mutex is not initialized");
        return NULL;
    }

    xSemaphoreTake(g_dp_entry_mutex, portMAX_DELAY); // 加锁
    for (int i = 0; i < dp_entry_cnt; i++) {
        if (dp_entry[i].dpid == dpid) {
            return &dp_entry[i]; // 返回指向运行时数据点单元表中与入参dpid匹配的 dp_entry_t 结构体的指针
        }
    }
    xSemaphoreGive(g_dp_entry_mutex); // 解锁
    return NULL; // 返回 NULL 表示未找到
}

/* 初始化 运行时数据点单元表 互斥锁 */
utils_err_t init_g_dp_entry_mutex(void) {
    // 检查是否已初始化（防止重复创建）
    if (g_dp_entry_mutex != NULL) {
        LOGW_DEBUG(TAG_TIMERS, "g_dp_entry_mutex already initialized");
        return UTILS_OK;
    }
    g_dp_entry_mutex = xSemaphoreCreateMutex();

    if (g_dp_entry_mutex == NULL) {
        LOGE_DEBUG(TAG_TIMERS, "Failed to create g_dp_entry_mutex");
        return UTILS_FAIL;
    }

    LOGI_DEBUG(TAG_TIMERS, "g_dp_entry_mutex created successfully");
    return UTILS_OK;
}

/* ---------- 4 以上为 运行时数据点单元表 相关函数 ---------- */
/******************************************************************************
                                WARNING!!!
此代码为SDK内部调用,请按照实际dp数据实现函数内部数据
******************************************************************************/

#ifdef SUPPORT_MCU_FIRM_UPDATE
/**
 * @brief  升级包大小选择
 * @param[in] {package_sz} 升级包大小
 * @ref           0x00: 256byte (默认)
 * @ref           0x01: 512byte
 * @ref           0x02: 1024byte
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void upgrade_package_choose(unsigned char package_sz)
{
#error "请自行实现请自行实现升级包大小选择代码,完成后请删除该行"
    unsigned short send_len = 0;
    send_len = set_wifi_uart_byte(send_len, package_sz);
    wifi_uart_write_frame(UPDATE_START_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  MCU进入固件升级模式
 * @param[in] {value} 固件缓冲区
 * @param[in] {position} 当前数据包在于固件位置
 * @param[in] {length} 当前固件包长度(固件包长度为0时,表示固件包发送完成)
 * @return Null
 * @note   MCU需要自行实现该功能
 */
unsigned char mcu_firm_update_handle(const unsigned char value[],unsigned long position,unsigned short length)
{
#error "请自行完成MCU固件升级代码,完成后请删除该行"
    if(length == 0) {
        //固件数据发送完成

    }else {
        //固件数据处理

    }

    return SUCCESS;
}
#endif

#ifdef SUPPORT_GREEN_TIME
/**
 * @brief  获取到的格林时间
 * @param[in] {time} 获取到的格林时间数据
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void mcu_get_greentime(unsigned char time[])
{
#error "请自行完成相关代码,并删除该行"
    /*
    time[0] 为是否获取时间成功标志，为 0 表示失败，为 1表示成功
    time[1] 为年份，0x00 表示 2000 年
    time[2] 为月份，从 1 开始到12 结束
    time[3] 为日期，从 1 开始到31 结束
    time[4] 为时钟，从 0 开始到23 结束
    time[5] 为分钟，从 0 开始到59 结束
    time[6] 为秒钟，从 0 开始到59 结束
    */
    if(time[0] == 1) {
        //正确接收到wifi模组返回的格林数据

    }else {
        //获取格林时间出错,有可能是当前wifi模组未联网
    }
}
#endif

#ifdef SUPPORT_MCU_RTC_CHECK
/**
 * @brief  MCU校对本地RTC时钟
 * @param[in] {time} 获取到的格林时间数据
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void mcu_write_rtctime(unsigned char time[])
{
//    #error "请自行完成RTC时钟写入代码,并删除该行"
    /*
    Time[0] 为是否获取时间成功标志，为 0 表示失败，为 1表示成功
    Time[1] 为年份，0x00 表示 2000 年
    Time[2] 为月份，从 1 开始到12 结束
    Time[3] 为日期，从 1 开始到31 结束
    Time[4] 为时钟，从 0 开始到23 结束
    Time[5] 为分钟，从 0 开始到59 结束
    Time[6] 为秒钟，从 0 开始到59 结束
    Time[7] 为星期，从 1 开始到 7 结束，1代表星期一
   */
    // 将时间转换为RTC可以接受的格式
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef DateToUpdate = {0};

    // 设置时间
    sTime.Hours = time[4];
    sTime.Minutes = time[5];
    sTime.Seconds = time[6];
    if(HAL_RTC_SetTime(&g_rtc_handle, &sTime, RTC_FORMAT_BIN) != HAL_OK) {
        // 错误处理
        printf("RTC set time failed\n");
    }

    // 设置日期
    DateToUpdate.WeekDay = time[7];
    DateToUpdate.Month = time[2];
    DateToUpdate.Date = time[3];
    DateToUpdate.Year = time[1]; // 注意：这里可能需要根据实际情况转换年份格式
    if(HAL_RTC_SetDate(&g_rtc_handle, &DateToUpdate, RTC_FORMAT_BIN) != HAL_OK) {
        // 错误处理
        printf("RTC set date failed\n");
    }

    if(time[0] == 1) {
        //正确接收到wifi模组返回的本地时钟数据

    }else {
        //获取本地时钟数据出错,有可能是当前wifi模组未联网
    }
}
#endif

#ifdef WIFI_TEST_ENABLE

/**
 * @brief  wifi功能测试反馈
 * @param[in] {result} wifi功能测试结果
 * @ref       0: 失败
 * @ref       1: 成功
 * @param[in] {rssi} 测试成功表示wifi信号强度/测试失败表示错误类型
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void wifi_test_result(unsigned char result, unsigned char rssi) {
//    #error "请自行实现wifi功能测试成功/失败代码,完成后请删除该行"
    if (result == 0) {
        //测试失败
        if (rssi == 0x00) {
            //未扫描到名称为iot路由器,请检查
        } else if (rssi == 0x01) {
            //模组未授权
        }
    } else {
        //测试成功
        //rssi为信号强度(0-100, 0信号最差，100信号最强)
    }
}

#endif

#ifdef WEATHER_ENABLE
/**
* @brief  mcu打开天气服务
 * @param  Null
 * @return Null
 */
void mcu_open_weather(void)
{
    int i = 0;
    char buffer[13] = {0};
    unsigned char weather_len = 0;
    unsigned short send_len = 0;

    weather_len = sizeof(weather_choose) / sizeof(weather_choose[0]);

    for(i=0;i<weather_len;i++) {
        buffer[0] = sprintf(buffer+1,"w.%s",weather_choose[i]);
        send_len = set_wifi_uart_buffer(send_len, (unsigned char *)buffer, buffer[0]+1);
    }

#error "请根据提示，自行完善打开天气服务代码，完成后请删除该行"
    /*
    //当获取的参数有和时间有关的参数时(如:日出日落)，需要搭配t.unix或者t.local使用，需要获取的参数数据是按照格林时间还是本地时间
    buffer[0] = sprintf(buffer+1,"t.unix"); //格林时间   或使用  buffer[0] = sprintf(buffer+1,"t.local"); //本地时间
    send_len = set_wifi_uart_buffer(send_len, (unsigned char *)buffer, buffer[0]+1);
    */

    buffer[0] = sprintf(buffer+1,"w.date.%d",WEATHER_FORECAST_DAYS_NUM);
    send_len = set_mcu_uart_buffer(send_len, (unsigned char *)buffer, buffer[0]+1);

    wifi_uart_write_frame(WEATHER_OPEN_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  打开天气功能返回用户自处理函数
 * @param[in] {res} 打开天气功能返回结果
 * @ref       0: 失败
 * @ref       1: 成功
 * @param[in] {err} 错误码
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void weather_open_return_handle(unsigned char res, unsigned char err)
{
#error "请自行完成打开天气功能返回数据处理代码,完成后请删除该行"
    unsigned char err_num = 0;

    if(res == 1) {
        //打开天气返回成功
    }else if(res == 0) {
        //打开天气返回失败
        //获取错误码
        err_num = err;
    }
}

/**
 * @brief  天气数据用户自处理函数
 * @param[in] {name} 参数名
 * @param[in] {type} 参数类型
 * @ref       0: int 型
 * @ref       1: string 型
 * @param[in] {data} 参数值的地址
 * @param[in] {day} 哪一天的天气  0:表示当天 取值范围: 0~6
 * @ref       0: 今天
 * @ref       1: 明天
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void weather_data_user_handle(char *name, unsigned char type, const unsigned char *data, char day)
{
#error "这里仅给出示例，请自行完善天气数据处理代码,完成后请删除该行"
    int value_int;
    char value_string[50];//由于有的参数内容较多，这里默认为50。您可以根据定义的参数，可以适当减少该值

    my_memset(value_string, '\0', 50);

    //首先获取数据类型
    if(type == 0) { //参数是INT型
        value_int = data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3];
    }else if(type == 1) {
        my_strcpy(value_string, data);
    }

    //注意要根据所选参数类型来获得参数值！！！
    if(my_strcmp(name, "temp") == 0) {
        printf("day=%d temp value is=%d\n", day, value_int);          //int 型
    }else if(my_strcmp(name, "humidity") == 0) {
        printf("day=%d humidity value is=%d\n", day, value_int);      //int 型
    }else if(my_strcmp(name, "pm25") == 0) {
        printf("day=%d pm25 value is=%d\n", day, value_int);          //int 型
    }else if(my_strcmp(name, "condition") == 0) {
        printf("day=%d condition value is=%s\n", day, value_string);  //string 型
    }
}
#endif

#ifdef MCU_DP_UPLOAD_SYN
/**
 * @brief  状态同步上报结果
 * @param[in] {result} 结果
 * @ref       0: 失败
 * @ref       1: 成功
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void get_upload_syn_result(unsigned char result)
{
#error "请自行完成状态同步上报结果代码,并删除该行"

    if(result == 0) {
        //同步上报出错
    }else {
        //同步上报成功
    }
}
#endif

#ifdef GET_WIFI_STATUS_ENABLE
/**
 * @brief  获取 WIFI 状态结果
 * @param[in] {result} 指示 WIFI 工作状态
 * @ref       0x00: wifi状态 1 smartconfig 配置状态
 * @ref       0x01: wifi状态 2 AP 配置状态
 * @ref       0x02: wifi状态 3 WIFI 已配置但未连上路由器
 * @ref       0x03: wifi状态 4 WIFI 已配置且连上路由器
 * @ref       0x04: wifi状态 5 已连上路由器且连接到云端
 * @ref       0x05: wifi状态 6 WIFI 设备处于低功耗模式
 * @ref       0x06: wifi状态 7 WIFI 设备处于smartconfig&AP配置状态
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void get_wifi_status(unsigned char result)
{
#error "请自行完成获取 WIFI 状态结果代码,并删除该行"

    switch(result) {
        case 0:
            //wifi工作状态1
        break;

        case 1:
            //wifi工作状态2
        break;

        case 2:
            //wifi工作状态3
        break;

        case 3:
            //wifi工作状态4
        break;

        case 4:
            //wifi工作状态5
        break;

        case 5:
            //wifi工作状态6
        break;

        case 6:
            //wifi工作状态7
        break;

        default:break;
    }
}
#endif

#ifdef WIFI_STREAM_ENABLE
/**
 * @brief  流服务发送结果
 * @param[in] {result} 结果
 * @ref       0x00: 成功
 * @ref       0x01: 流服务功能未开启
 * @ref       0x02: 流服务器未连接成功
 * @ref       0x03: 数据推送超时
 * @ref       0x04: 传输的数据长度错误
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void stream_trans_send_result(unsigned char result)
{
#error "这里仅给出示例，请自行完善流服务发送结果处理代码,完成后请删除该行"
    switch(result) {
        case 0x00:
            //成功
        break;

        case 0x01:
            //流服务功能未开启
        break;

        case 0x02:
            //流服务器未连接成功
        break;

        case 0x03:
            //数据推送超时
        break;

        case 0x04:
            //传输的数据长度错误
        break;

        default:break;
    }
}

/**
 * @brief  多地图流服务发送结果
 * @param[in] {result} 结果
 * @ref       0x00: 成功
 * @ref       0x01: 失败
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void maps_stream_trans_send_result(unsigned char result)
{
#error "这里仅给出示例，请自行完善多地图流服务发送结果处理代码,完成后请删除该行"
    switch(result) {
        case 0x00:
            //成功
        break;

        case 0x01:
            //失败
        break;

        default:break;
    }
}
#endif

#ifdef WIFI_CONNECT_TEST_ENABLE
/**
 * @brief  路由信息接收结果通知
 * @param[in] {result} 模组是否成功接收到正确的路由信息
 * @ref       0x00: 失败
 * @ref       0x01: 成功
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void wifi_connect_test_result(unsigned char result)
{
#error "请自行实现wifi功能测试成功/失败代码,完成后请删除该行"
    if(result == 0) {
        //路由信息接收失败，请检查发出的路由信息包是否是完整的JSON数据包
    }else {
        //路由信息接收成功，产测结果请注意WIFI_STATE_CMD指令的wifi工作状态
    }
}
#endif

#ifdef GET_MODULE_MAC_ENABLE
/**
 * @brief  获取模组mac结果
 * @param[in] {mac} 模组MAC 数据
 * @ref       mac[0]: 为是否获取mac成功标志，0x00 表示成功，0x01 表示失败
 * @ref       mac[1]~mac[6]: 当获取 MAC地址标志位如果mac[0]为成功，则表示模组有效的MAC地址
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void mcu_get_mac(unsigned char mac[])
{
#error "请自行完成mac获取代码,并删除该行"
    /*
    mac[0]为是否获取mac成功标志，0x00 表示成功，为0x01表示失败
    mac[1]~mac[6]:当获取 MAC地址标志位如果mac[0]为成功，则表示模组有效的MAC地址
   */

    if(mac[0] == 1) {
        //获取mac出错
    }else {
        //正确接收到wifi模组返回的mac地址
    }
}
#endif

#ifdef GET_IR_STATUS_ENABLE
/**
 * @brief  获取红外状态结果
 * @param[in] {result} 指示红外状态
 * @ref       0x00: 红外状态 1 正在发送红外码
 * @ref       0x01: 红外状态 2 发送红外码结束
 * @ref       0x02: 红外状态 3 红外学习开始
 * @ref       0x03: 红外状态 4 红外学习结束
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void get_ir_status(unsigned char result)
{
#error "请自行完成红外状态代码,并删除该行"
    switch(result) {
        case 0:
            //红外状态 1
        break;

        case 1:
            //红外状态 2
        break;

        case 2:
            //红外状态 3
        break;

        case 3:
            //红外状态 4
        break;

        default:break;
    }

    wifi_uart_write_frame(GET_IR_STATUS_CMD, MCU_TX_VER, 0);
}
#endif

#ifdef IR_TX_RX_TEST_ENABLE
/**
 * @brief  红外进入收发产测结果通知
 * @param[in] {result} 模组是否成功接收到正确的信息
 * @ref       0x00: 失败
 * @ref       0x01: 成功
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void ir_tx_rx_test_result(unsigned char result)
{
#error "请自行实现红外进入收发产测功能测试成功/失败代码,完成后请删除该行"
    if(result == 0) {
        //红外进入收发产测成功
    }else {
        //红外进入收发产测失败，请检查发出的数据包
    }
}
#endif

#ifdef FILE_DOWNLOAD_ENABLE
/**
 * @brief  文件下载包大小选择
 * @param[in] {package_sz} 文件下载包大小
 * @ref       0x00: 256 byte (默认)
 * @ref       0x01: 512 byte
 * @ref       0x02: 1024 byte
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void file_download_package_choose(unsigned char package_sz)
{
#error "请自行实现请自行实现文件下载包大小选择代码,完成后请删除该行"
    unsigned short send_len = 0;
    send_len = set_wifi_uart_byte(send_len, package_sz);
    wifi_uart_write_frame(FILE_DOWNLOAD_START_CMD, MCU_TX_VER, send_len);
}

/**
 * @brief  文件包下载模式
 * @param[in] {value} 数据缓冲区
 * @param[in] {position} 当前数据包在于文件位置
 * @param[in] {length} 当前文件包长度(长度为0时,表示文件包发送完成)
 * @return 数据处理结果
 * -           0(ERROR): 失败
 * -           1(SUCCESS): 成功
 * @note   MCU需要自行实现该功能
 */
unsigned char file_download_handle(const unsigned char value[],unsigned long position,unsigned short length)
{
#error "请自行完成文件包下载代码,完成后请删除该行"
    if(length == 0) {
        //文件包数据发送完成

    }else {
        //文件包数据处理

    }

    return SUCCESS;
}
#endif

#ifdef MODULE_EXPANDING_SERVICE_ENABLE
/**
 * @brief  打开模组时间服务通知结果
 * @param[in] {value} 数据缓冲区
 * @param[in] {length} 数据长度
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void open_module_time_serve_result(const unsigned char value[], unsigned short length)
{
#error "请自行实现模组时间服务通知结果代码,完成后请删除该行"
    unsigned char sub_cmd = value[0];

    switch(sub_cmd) {
        case 0x01: { //子命令  打开模组时间服务通知
            if(0x02 != length) {
                //数据长度错误
                return;
            }

            if(value[1] == 0) {
                //服务开启成功
            }else {
                //服务开启失败
            }
        }
        break;

        case 0x02: {  //子命令  模组时间服务通知
            if(0x09 != length) {
                //数据长度错误
                return;
            }

            unsigned char time_type = value[1]; //0x00:格林时间  0x01:本地时间
            unsigned char time_data[7];

            my_memcpy(time_data, value + 2, length - 2);
            /*
            Data[0]为年份, 0x00表示2000年
            Data[1]为月份，从1开始到12结束
            Data[2]为日期，从1开始到31结束
            Data[3]为时钟，从0开始到23结束
            Data[4]为分钟，从0开始到59结束
            Data[5]为秒钟，从0开始到15结束
            Data[6]为星期，从1开始到7结束，1代表星期一
            */

            //在此处添加时间数据处理代码，time_type为时间类型

            unsigned short send_len = 0;
            send_len = set_wifi_uart_byte(send_len,sub_cmd);
            wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
        }
        break;

        case 0x03: {  //子命令  主动请求天气服务数据
            if(0x02 != length) {
                //数据长度错误
                return;
            }

            if(value[1] == 0) {
                //成功
            }else {
                //失败
            }
        }
        break;

        case 0x04: {  //子命令  打开模组重置状态通知
            if(0x02 != length) {
                //数据长度错误
                return;
            }

            if(value[1] == 0) {
                //成功
            }else {
                //失败
            }
        }
        break;

        case 0x05: {  //子命令  模组重置状态通知
            if(0x02 != length) {
                //数据长度错误
                return;
            }

            switch(value[1]) {
                case 0x00:
                    //模组本地重置

                break;
                case 0x01:
                    //APP远程重置

                break;
                case 0x02:
                    //APP恢复出厂重置

                break;
                default:break;
            }

            unsigned short send_len = 0;
            send_len = set_wifi_uart_byte(send_len, sub_cmd);
            wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
        }
        break;

        default:break;
    }
}
#endif

#ifdef BLE_RELATED_FUNCTION_ENABLE
/**
 * @brief  蓝牙功能性测试结果
 * @param[in] {value} 数据缓冲区
 * @param[in] {length} 数据长度
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void BLE_test_result(const unsigned char value[], unsigned short length)
{
#error "请自行实现蓝牙功能性测试结果代码,完成后请删除该行"
    unsigned char sub_cmd = value[0];

    if(0x03 != length) {
        //数据长度错误
        return;
    }

    if(0x01 != sub_cmd) {
        //子命令错误
        return;
    }

    unsigned char result = value[1];
    unsigned char rssi = value[2];

    if(result == 0) {
        //测试失败
        if(rssi == 0x00) {
            //未扫描到名称为 ty_mdev蓝牙信标,请检查
        }else if(rssi == 0x01) {
            //模组未授权
        }
    }else if(result == 0x01) {
        //测试成功
        //rssi为信号强度(0-100, 0信号最差，100信号最强)
    }
}
#endif

#ifdef VOICE_MODULE_PROTOCOL_ENABLE
/**
 * @brief  获取语音状态码结果
 * @param[in] {result} 语音状态码
 * @ref       0x00: 空闲
 * @ref       0x01: mic静音状态
 * @ref       0x02: 唤醒
 * @ref       0x03: 正在录音
 * @ref       0x04: 正在识别
 * @ref       0x05: 识别成功
 * @ref       0x06: 识别失败
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void get_voice_state_result(unsigned char result)
{
#error "请自行实现获取语音状态码结果处理代码,完成后请删除该行"
    switch(result) {
        case 0:
            //空闲
        break;

        case 1:
            //mic静音状态
        break;

        case 2:
            //唤醒
        break;

        case 3:
            //正在录音
        break;

        case 4:
            //正在识别
        break;

        case 5:
            //识别成功
        break;

        case 6:
            //识别失败
        break;

      default:break;
    }
}

/**
 * @brief  MIC静音设置结果
 * @param[in] {result} 语音状态码
 * @ref       0x00: mic 开启
 * @ref       0x01: mic 静音
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void set_voice_MIC_silence_result(unsigned char result)
{
#error "请自行实现MIC静音设置处理代码,完成后请删除该行"
    if(result == 0) {
        //mic 开启
    }else {
        //mic 静音
    }
}

/**
 * @brief  speaker音量设置结果
 * @param[in] {result} 音量值
 * @ref       0~10: 音量范围
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void set_speaker_voice_result(unsigned char result)
{
#error "请自行实现speaker音量设置结果处理代码,完成后请删除该行"

}

/**
 * @brief  音频产测结果
 * @param[in] {result} 音频产测状态
 * @ref       0x00: 关闭音频产测
 * @ref       0x01: mic1音频环路测试
 * @ref       0x02: mic2音频环路测试
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void voice_test_result(unsigned char result)
{
#error "请自行实现音频产测结果处理代码,完成后请删除该行"
    if(result == 0x00) {
        //关闭音频产测
    }else if(result == 0x01) {
        //mic1音频环路测试
    }else if(result == 0x02) {
        //mic2音频环路测试
    }
}

/**
 * @brief  唤醒产测结果
 * @param[in] {result} 唤醒返回值
 * @ref       0x00: 唤醒成功
 * @ref       0x01: 唤醒失败(10s超时失败)
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void voice_awaken_test_result(unsigned char result)
{
#error "请自行实现唤醒产测结果处理代码,完成后请删除该行"
    if(result == 0x00) {
        //唤醒成功
    }else if(result == 0x01) {
        //唤醒失败
    }
}

/**
 * @brief  语音模组扩展功能
 * @param[in] {value} 数据缓冲区
 * @param[in] {length} 数据长度
 * @return Null
 * @note   MCU需要自行实现该功能
 */
void voice_module_extend_fun(const unsigned char value[], unsigned short length)
{
    unsigned char sub_cmd = value[0];
    unsigned char play;
    unsigned char bt_play;
    unsigned short send_len = 0;

    switch(sub_cmd) {
        case 0x00: { //子命令  MCU功能设置
            if(0x02 != length) {
                //数据长度错误
                return;
            }

            if(value[1] == 0) {
                //成功
            }else {
                //失败
            }
        }
        break;

        case 0x01: {  //子命令  状态通知
            if(0x02 > length) {
                //数据长度错误
                return;
            }

            unsigned char play = 0xff;
            unsigned char bt_play = 0xff;

            const char *str_buff = (const char *)&value[1];
            const char *str_result = NULL;

            str_result = strstr(str_buff,"play") + my_strlen("play") + 2;
            if(NULL == str_result) {
                //数据错误
                goto ERR_EXTI;
            }

            if(0 == memcmp(str_result, "true", my_strlen("true"))) {
                play = 1;
            }else if(0 == memcmp(str_result, "false", my_strlen("false"))) {
                play = 0;
            }else {
                //数据错误
                goto ERR_EXTI;
            }

            str_result = strstr(str_buff,"bt_play") + my_strlen("bt_play") + 2;
            if(NULL == str_result) {
                //数据错误
                goto ERR_EXTI;
            }

            if(0 == memcmp(str_result, "true", my_strlen("true"))) {
                bt_play = 1;
            }else if(0 == memcmp(str_result, "false", my_strlen("false"))) {
                bt_play = 0;
            }else {
                //数据错误
                goto ERR_EXTI;
            }

#error "请自行实现语音模组状态通知处理代码,完成后请删除该行"
            //MCU设置暂仅支持”播放/暂停” ”蓝牙开关”
            //play    播放/暂停功能  1(播放) / 0(暂停)
            //bt_play 蓝牙开关功能   1(开)   / 0(关)



            send_len = 0;
            send_len = set_wifi_uart_byte(send_len, sub_cmd);
            send_len = set_wifi_uart_byte(send_len, 0x00);
            wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
        }
        break;

        default:break;
    }

    return;

ERR_EXTI:
    send_len = 0;
    send_len = set_wifi_uart_byte(send_len, sub_cmd);
    send_len = set_wifi_uart_byte(send_len, 0x01);
    wifi_uart_write_frame(MODULE_EXTEND_FUN_CMD, MCU_TX_VER, send_len);
    return;
}
#endif




