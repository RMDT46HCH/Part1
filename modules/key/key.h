#ifndef KEY_H
#define KEY_H

#include "bsp_gpio.h"
#include <stdint.h>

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

    // 环形队列相关
    Key_Event_t event_queue[KEY_EVENT_QUEUE_SIZE];
    uint8_t queue_front;
    uint8_t queue_back;
    uint8_t queue_count;
    
} KeyInstance;

/* Key初始化配置 */
typedef struct {
    GPIO_Init_Config_s key_init_config;
} Key_Init_Config_s;

// 函数声明
KeyInstance *KeyRegister(void);
void KeyTask(KeyInstance *key);
uint8_t KeyGetEvent(KeyInstance *key, Key_Event_t *event);
uint8_t KeyHasEvent(KeyInstance *key);

#endif