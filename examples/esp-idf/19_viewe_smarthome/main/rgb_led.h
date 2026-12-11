/**
 * @file rgb_led.h
 * @brief 板载 WS2812（BSP_RGB_LED_IO）驱动：带渐变，避免换色时硬跳变
 */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 启动渐变任务（幂等）。在 main 里调用一次即可 */
void rgb_led_start(void);

/* 设置目标颜色；任务会在 ~250ms 内平滑过渡过去 */
void rgb_led_set_target(uint8_t r, uint8_t g, uint8_t b);

#ifdef __cplusplus
}
#endif
