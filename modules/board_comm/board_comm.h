#ifndef BOARD_COMM_H
#define BOARD_COMM_H
#include "bsp_usart.h"
#include "stdint.h"
#define  BOARD_HEADER 0xA5

#define  BOARD_SIZE 28
#define CMD_LED 0X01
#define CMD_BUZZER 0X02
#define CMD_SERVO 0X03




typedef struct
{
    uint8_t header;
    uint8_t cmd_id;
    uint8_t data_length;
    struct
    {
        uint8_t led_type;
        uint8_t led_mode;
    }led;
    struct
    {
        uint8_t buzzer_mode;
    }buzzer;
    struct
    {
        uint8_t yaw_angle;
        uint8_t pitch_angle;
    }servo;
}Board_Control_Data_t;


// 命令处理函数指针类型
typedef void (*CommandRecvHandler)(uint8_t *rx_buf,Board_Control_Data_t *data);
typedef void (*CommandSendHandler)(Board_Control_Data_t *send_data, uint8_t *tx_buf);

// 命令处理表项结构
typedef struct 
{
    uint8_t command;
    CommandSendHandler send_handler;
    uint8_t data_length;  // 添加数据包总长度字段
} SendCommandHandlerEntry;

// 命令处理表项结构
typedef struct 
{
    uint8_t command;
    CommandRecvHandler recv_handler;
    uint8_t data_length;  // 添加数据包总长度字段
} RecvCommandHandlerEntry;



Board_Control_Data_t *BoardCommInit(UART_HandleTypeDef *_handle);
void SendCommandData(uint8_t command);  // 更新函数声明
uint8_t BoardCommIsOnline();
void SetControlSendData(uint8_t led_type, uint8_t led_mode, uint8_t buzzer_mode, uint8_t yaw_angle, uint8_t pitch_angle);

#endif // !BOARD_COMM_H