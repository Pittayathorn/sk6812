#include "sk6812.h"
#include <string.h>

// Buffer size calculation
// Each LED = 32 bits (GRBW), each bit = 1 PWM value
// + reset period (50 zeros = ~60µs)
#define RESET_SLOTS     50
#define BITS_PER_LED    32
#define DMA_BUFFER_SIZE ((SK6812_NUM_LEDS * BITS_PER_LED) + RESET_SLOTS)

// Private variables
static TIM_HandleTypeDef *sk6812_htim;
static uint32_t sk6812_channel;
static uint16_t dma_buffer[DMA_BUFFER_SIZE];
static SK6812_Color_t led_buffer[SK6812_NUM_LEDS];
static volatile bool dma_busy = false;

// Initialize SK6812 driver
void SK6812_Init(TIM_HandleTypeDef *htim, uint32_t channel)
{
    sk6812_htim = htim;
    sk6812_channel = channel;

    // Clear buffers
    memset(dma_buffer, 0, sizeof(dma_buffer));
    memset(led_buffer, 0, sizeof(led_buffer));

    // ส่ง reset signal ครั้งแรก
    SK6812_Clear();
    SK6812_UpdateBlocking();
}

// Set single pixel color
void SK6812_SetPixel(uint16_t index, SK6812_Color_t color)
{
    if (index < SK6812_NUM_LEDS)
    {
        led_buffer[index] = color;
    }
}

// Set pixel with individual RGBW values
void SK6812_SetPixelRGBW(uint16_t index, uint8_t r, uint8_t g, uint8_t b, uint8_t w)
{
    if (index < SK6812_NUM_LEDS)
    {
        led_buffer[index].r = r;
        led_buffer[index].g = g;
        led_buffer[index].b = b;
        led_buffer[index].w = w;
    }
}

// Set all pixels to same color
void SK6812_SetAll(SK6812_Color_t color)
{
    for (uint16_t i = 0; i < SK6812_NUM_LEDS; i++)
    {
        led_buffer[i] = color;
    }
}

// Clear all pixels
void SK6812_Clear(void)
{
    memset(led_buffer, 0, sizeof(led_buffer));
}

// Convert color data to PWM DMA buffer
static void SK6812_PrepareBuffer(void)
{
    uint16_t *ptr = dma_buffer;

    for (uint16_t led = 0; led < SK6812_NUM_LEDS; led++)
    {
        // SK6812 order: G R B W (Green first)
        uint8_t colors[4] = {
            led_buffer[led].g,
            led_buffer[led].r,
            led_buffer[led].b,
            led_buffer[led].w
        };

        for (uint8_t color = 0; color < 4; color++)
        {
            for (int8_t bit = 7; bit >= 0; bit--)
            {
                if (colors[color] & (1 << bit))
                {
                    *ptr = SK6812_T1H;  // Bit 1: high pulse longer
                }
                else
                {
                    *ptr = SK6812_T0H;  // Bit 0: high pulse shorter
                }
                ptr++;
            }
        }
    }

    // Reset period (low for >80µs)
    for (uint16_t i = 0; i < RESET_SLOTS; i++)
    {
        *ptr++ = 0;
    }
}

// Update LEDs (non-blocking, uses DMA)
void SK6812_Update(void)
{
    if (dma_busy) return;

    dma_busy = true;
    SK6812_PrepareBuffer();

    HAL_TIM_PWM_Start_DMA(sk6812_htim, sk6812_channel,
                          (uint32_t*)dma_buffer, DMA_BUFFER_SIZE);
}

// Update LEDs (blocking)
void SK6812_UpdateBlocking(void)
{
    SK6812_Update();
    while (dma_busy)
    {
        // Wait for DMA complete
    }
}

// Check if update is in progress
bool SK6812_IsBusy(void)
{
    return dma_busy;
}

// DMA complete callback - เรียกจาก HAL_TIM_PWM_PulseFinishedCallback
void SK6812_DMACompleteCallback(void)
{
    HAL_TIM_PWM_Stop_DMA(sk6812_htim, sk6812_channel);
    dma_busy = false;
}

// ============================================
// Color Utility Functions
// ============================================

// Color wheel (0-255 = full spectrum)
SK6812_Color_t SK6812_ColorWheel(uint8_t pos)
{
    SK6812_Color_t color = {0, 0, 0, 0};

    if (pos < 85)
    {
        color.r = pos * 3;
        color.g = 255 - pos * 3;
        color.b = 0;
    }
    else if (pos < 170)
    {
        pos -= 85;
        color.r = 255 - pos * 3;
        color.g = 0;
        color.b = pos * 3;
    }
    else
    {
        pos -= 170;
        color.r = 0;
        color.g = pos * 3;
        color.b = 255 - pos * 3;
    }

    return color;
}

// Adjust brightness (0-255)
SK6812_Color_t SK6812_ColorBrightness(SK6812_Color_t color, uint8_t brightness)
{
    SK6812_Color_t result;
    result.r = (color.r * brightness) >> 8;
    result.g = (color.g * brightness) >> 8;
    result.b = (color.b * brightness) >> 8;
    result.w = (color.w * brightness) >> 8;
    return result;
}

// Blend two colors (blend: 0 = c1, 255 = c2)
SK6812_Color_t SK6812_ColorBlend(SK6812_Color_t c1, SK6812_Color_t c2, uint8_t blend)
{
    SK6812_Color_t result;
    uint8_t inv = 255 - blend;

    result.r = ((c1.r * inv) + (c2.r * blend)) >> 8;
    result.g = ((c1.g * inv) + (c2.g * blend)) >> 8;
    result.b = ((c1.b * inv) + (c2.b * blend)) >> 8;
    result.w = ((c1.w * inv) + (c2.w * blend)) >> 8;

    return result;
}

// ============================================
// Animation Functions
// ============================================

// Rainbow effect
void SK6812_Rainbow(uint8_t offset)
{
    for (uint16_t i = 0; i < SK6812_NUM_LEDS; i++)
    {
        uint8_t pos = (i * 256 / SK6812_NUM_LEDS) + offset;
        led_buffer[i] = SK6812_ColorWheel(pos);
    }
}

// Theater chase effect
void SK6812_TheaterChase(SK6812_Color_t color, uint8_t frame)
{
    for (uint16_t i = 0; i < SK6812_NUM_LEDS; i++)
    {
        if ((i + frame) % 3 == 0)
        {
            led_buffer[i] = color;
        }
        else
        {
            led_buffer[i] = SK6812_OFF;
        }
    }
}

// Breathing effect (phase: 0-255)
void SK6812_Breathe(SK6812_Color_t color, uint8_t phase)
{
    // Sine-like curve using lookup or calculation
    uint8_t brightness;

    if (phase < 128)
    {
        brightness = phase * 2;
    }
    else
    {
        brightness = (255 - phase) * 2;
    }

    // Gamma correction for smoother visual
    brightness = (brightness * brightness) >> 8;

    SK6812_Color_t adjusted = SK6812_ColorBrightness(color, brightness);
    SK6812_SetAll(adjusted);
}
