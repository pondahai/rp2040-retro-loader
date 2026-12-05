/*
 * battery.c - 讀 VSYS 與 VBUS(說明見 battery.h)
 */
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "battery.h"

#define PIN_SMPS_MODE  23
#define PIN_VBUS_SENSE 24
#define PIN_VSYS_ADC   29
#define ADC_CH_VSYS    3

#define SAMPLES 16      /* RP2040 的 ADC 有 DNL 問題,多取幾次平均 */

void battery_init(void)
{
    gpio_init(PIN_SMPS_MODE);
    gpio_set_dir(PIN_SMPS_MODE, GPIO_OUT);
    gpio_put(PIN_SMPS_MODE, 1);         /* PWM 模式,降低 ADC 雜訊 */

    gpio_init(PIN_VBUS_SENSE);
    gpio_set_dir(PIN_VBUS_SENSE, GPIO_IN);
    gpio_disable_pulls(PIN_VBUS_SENSE); /* 板上已有分壓 */

    adc_init();
    adc_gpio_init(PIN_VSYS_ADC);
}

uint32_t battery_mv(void)
{
    adc_select_input(ADC_CH_VSYS);
    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES; i++) sum += adc_read();
    /* mV = raw × 3300 / 4096 × 3,raw = sum / SAMPLES。
     * sum 最大 16 × 4095 = 65520,× 9900 仍在 32-bit 內。 */
    return sum * 9900u / (4096u * SAMPLES);
}

bool battery_on_usb(void)
{
    return gpio_get(PIN_VBUS_SENSE);
}
