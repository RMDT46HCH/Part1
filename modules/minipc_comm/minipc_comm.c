#include "minipc_comm.h"
#include "bsp_tim.h"
#include "buzzer.h"
#include "led.h"
#include "string.h"
#include <stdint.h>
#include "daemon.h"

static MiniPC_Control_Data_t minipc_recv_data;

static USARTInstance *minipc_usart_instance;
static DaemonInstance *minipc_daemon_instance;
static uint8_t minipc_init_flag = 0;
static uint8_t HeaderCheck(uint8_t *rx_buf)
{
    if (rx_buf[0]==MINIPC_HEADER) 
    {
        return 1;
    }
    return 0;
}

// 改进的数据解析函数，使用滑动窗口查找帧头
static uint8_t GetProtocolRecvInfo(uint8_t *rx_buf, MiniPC_Control_Data_t *recv_data)
{
    // 使用滑动窗口查找帧头
    uint8_t offset = 0;
    while (offset <= (MINIPC_SIZE*2 - sizeof(MiniPC_Control_Data_t))) {
        if (rx_buf[offset] == MINIPC_HEADER) {
            break;
        }
        offset++;
    }
    
    // 如果没有找到帧头，则返回失败
    if (offset > (MINIPC_SIZE*2 - sizeof(MiniPC_Control_Data_t))) {
        return 0;
    }
    
    // 将数据移至正确位置
    if (offset > 0) {
        memmove(rx_buf, &rx_buf[offset], MINIPC_SIZE*2 - offset);
    }
    
    // 提取数据
    recv_data->header = rx_buf[0];
    recv_data->servo.yaw_angle = rx_buf[1];
    recv_data->servo.pitch_angle = rx_buf[2];
    
    return 1; // 成功解析
}

static void DecodeMiniPC()
{
    MiniPC_Control_Data_t temp_data;
    DaemonReload(minipc_daemon_instance);

    if (GetProtocolRecvInfo(minipc_usart_instance->recv_buff, &temp_data)) 
    {
        minipc_recv_data = temp_data;
    }
}

static void MiniPCOfflineCallback()
{
    USARTServiceInit(minipc_usart_instance);
}

MiniPC_Control_Data_t *MinipcCommInit(UART_HandleTypeDef *_handle)
{
    USART_Init_Config_s conf;
    conf.module_callback = DecodeMiniPC;
    conf.recv_buff_size = MINIPC_SIZE*2;
    conf.usart_handle = _handle;
    minipc_usart_instance = USARTRegister(&conf);

    // 用于判断小电脑通信是否离线
    Daemon_Init_Config_s daemon_conf = {
        .callback = MiniPCOfflineCallback, // 离线时调用的回调函数,会重启串口接收
        .owner_id = minipc_usart_instance,
        .reload_count = 10,
        .init_count = 10,
        .tim_config = 
        {
            .htim = &htim4,
        },
    };
    minipc_daemon_instance = DaemonRegister(&daemon_conf);
    minipc_init_flag = 1;
    return &minipc_recv_data;
}

uint8_t MiniPCIsOnline()
{
    if (minipc_init_flag)
        return DaemonIsOnline(minipc_daemon_instance);
    return 0;
}