#ifndef KEY_H
#define KEY_H

#include "bsp_gpio.h"
#include <stdint.h>

#include "cmsis_os.h"
#include "queue.h"

// 时间阈值定义
#define REAL_KEY_PRESS_TIME     20    // 消抖时间 20ms
#define KEY_LONG_PRESS_TIME   1000  // 长按时间 1000ms

// 环形队列大小
#define KEY_EVENT_QUEUE_SIZE  5

// 按键事件类型定义
typedef enum {
    KEY_EVENT_NONE = 0,        // 无事件
    KEY_EVENT_SHORT_PRESS,     // 短按
    KEY_EVENT_LONG_PRESS,      // 长按
} key_event_type_e;

// 按键事件结构体
typedef struct {
    key_event_type_e type;     // 事件类型
    uint32_t timestamp;        // 事件时间戳
    uint8_t press_count;       // 按键计数
} Key_Event_t;



/* Key实例结构体定义 */
typedef struct {
    GPIOInstance *key_gpio;
    uint8_t key_pressed;           // 按键按下标志
    uint32_t key_press_time;       // 按键按下时间
    uint8_t key_short_press_count;       // 按键计数
    uint8_t key_long_press_count;       // 按键计数
    uint8_t key_short_total_count;
    uint8_t key_long_total_count;

    QueueHandle_t event_queue;

} KeyInstance;

/* Key初始化配置 */
typedef struct {
    GPIO_Init_Config_s key_init_config;
} Key_Init_Config_s;

// 函数声明
KeyInstance *KeyRegister(QueueHandle_t queue);
void KeyTask(KeyInstance *key);
void KeyTaskFunc(void *argument);
BaseType_t KeyEventReceiveFromQueue(KeyInstance *key, Key_Event_t *event, TickType_t wait_time);


#endif