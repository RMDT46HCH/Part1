#ifndef REMOTE_CONTROL_H
#define REMOTE_CONTROL_H
#include <stdint.h>
#include "main.h"
#include "usart.h"
// 检查接收值是否出错
#define RC_CH_VALUE_MIN ((uint16_t)364)
#define RC_CH_VALUE_OFFSET ((uint16_t)1024)
#define RC_CH_VALUE_MAX ((uint16_t)1684)

/* ----------------------- RC Switch Definition----------------------------- */
#define RC_SW_UP ((uint16_t)1)   // 开关向上时的值
#define RC_SW_MID ((uint16_t)3)  // 开关中间时的值
#define RC_SW_DOWN ((uint16_t)2) // 开关向下时的值
// 三个判断开关状态的宏
#define switch_is_down(s) (s == RC_SW_DOWN)
#define switch_is_mid(s) (s == RC_SW_MID)
#define switch_is_up(s) (s == RC_SW_UP)

/* ----------------------- Data Struct ------------------------------------- */
typedef struct
{
    struct
    {
        int16_t rocker_left_x; // 左水平
        int16_t rocker_left_y; // 左竖直
        int16_t rocker_right_x; // 右水平
        int16_t rocker_right_y; // 右竖直
        uint8_t switch_left;  // 左侧开关
        uint8_t switch_right; // 右侧开关
    } rc;
} RC_ctrl_t;

RC_ctrl_t *RemoteControlInit(UART_HandleTypeDef *rc_usart_handle);
uint8_t RemoteControlIsOnline();
#endif