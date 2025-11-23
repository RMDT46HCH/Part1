#include "bsp_gpio.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>






typedef enum
{
    NONE,
    BULLET_MODE_ADD,
    BULLET_MODE_SUB,
    BULLET_MODE_CONFIRM,
}Bullet_mode_e;


typedef struct
{
    GPIOInstance *add_bullet_gpio;
    GPIOInstance *sub_bullet_gpio;
    GPIOInstance *confirm_bullet_gpio;
    GPIOInstance *check_gpio;

    uint8_t confirm_flag; 
    uint8_t mode;
    uint8_t finish_flag;
    uint8_t add_is_pressed;
    uint8_t sub_is_pressed;
    uint8_t confirm_is_pressed;

    uint8_t key_short_press_count;           // 按键按下标志
    Bullet_mode_e bullet_mode;         
    uint32_t key_press_time;       // 按键按下时间

} BulletDeviceInstance;

typedef struct
{
    GPIO_Init_Config_s add_bullet_gpio_config;
    GPIO_Init_Config_s sub_bullet_gpio_config;
    GPIO_Init_Config_s confirm_bullet_gpio_config;
    GPIO_Init_Config_s check_gpio_config;
} Bullet_Device_Init_Config_s;

BulletDeviceInstance *BulletDeviceRegister();
void BuyBulletDeviceTask();
