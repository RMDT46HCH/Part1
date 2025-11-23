#include "daemon.h"
#include "stdlib.h"
#include "string.h"
#include "memory.h"
#include "buzzer.h"

// 用于保存所有的daemon instance
static DaemonInstance *daemon_instances[DAEMON_MX_CNT] = {NULL};
static uint8_t idx = 0; // 用于记录当前的daemon instance数量

// 定时器中断回调函数
static void Daemon_TIM_Callback(TIMInstance *tim_instance)
{
    DaemonTask();
}

DaemonInstance *DaemonRegister(Daemon_Init_Config_s *config)
{
    // 检查是否超过最大实例数
    if (idx >= DAEMON_MX_CNT) {
        return NULL;
    }
    
    // 分配内存
    DaemonInstance *instance = (DaemonInstance *)malloc(sizeof(DaemonInstance));
    if (instance == NULL) {
        return NULL;
    }
    
    // 初始化内存
    memset(instance, 0, sizeof(DaemonInstance));
    
    // 设置基本参数
    instance->owner_id = config->owner_id;
    instance->reload_count = config->reload_count == 0 ? 100 : config->reload_count; // 默认值为100
    instance->callback = config->callback;
    instance->temp_count = config->init_count == 0 ? 100 : config->init_count; // 默认值为100,初始计数
    
    // 初始化定时器
    config->tim_config.callback = Daemon_TIM_Callback; // 设置定时器回调函数
    instance->tim = TIMRegister(&config->tim_config);

    if (instance->tim == NULL) {
        free(instance);
        return NULL;
    }
    
    // 保存实例
    daemon_instances[idx++] = instance;
    return instance;
}

/* "喂狗"函数 */
void DaemonReload(DaemonInstance *instance)
{
    if (instance == NULL) return;
    instance->temp_count = instance->reload_count;
}

uint8_t DaemonIsOnline(DaemonInstance *instance)
{
    if (instance == NULL) return 0;
    return instance->temp_count > 0;
}

void DaemonTask(void)
{
    DaemonInstance *dins; // 提高可读性同时降低访存开销
    
    for (size_t i = 0; i < idx; ++i)
    {
        dins = daemon_instances[i];
        if (dins == NULL) continue;
        
        if (dins->temp_count > 0) {
            // 如果计数器还有值,说明上一次喂狗后还没有超时,则计数器减一
            dins->temp_count--;
        } else if (dins->callback) {
            // 等于零说明超时了,调用回调函数(如果有的话)
            dins->callback(dins->owner_id); // module内可以将owner_id强制类型转换成自身类型从而调用特定module的offline callback
        }
    }
}