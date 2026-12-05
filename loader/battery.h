/*
 * battery.h - 電池電量(只用 Pico 板載腳位,不需外加零件)
 *
 * 掌機的電源是 MCP73831 + PMOS 的 load-sharing(見 rp2040-retro-handheld
 * docs/HARDWARE.md §3):
 *   - 沒插 USB: PMOS 導通,VSYS ≈ VBAT(沒有二極體壓降)
 *   - 插著 USB: VSYS 由 VBUS 經 Pico 內建蕭特基供電,≈ 4.7V,讀不到電池
 *
 * Pico 板上:
 *   GPIO29 / ADC3  VSYS ÷ 3(R5 200k / R6 100k)
 *   GPIO24         VBUS 偵測(高 = 插著 USB)
 *   GPIO23         SMPS 模式,拉高 = PWM,ADC 雜訊較小
 *
 * 只限 Pico,不適用 Pico W(GPIO29 是 CYW43 的 SPI 時脈)。
 *
 * 不用浮點: 全部以整數 mV 計算,省 16KB 預算裡的 soft-float。
 * 交棒前不需要還原腳位 —— 專題開機時 runtime_init() 會 reset IO_BANK0 與 ADC。
 */
#ifndef LOADER_BATTERY_H
#define LOADER_BATTERY_H

#include <stdbool.h>
#include <stdint.h>

void     battery_init(void);
uint32_t battery_mv(void);      /* VSYS 的 mV;沒插 USB 時就是電池電壓 */
bool     battery_on_usb(void);

/*
 * 電壓 → 格數 0..4。純函式,不碰硬體,可在 PC 上測。
 *
 * prev 是上一次的格數(第一次傳 -1),用來做 ±50mV 的遲滯:
 * 播放、背光、讀 SD 都會讓電壓瞬間掉一點,沒有遲滯的話格數會在邊界上跳。
 *
 * 0 格 = 低電量(< 3.50V),選單會顯示警告。
 */
#define BATT_HYST_MV 50

static inline int battery_level_raw(uint32_t mv)
{
    if (mv >= 3950) return 4;
    if (mv >= 3800) return 3;
    if (mv >= 3650) return 2;
    if (mv >= 3500) return 1;
    return 0;
}

static inline int battery_level(uint32_t mv, int prev)
{
    int now = battery_level_raw(mv);
    if (prev < 0 || now == prev) return now;
    /* 要越過邊界再多 BATT_HYST_MV 才承認換格 */
    if (now < prev) return battery_level_raw(mv + BATT_HYST_MV) < prev ? now : prev;
    return battery_level_raw(mv > BATT_HYST_MV ? mv - BATT_HYST_MV : 0) > prev ? now : prev;
}

#endif /* LOADER_BATTERY_H */
