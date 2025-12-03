#ifndef LED_H
#define LED_H

#include "bsp_gpio.h"
#include "bsp_tim.h"
#include "bsp_pwm.h"
#include <stdint.h>
#include "cmsis_os.h"
#include "queue.h"

#define  LED_NUM 4

typedef enum
{
    LED_DARK=0b0000,
    LED_FLOW=0b0001,
    LED_LIGHT=0b0010,
}Led_Work_Mode_e;

// 只用LED_B_G_R|LED_M 即可
typedef enum
{
    LED_NONE=0b00000,
    LED_B=0b00001,
    LED_G=0b00010,
    LED_R=0b00100,
    LED_M=0b01000,
}Led_Type_Mode_e;

// LED事件类型
typedef enum {
    LED_EVENT_SET_MODE = 0,    // 设置工作模式
    LED_EVENT_SET_TYPE,        // 设置LED类型
} Led_Event_Type_e;

// 闪烁灯控制结构体
typedef struct
{
    uint32_t last_update_time;
    uint8_t state;             // 当前状态：0-灭，1-亮
    uint32_t on_time;          // 亮的时间
    uint32_t off_time;         // 灭的时间
    uint8_t blink_count;       // 已闪烁次数
    uint8_t target_count;      // 目标闪烁次数（0表示持续闪烁）
    uint8_t is_continuous;     // 是否持续闪烁标志
} Blink_Led_s;

// LED事件结构体
typedef struct {
    Led_Event_Type_e type;     // 事件类型
    //为了节省内存，写成union
    union 
    {
        Led_Work_Mode_e work_mode;     // 工作模式
        Led_Type_Mode_e type_mode;     // LED类型
    } data;
    uint32_t timestamp;                // 时间戳
} Led_Event_t;



typedef struct
{
    uint32_t last_update_time;
    uint8_t current_led;
}Flow_Led_s;

/* Led实例结构体定义 */
typedef struct
{
    Led_Work_Mode_e work_mode;
    Led_Type_Mode_e type_mode;

    GPIOInstance *led_gpio[LED_NUM];

    Flow_Led_s  flow_led;
    Blink_Led_s blink_led;
    QueueHandle_t event_queue;

} LedInstance;

/* Led初始化配置 */
typedef struct
{
    Led_Work_Mode_e work_mode;
    Led_Type_Mode_e type_mode;

    GPIO_Init_Config_s led_gpio_init_config[LED_NUM];
    Flow_Led_s flow_led;
} Led_Init_Config_s;

LedInstance *LedRegister(QueueHandle_t queue);
void LedSetType(LedInstance *_instance,Led_Type_Mode_e type_mode);
void LedSetMode(LedInstance *_instance, Led_Work_Mode_e state); 
void LedTask(void *argument);
void LedSendTypeEvent(LedInstance *instance, Led_Type_Mode_e type);
void LedSendModeEvent(LedInstance *instance, Led_Work_Mode_e mode);

#endif // !LED_H
