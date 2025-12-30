#ifndef SK6812_H
#define SK6812_H

#include "stm32g4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

// Configuration
#define SK6812_NUM_LEDS     16      // จำนวน LED ที่ใช้
#define SK6812_USE_TIM      htim3   // Timer ที่ใช้
#define SK6812_TIM_CHANNEL  TIM_CHANNEL_1

// Timing values (สำหรับ 170MHz, ARR = 212 -> ~800kHz)
// ปรับค่าตาม clock frequency ของคุณ
#define SK6812_T0H  64      // ~300ns at 170MHz
#define SK6812_T1H  128     // ~600ns at 170MHz
#define SK6812_PERIOD 212   // Full period ~1.25µs

// RGBW Color structure
typedef struct {
    uint8_t g;  // Green (ส่งก่อน)
    uint8_t r;  // Red
    uint8_t b;  // Blue
    uint8_t w;  // White
} SK6812_Color_t;

// Predefined colors
#define SK6812_RED      (SK6812_Color_t){0, 255, 0, 0}
#define SK6812_GREEN    (SK6812_Color_t){255, 0, 0, 0}
#define SK6812_BLUE     (SK6812_Color_t){0, 0, 255, 0}
#define SK6812_WHITE    (SK6812_Color_t){0, 0, 0, 255}
#define SK6812_WARM_WHITE (SK6812_Color_t){0, 0, 0, 200}
#define SK6812_YELLOW   (SK6812_Color_t){255, 255, 0, 0}
#define SK6812_CYAN     (SK6812_Color_t){255, 0, 255, 0}
#define SK6812_MAGENTA  (SK6812_Color_t){0, 255, 255, 0}
#define SK6812_OFF      (SK6812_Color_t){0, 0, 0, 0}

// Function prototypes
void SK6812_Init(TIM_HandleTypeDef *htim, uint32_t channel);
void SK6812_SetPixel(uint16_t index, SK6812_Color_t color);
void SK6812_SetPixelRGBW(uint16_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w);
void SK6812_SetAll(SK6812_Color_t color);
void SK6812_Clear(void);
void SK6812_Update(void);
void SK6812_UpdateBlocking(void);
bool SK6812_IsBusy(void);

// Color utilities
SK6812_Color_t SK6812_ColorWheel(uint8_t pos);
SK6812_Color_t SK6812_ColorBrightness(SK6812_Color_t color, uint8_t brightness);
SK6812_Color_t SK6812_ColorBlend(SK6812_Color_t c1, SK6812_Color_t c2, uint8_t blend);

// Animation helpers
void SK6812_Rainbow(uint8_t offset);
void SK6812_TheaterChase(SK6812_Color_t color, uint8_t frame);
void SK6812_Breathe(SK6812_Color_t color, uint8_t phase);

// DMA callback (เรียกจาก HAL callback)
void SK6812_DMACompleteCallback(void);

#endif // SK6812_H
