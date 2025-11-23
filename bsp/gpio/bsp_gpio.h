#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include "gpio.h"
#include "stdint.h"

#define GPIO_MX_DEVICE_NUM 10


typedef enum
{
    GPIO_EXTI_MODE_RISING,
    GPIO_EXTI_MODE_FALLING,
    GPIO_EXTI_MODE_RISING_FALLING,
    GPIO_EXTI_MODE_NONE,
} GPIO_EXTI_MODE_e;


/**
 * @brief GPIO实例结构体定义
 *
 */
typedef struct gpio
{
    GPIO_TypeDef *GPIOx;        // GPIOA,GPIOB,GPIOC...
    GPIO_PinState pin_state;    // 引脚状态,Set,Reset;not frequently used
    uint16_t GPIO_Pin;          // 引脚号,
    GPIO_EXTI_MODE_e exti_mode;
    void (*gpio_callback)(struct gpio*)
} GPIOInstance;

/**
 * @brief GPIO初始化配置结构体定义
 *
 */
typedef struct
{
    GPIO_TypeDef *GPIOx;        // GPIOA,GPIOB,GPIOC...
    GPIO_PinState pin_state;    // 引脚状态,Set,Reset not frequently used
    uint16_t GPIO_Pin;          // 引脚号,@note 这里的引脚号是GPIO_PIN_0,GPIO_PIN_1...
    GPIO_EXTI_MODE_e exti_mode;

} GPIO_Init_Config_s;

/**
 * @brief 注册GPIO实例
 *
 * @param GPIO_config
 * @return GPIOInstance*
 */
GPIOInstance *GPIORegister(GPIO_Init_Config_s *GPIO_config);

/**
 * @brief GPIO API,切换GPIO电平
 *
 * @param _instance
 */
void GPIOToggle(GPIOInstance *_instance);

/**
 * @brief 设置GPIO电平
 *
 * @param _instance
 */
void GPIOSet(GPIOInstance *_instance);

/**
 * @brief 复位GPIO电平
 *
 * @param _instance
 */
void GPIOReset(GPIOInstance *_instance);
/**
 * @brief 读GPIO电平
 *
 * @param _instance
 */
GPIO_PinState GPIO_ReadPin(GPIOInstance *_instance);

#endif // !BSP_GPIO_H
