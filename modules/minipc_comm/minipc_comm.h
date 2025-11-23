#ifndef MINIPC_COMM_H
#define MINIPC_COMM_H
#include "bsp_usart.h"
#include "stdint.h"
#define  MINIPC_HEADER 0xA5
#define  MINIPC_SIZE 3

typedef struct
{
    uint8_t header;
    struct
    {
        uint8_t yaw_angle;
        uint8_t pitch_angle;
    }servo;
}MiniPC_Control_Data_t;





MiniPC_Control_Data_t *MinipcCommInit(UART_HandleTypeDef *_handle);
uint8_t MiniPCIsOnline();

#endif // !BOARD_COMM_H
