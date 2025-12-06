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

#define SWITCH_ID 0
#define ADD_ID 1
#define SUB_ID 2
#define CONFIRM_ID 3
#define KEY_MAX_ID 4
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
    union
    {
        uint8_t press_count;       // 按键计数
        uint8_t id;
    }data;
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
    uint8_t id;
} KeyInstance;

/*keymanager*/
typedef struct {
    KeyInstance *key[4];
    QueueHandle_t event_queue;
    uint8_t idx_max;
} KeyManager;

/* Key初始化配置 */
typedef struct {
    GPIO_Init_Config_s key_init_config;
    uint8_t id;
} Key_Init_Config_s;

// 函数声明
KeyManager *KeyManagerInit(QueueHandle_t queue);
void KeyTask(void *argument);
BaseType_t KeyEventReceiveFromQueue(Key_Event_t *event, TickType_t wait_time);


#endif