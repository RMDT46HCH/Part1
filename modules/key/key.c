#include "key.h"
#include <stdlib.h>
#include "bsp_gpio.h"
#include "stm32f1xx_hal_gpio.h"
#include "string.h"

// 默认配置
Key_Init_Config_s config = {
    .key_init_config = {
        .GPIOx = GPIOA,
        .GPIO_Pin = GPIO_PIN_4,
        .exti_mode = GPIO_EXTI_MODE_FALLING,
    },
};

static KeyInstance *key_instance;

/************************队列操作函数************************/
static void KeyEventInit(KeyInstance *key)
{
    if (key == NULL) return;
    
    key->queue_front = 0;
    key->queue_back = 0;
    key->queue_count = 0;
    memset(key->event_queue, 0, sizeof(key->event_queue));
}

static uint8_t KeyEventIsEmpty(KeyInstance *key)
{
    if (key == NULL) return 1;
    return (key->queue_count == 0);
}

static uint8_t KeyEventIsFull(KeyInstance *key)
{
    if (key == NULL) return 1;
    return (key->queue_count == KEY_EVENT_QUEUE_SIZE);
}

static uint8_t KeyEventIn(KeyInstance *key, Key_Event_t event)
{
    if (key == NULL) return 0;
    
    if (KeyEventIsFull(key)) {
        return 0; 
    }
    
    key->event_queue[key->queue_back] = event;
    key->queue_back = (key->queue_back + 1) % KEY_EVENT_QUEUE_SIZE;
    key->queue_count++;
    
    return 1;
}

static uint8_t KeyEventOut(KeyInstance *key, Key_Event_t *event)
{
    if (key == NULL || event == NULL) return 0;
    
    if (KeyEventIsEmpty(key)) {
        return 0; 
    }
    
    *event = key->event_queue[key->queue_front];
    key->queue_front = (key->queue_front + 1) % KEY_EVENT_QUEUE_SIZE;
    key->queue_count--;
    
    return 1;
}

/************************按键处理************************/
static void RecordKeyPress(GPIOInstance *gpio)
{
    if (key_instance != NULL) {
        key_instance->key_pressed = 1;
        key_instance->key_press_time = HAL_GetTick();
    }
}

KeyInstance *KeyRegister(void)
{
    KeyInstance *instance = (KeyInstance *)malloc(sizeof(KeyInstance));
    if (instance == NULL) {
        return NULL;
    }
    
    memset(instance, 0, sizeof(KeyInstance));
    instance->key_gpio = GPIORegister(&config.key_init_config);
    
    if (instance->key_gpio != NULL) {
        instance->key_gpio->gpio_callback = RecordKeyPress;
    }
    
    KeyEventInit(instance);
    key_instance = instance;
    return instance;
}

uint8_t KeyHasEvent(KeyInstance *key)
{
    if (key == NULL) return 0;
    return !KeyEventIsEmpty(key);
}

void KeyTask(KeyInstance *key)
{
    if (key == NULL) return;
    
    // 读取当前电平状态（假设低电平为按下）
    uint8_t current_pin_state = GPIO_ReadPin(key->key_gpio);
    
    if (key->key_pressed) {
        // 有按键按下事件
        uint32_t press_duration = HAL_GetTick() - key->key_press_time;
        
        // 消抖处理
        if (press_duration >= REAL_KEY_PRESS_TIME) 
        {
            // 检查当前引脚状态确认按键是否仍然按下
            if (current_pin_state == 0) 
            { // 仍然按下
                if (press_duration >= KEY_LONG_PRESS_TIME) 
                {
                    // 长按事件
                    Key_Event_t event = { .type = KEY_EVENT_LONG_PRESS };
                    key->key_short_press_count = 0;
                    key->key_long_press_count++;
                    key->key_long_press_count %= key->key_long_total_count;

                    KeyEventIn(key, event);
                    key->key_pressed = 0; // 清除标志，避免重复触发
                }
            } else { // 已经释放
                // 短按事件（释放时触发）
                Key_Event_t event = { .type = KEY_EVENT_SHORT_PRESS };
                KeyEventIn(key, event);  
                key->key_short_press_count++;
                key->key_short_press_count %= key->key_short_total_count;
                key->key_pressed = 0; // 清除标志
            }
        }
    }
}

uint8_t KeyGetEvent(KeyInstance *key, Key_Event_t *event)
{
    if (key == NULL || event == NULL) return 0;
    return KeyEventOut(key, event);
}