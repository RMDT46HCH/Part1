#include "board_comm.h"
#include "buzzer.h"
#include "led.h"
#include "string.h"
#include <stdint.h>
#include "daemon.h"

static Board_Control_Data_t board_recv_data;
static Board_Control_Data_t board_send_data;

static USARTInstance *board_usart_instance;
static DaemonInstance *board_daemon_instance;
static uint8_t board_init_flag = 0;

// ==================== 接收数据处理 ====================

static uint8_t HeaderCheck(uint8_t *rx_buf)
{
    return (rx_buf[0] == BOARD_HEADER) ? 1 : 0;
}

static void GetProtocolLedData(uint8_t *rx_buf, Board_Control_Data_t *recv_data)
{
    recv_data->data_length = rx_buf[2];
    recv_data->led.led_type = rx_buf[3];
    recv_data->led.led_mode = rx_buf[4];
}

static void GetProtocolBuzzerData(uint8_t *rx_buf, Board_Control_Data_t *recv_data)
{    
    recv_data->data_length = rx_buf[2];
    recv_data->buzzer.buzzer_mode = rx_buf[3];
}

static void GetProtocolServoData(uint8_t *rx_buf, Board_Control_Data_t *recv_data)
{
    recv_data->data_length = rx_buf[2];
    recv_data->servo.yaw_angle = rx_buf[3];
    recv_data->servo.pitch_angle = rx_buf[4];
}

// 接收命令处理表
static const RecvCommandHandlerEntry RecvCommandHandlerTable[] = 
{
    {CMD_LED,    GetProtocolLedData, 5},
    {CMD_BUZZER, GetProtocolBuzzerData, 4},
    {CMD_SERVO,  GetProtocolServoData, 5},
};

#define COMMAND_RECV_HANDLER_TABLE_SIZE (sizeof(RecvCommandHandlerTable) / sizeof(RecvCommandHandlerEntry))

static void GetProtocolRecvInfo(uint8_t *rx_buf)
{
    if (rx_buf == NULL) {
        return;
    }
    // 使用滑动窗口查找帧头
    uint8_t offset = 0;
    while (offset <= (BOARD_SIZE - sizeof(Board_Control_Data_t))) 
    {
        if (rx_buf[offset] == BOARD_HEADER) 
        {
            break;
        }
        offset++;
    }

    // 如果没有找到帧头，则返回失败
    if (offset > (BOARD_SIZE - sizeof(Board_Control_Data_t))) 
    {
        return;
    }

    // 将数据移至正确位置
    if (offset > 0) 
    {
        memmove(rx_buf, &rx_buf[offset], BOARD_SIZE - offset);
    }
    
    // 写入帧头数据，用于判断是否开始存储数据
    if (rx_buf[0] == BOARD_HEADER)
    {
        board_recv_data.header = rx_buf[0];
        uint8_t command = rx_buf[1];
        board_recv_data.cmd_id = command;
        board_recv_data.data_length = rx_buf[2];

        // 根据命令码解析数据
        switch (command)
        {
        case CMD_LED:
            GetProtocolLedData(rx_buf, &board_recv_data);
            break;
        case CMD_BUZZER:
            GetProtocolBuzzerData(rx_buf, &board_recv_data);
            break;
        case CMD_SERVO:
            GetProtocolServoData(rx_buf, &board_recv_data);
            break;
        default:
            break;
        }
    }
}

// ==================== 发送数据处理 ====================

static void SetLedData(Board_Control_Data_t *send_data, uint8_t *tx_buf)
{
    tx_buf[0] = send_data->header = BOARD_HEADER;
    tx_buf[1] = send_data->cmd_id = CMD_LED;
    tx_buf[2] = send_data->data_length = 2;
    tx_buf[3] = send_data->led.led_type;
    tx_buf[4] = send_data->led.led_mode;
}

static void SetBuzzerData(Board_Control_Data_t *send_data, uint8_t *tx_buf)
{
    tx_buf[0] = send_data->header = BOARD_HEADER;
    tx_buf[1] = send_data->cmd_id = CMD_BUZZER;
    tx_buf[2] = send_data->data_length = 1;
    tx_buf[3] = send_data->buzzer.buzzer_mode;
}

static void SetServoData(Board_Control_Data_t *send_data, uint8_t *tx_buf)
{
    tx_buf[0] = send_data->header = BOARD_HEADER;
    tx_buf[1] = send_data->cmd_id = CMD_SERVO;
    tx_buf[2] = send_data->data_length = 2;
    tx_buf[3] = send_data->servo.yaw_angle;
    tx_buf[4] = send_data->servo.pitch_angle;
}

// 发送命令处理表
static const SendCommandHandlerEntry SendCommandHandlerTable[] = 
{
    {CMD_LED,    SetLedData,    5},
    {CMD_BUZZER, SetBuzzerData, 4},
    {CMD_SERVO,  SetServoData,  5},
};

#define SEND_DATA_BUILDER_TABLE_SIZE (sizeof(SendCommandHandlerTable) / sizeof(SendCommandHandlerEntry))

// ==================== 核心函数 ====================

static void DecodeBoard(void)
{
    DaemonReload(board_daemon_instance);
    GetProtocolRecvInfo(board_usart_instance->recv_buff);
}

static void BoardOfflineCallback(void)
{
    USARTServiceInit(board_usart_instance);
}

Board_Control_Data_t *BoardCommInit(UART_HandleTypeDef *_handle)
{
    USART_Init_Config_s conf;
    conf.module_callback = DecodeBoard;
    conf.recv_buff_size = 14;  // 增加缓冲区大小以容纳多帧数据
    conf.usart_handle = _handle;
    board_usart_instance = USARTRegister(&conf);

    // 注册守护进程
    Daemon_Init_Config_s daemon_conf = {
        .callback = BoardOfflineCallback,
        .owner_id = board_usart_instance,
        .reload_count = 150,
        .init_count = 150,
        .tim_config = {
            .htim = &htim4,
        },
    };
    board_daemon_instance = DaemonRegister(&daemon_conf);
    board_init_flag = 1;
    
    return &board_recv_data;
}

// 发送特定命令的数据
void SendCommandData(uint8_t command)
{
    uint8_t packet_length = 0;
    uint8_t send_buff[5];

    for (int i = 0; i < SEND_DATA_BUILDER_TABLE_SIZE; i++) 
    {
        if (SendCommandHandlerTable[i].command == command) 
        {
            SendCommandHandlerTable[i].send_handler(&board_send_data, send_buff);
            packet_length = SendCommandHandlerTable[i].data_length;
            USARTSend(board_usart_instance, send_buff, packet_length, USART_TRANSFER_DMA);
            HAL_Delay(100);
            break;
        }
    }
}

void SetControlSendData(uint8_t led_type, uint8_t led_mode, uint8_t buzzer_mode, uint8_t yaw_angle, uint8_t pitch_angle)
{
    board_send_data.led.led_type = led_type;
    board_send_data.led.led_mode = led_mode;
    board_send_data.buzzer.buzzer_mode = buzzer_mode;
    board_send_data.servo.yaw_angle = yaw_angle;
    board_send_data.servo.pitch_angle = pitch_angle;
}

uint8_t BoardCommIsOnline(void)
{
    if (board_init_flag)
        return DaemonIsOnline(board_daemon_instance);
    return 0;
}