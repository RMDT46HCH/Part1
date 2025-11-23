#include "BuyBulletDevice.h"

static BulletDeviceInstance *buy_bullet_device;
static Bullet_Device_Init_Config_s device_config = {      
    //input  
    .add_bullet_gpio_config = 
    {
        .GPIO_Pin = GPIO_PIN_1,
        .GPIOx = GPIOB,
    },
    .sub_bullet_gpio_config = 
    {
       .GPIO_Pin = GPIO_PIN_2,
       .GPIOx = GPIOB,
    },
    .confirm_bullet_gpio_config = 
    {
        .GPIO_Pin = GPIO_PIN_3,
        .GPIOx = GPIOB,
    },
    //output 
    .check_gpio_config = 
    {
        .GPIO_Pin = GPIO_PIN_10,
        .GPIOx = GPIOA,
    },
};

static void RecordDeviceAddPress(GPIOInstance *gpio)
{
    if (buy_bullet_device != NULL) {
        buy_bullet_device->add_is_pressed = 1;
        buy_bullet_device->key_press_time = HAL_GetTick();
    }
}

static void RecordDeviceSubPress(GPIOInstance *gpio)
{
    if (buy_bullet_device != NULL) {
        buy_bullet_device->sub_is_pressed = 1;
        buy_bullet_device->key_press_time = HAL_GetTick();
    }
}

static void RecordDeviceConfirmPress(GPIOInstance *gpio)
{
    if (buy_bullet_device != NULL) {
        buy_bullet_device->confirm_is_pressed = 1;
        buy_bullet_device->key_press_time = HAL_GetTick();
    }
}


BulletDeviceInstance *BulletDeviceRegister()
{
    BulletDeviceInstance *instance = (BulletDeviceInstance *)malloc(sizeof(BulletDeviceInstance));
    memset(instance, 0, sizeof(BulletDeviceInstance));

    instance->add_bullet_gpio = GPIORegister(&device_config.add_bullet_gpio_config);
    instance->add_bullet_gpio->gpio_callback = RecordDeviceAddPress;

    instance->sub_bullet_gpio = GPIORegister(&device_config.sub_bullet_gpio_config);
    instance->sub_bullet_gpio->gpio_callback = RecordDeviceSubPress;

    instance->confirm_bullet_gpio = GPIORegister(&device_config.confirm_bullet_gpio_config);
    instance->confirm_bullet_gpio->gpio_callback = RecordDeviceConfirmPress;

    instance->check_gpio = GPIORegister(&device_config.check_gpio_config);
    buy_bullet_device=instance;
    return instance;
}



void BuyBulletDeviceTask()
{
    GPIOSet(buy_bullet_device->check_gpio);
    if( buy_bullet_device->add_is_pressed)
    {
        if(HAL_GetTick() - buy_bullet_device->key_press_time>=30)
        {
            if(GPIO_ReadPin(buy_bullet_device->add_bullet_gpio)==GPIO_PIN_SET)
            {
                buy_bullet_device->bullet_mode=BULLET_MODE_ADD;
                buy_bullet_device->add_is_pressed=0;

            }
            else
            {
                buy_bullet_device->add_is_pressed=0;
            }
        }
    }
    else if(buy_bullet_device->sub_is_pressed)
    {
        if(HAL_GetTick() - buy_bullet_device->key_press_time>=30)
        {
            if(GPIO_ReadPin(buy_bullet_device->sub_bullet_gpio)==GPIO_PIN_RESET)
            {
                buy_bullet_device->bullet_mode=BULLET_MODE_SUB;
                buy_bullet_device->sub_is_pressed=0;
            }
            else
            {
                buy_bullet_device->sub_is_pressed=0;
            }
        }
    }

    else if (buy_bullet_device->confirm_is_pressed)
    {
        if(HAL_GetTick() - buy_bullet_device->key_press_time>=20)
        {
            if(GPIO_ReadPin(buy_bullet_device->confirm_bullet_gpio)==GPIO_PIN_RESET)
            {
                buy_bullet_device->bullet_mode=BULLET_MODE_CONFIRM;
                buy_bullet_device->confirm_is_pressed=0;
            }
            else
            {
                buy_bullet_device->confirm_is_pressed=0;
            }
        }
    }
}