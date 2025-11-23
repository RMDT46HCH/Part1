#include "referee_comm.h"
#include "stm32f1xx_hal.h"
#include "string.h"
#include "crc_ref.h"

static USARTInstance *referee_usart_instance; // 裁判系统串口实例
static Referee_Send_s custom_send_data;
uint8_t seq;

void RefereeInit(UART_HandleTypeDef *referee_usart_handle)
{
	USART_Init_Config_s conf;
	conf.usart_handle = referee_usart_handle;
	conf.recv_buff_size = Referee_Send_Size;
	referee_usart_instance = USARTRegister(&conf);
}

void SetSendData(uint16_t key_value, uint16_t position_x, uint16_t mouse_left, uint16_t position_y, uint16_t mouse_right)
{
    custom_send_data.key_value = key_value;
    custom_send_data.position_x = position_x;
    custom_send_data.mouse_left = mouse_left;
    custom_send_data.position_y = position_y;
    custom_send_data.mouse_right = mouse_right;
}

void get_protocol_send_referee_data(uint16_t cmd_id,        // 信号id(裁判系统是0x030x)
                            Referee_Send_s *tx_data,     
                            uint8_t *tx_buf)         // 待发送的数据帧
{
    static uint16_t data_len;
    data_len =  8;
    /*帧头部分*/
    tx_buf[0] = SEND_REFEREE_ID;
    /*数据段*/
    tx_buf[1] = data_len & 0xff;        // 低位在前
    tx_buf[2] = (data_len >> 8) & 0xff; // 低位在前
	tx_buf[3] = seq;
    Append_CRC8_Check_Sum(tx_buf, 5);   // 获取CRC8校验位
    /*数据的信号id*/
    tx_buf[5] = cmd_id & 0xff;        //0x302 02
    tx_buf[6] = (cmd_id >> 8) & 0xff; //      03
    memcpy(&tx_buf[7], &tx_data->key_value, data_len);
    /*整包校验*/
    Append_CRC16_Check_Sum(tx_buf, 17);
	seq++;
	if(seq >= 255)
	{
		seq = 0;
	}
}

void RefereeSend()
{
	static uint8_t send_buff[Referee_Send_Size];
	get_protocol_send_referee_data(0x306,&custom_send_data,send_buff);
	USARTSend(referee_usart_instance, send_buff, 17, USART_TRANSFER_DMA);
    HAL_Delay(40);
}