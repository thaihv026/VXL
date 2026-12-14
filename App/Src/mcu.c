/*
 * mcu.c - Khoi dieu phoi: che do, nut bam, setpoint (NGUOI 3)
 *
 * CHUC NANG
 *   Doc 5 nut, chuyen che do (DO / DIEU KHIEN / HIEU CHUAN / PIN YEU),
 *   chinh setpoint, cho phep hoac tat LED, HOLD so hien thi,
 *   luu cau hinh vao flash, nhay LED trang thai.
 *
 * VAO
 *   Nut (0 = bam): PB12 UP, PB13 DOWN, PB14 OK, PB15 BACK, PA8 HOLD
 *   g_sys.batt_low (tu khoi nguon), cac truong khac cua g_sys
 *
 * RA
 *   LED_STATUS (PC13, sang khi keo xuong 0)
 *   g_sys.mode, g_sys.setpoint, g_sys.led_enable, g_sys.hold
 *
 * CHUYEN CHE DO (de xuat)
 *   DO --OK--> DIEU KHIEN --BACK--> DO
 *   DO --giu OK 2 s--> HIEU CHUAN --OK luu / BACK huy--> DO
 *   DIEU KHIEN --pin yeu--> PIN YEU (LED tat, chi do)
 */
#include "mcu.h"
#include "app_common.h"
#include "app_config.h"
#include "main.h"

/* Kiem tra bam nut (chong doi 30ms = 3 nhip 10ms) */
static bool btn_hit(GPIO_TypeDef *port, uint16_t pin, uint16_t *cnt) {
    if (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET) {
        return (++(*cnt) == 3u);
    }
    *cnt = 0;
    return false;
}
void mcu_init(void)
{
    g_sys.mode = MODE_MEASURE;
    g_sys.setpoint = SETPOINT_DEFAULT_LUX;
    g_sys.led_enable = false;
    g_sys.hold = false;
    /* TODO (nguoi 3) */
}

void mcu_task_10ms(void)
{
    static uint16_t c_up = 0, c_dn = 0, c_ok = 0, c_bk = 0, c_hd = 0;

    /* 1. Nhay LED PC13 moi 500ms */
    if ((g_sys.tick % 50u) == 0) HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);

    /* 2. Bao ve pin yeu */
    if (g_sys.batt_low) {
        g_sys.mode = MODE_LOW_BATT;
        g_sys.led_enable = g_sys.hold = false;
        return;
    } else if (g_sys.mode == MODE_LOW_BATT) {
        g_sys.mode = MODE_MEASURE;
    }

    /* 3. Doc 5 nut: PB12(UP), PB13(DOWN), PB14(OK), PB15(BACK), PA8(HOLD) */
    bool up = btn_hit(GPIOB, GPIO_PIN_12, &c_up);
    bool dn = btn_hit(GPIOB, GPIO_PIN_13, &c_dn);
    bool ok = btn_hit(GPIOB, GPIO_PIN_14, &c_ok);
    bool bk = btn_hit(GPIOB, GPIO_PIN_15, &c_bk);
    bool hd = btn_hit(GPIOA, GPIO_PIN_8,  &c_hd);

    if (hd && (g_sys.mode == MODE_MEASURE || g_sys.mode == MODE_CONTROL)) g_sys.hold = !g_sys.hold;

    /* 4. Chuyen che do */
    if (g_sys.mode == MODE_MEASURE) {
        g_sys.led_enable = false;
        if (ok) { g_sys.hold = false; g_sys.mode = MODE_CONTROL; }
        else if (c_ok == 200u) { g_sys.hold = false; g_sys.mode = MODE_CALIB; } /* Giu OK 2s */
    } else if (g_sys.mode == MODE_CONTROL) {
        g_sys.led_enable = true;
        if (up && g_sys.setpoint < 5000.0f) g_sys.setpoint += 50.0f;
        if (dn && g_sys.setpoint > 20.0f)   g_sys.setpoint -= 50.0f;
        if (bk) { g_sys.hold = false; g_sys.mode = MODE_MEASURE; }
    } else if (g_sys.mode == MODE_CALIB) {
        g_sys.led_enable = false;
        if (ok || bk) g_sys.mode = MODE_MEASURE;
    }
    /* TODO (nguoi 3) */
}
