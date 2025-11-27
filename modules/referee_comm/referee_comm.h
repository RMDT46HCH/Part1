#ifndef REFEREE_COMM_H
#define REFEREE_COMM_H

#include "bsp_usart.h"
#define Referee_Send_Size 17u
#define SEND_REFEREE_ID 0xA5
typedef struct
{
    uint8_t header;
    uint16_t key_value;
    uint16_t position_x :12;
    uint16_t mouse_left :4;
    uint16_t position_y :12;
    uint16_t mouse_right :4;
    uint16_t reserved;

} __attribute__((packed)) Referee_Send_s;

void RefereeInit(UART_HandleTypeDef *referee_usart_handle);
void RefereeSend();
void get_protocol_send_referee_data(uint16_t cmd_id,        // 信号id(裁判系统是0x0302)
                            Referee_Send_s *tx_data,          // 待发送的float数据
                            uint8_t *tx_buf);         // 待发送的数据帧
void SetSendData(uint16_t key_value, uint16_t position_x, uint16_t mouse_left, uint16_t position_y, uint16_t mouse_right);

#endif // !REFEREE_H

