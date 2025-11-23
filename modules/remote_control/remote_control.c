#include "remote_control.h"
#include "bsp_usart.h"
#include <stdint.h>
#include <string.h>
#include "stdlib.h"
#include "daemon.h"
#define REMOTE_CONTROL_FRAME_SIZE 18u // 遥控器接收的buffer大小

// 遥控器数据
static RC_ctrl_t *rc_ctrl_data;

static USARTInstance *rc_usart_instance;
static DaemonInstance *rc_daemon_instance;
static uint8_t rc_init_flag = 0;
/**
@brief 矫正遥控器摇杆的值,超过660或者小于-660的值都认为是无效值,置0
*/

static void RectifyRCjoystick()
{
    for (uint8_t i = 0; i < 5; ++i)
    if (abs(*(&rc_ctrl_data->rc.rocker_left_x + i)) > 660)
    *(&rc_ctrl_data->rc.rocker_left_x + i) = 0;
}

/**
@brief 遥控器数据解析
@param sbus_buf 接收buffer
*/

static void sbus_to_rc(const uint8_t *sbus_buf)
{
    // 摇杆,直接解算时减去偏置
    rc_ctrl_data->rc.rocker_right_x = ((sbus_buf[0] | (sbus_buf[1] << 8)) & 0x07ff) - RC_CH_VALUE_OFFSET;                              //!< Channel 0
    rc_ctrl_data->rc.rocker_right_y = (((sbus_buf[1] >> 3) | (sbus_buf[2] << 5)) & 0x07ff) - RC_CH_VALUE_OFFSET;                       //!< Channel 1
    rc_ctrl_data->rc.rocker_left_x = (((sbus_buf[2] >> 6) | (sbus_buf[3] << 2) | (sbus_buf[4] << 10)) & 0x07ff) - RC_CH_VALUE_OFFSET; //!< Channel 2
    rc_ctrl_data->rc.rocker_left_y = (((sbus_buf[4] >> 1) | (sbus_buf[5] << 7)) & 0x07ff) - RC_CH_VALUE_OFFSET;                       //!< Channel 3
    RectifyRCjoystick();
    // 开关,0左1右
    rc_ctrl_data->rc.switch_right = ((sbus_buf[5] >> 4) & 0x0003);     //!< Switch right
    rc_ctrl_data->rc.switch_left = ((sbus_buf[5] >> 4) & 0x000C) >> 2; //!< Switch left
}
/**
@brief 对sbus_to_rc的简单封装,用于注册到bsp_usart的回调函数中
*/
static void RemoteControlRxCallback()
{
    DaemonReload(rc_daemon_instance);
    sbus_to_rc(rc_usart_instance->recv_buff); // 进行协议解析
}
static void RemoteControlOfflineCallback()
{
    sbus_to_rc(rc_usart_instance->recv_buff); // 进行协议解析
    USARTServiceInit(rc_usart_instance);
}

RC_ctrl_t *RemoteControlInit(UART_HandleTypeDef *rc_usart_handle)
{
    RC_ctrl_t *rc_ctrl = (RC_ctrl_t *)malloc(sizeof(RC_ctrl_t));
    memset(rc_ctrl, 0, sizeof(RC_ctrl_t));
    USART_Init_Config_s conf;
    conf.module_callback = RemoteControlRxCallback;
    conf.usart_handle = rc_usart_handle;
    conf.recv_buff_size = REMOTE_CONTROL_FRAME_SIZE;
    rc_usart_instance = USARTRegister(&conf);
    rc_ctrl_data =rc_ctrl;

    Daemon_Init_Config_s daemon_conf = {
        .callback = RemoteControlOfflineCallback, // 离线时调用的回调函数,会重启串口接收
        .owner_id = rc_usart_instance,
        .reload_count = 10,
        .init_count = 10,
        .tim_config = 
        {
            .htim = &htim4,
        },
    };
    rc_daemon_instance = DaemonRegister(&daemon_conf);
    rc_init_flag = 1;



    return rc_ctrl;
}

uint8_t RemoteControlIsOnline()
{
    if (rc_init_flag)
        return DaemonIsOnline(rc_daemon_instance);
    return 0;
}
