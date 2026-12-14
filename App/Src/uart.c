/*
 * uart.c - Giao tiep may tinh (NGUOI 3)
 *
 * CHUC NANG
 *   Gui log du lieu len may tinh (khoang 10 lan/giay) de ve do thi,
 *   nhan lenh tu may tinh de thu nghiem va hieu chuan.
 *   Giai doan sau co the chuyen sang USB CDC.
 *
 * VAO
 *   USART1 RX (PA10), 115200 8N1
 *   Doc g_sys de gui log
 *
 * RA
 *   USART1 TX (PA9)
 *   Lenh tu may tinh duoc chuyen thanh thay doi g_sys theo dung chu so huu
 *   cua truong do (vd. setpoint thuoc khoi mcu)
 */
#include "uart.h"
#include "app_common.h"
#include "main.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern UART_HandleTypeDef huart1;

static char    s_tx_buf[96];
static char    s_rx_line[32];
static uint8_t s_rx_idx = 0;

/* Xu ly lenh gui tu may tinh (ket thuc bang '\n') */
static void uart_parse_cmd(char *cmd) {
    if (strncmp(cmd, "SP=", 3) == 0) {
        float val = strtof(cmd + 3, NULL);
        if (val >= 20.0f && val <= 5000.0f) {
            g_sys.setpoint = val;
            if (!g_sys.batt_low) g_sys.mode = MODE_CONTROL;
        }
    } else if (strcmp(cmd, "DO") == 0) {
        g_sys.mode = MODE_MEASURE;
    } else if (strcmp(cmd, "DK") == 0) {
        if (!g_sys.batt_low) g_sys.mode = MODE_CONTROL;
    } else if (strcmp(cmd, "CAL") == 0) {
        if (!g_sys.batt_low) g_sys.mode = MODE_CALIB;
    } else if (strcmp(cmd, "HOLD") == 0) {
        g_sys.hold = !g_sys.hold;
    }
}
void uart_init(void)
{
    s_rx_idx = 0;
}

void uart_task_100ms(void)
{
    while (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE)) {
        char ch = (char)(huart1.Instance->DR & 0xFFu);
        if (ch == '\r' || ch == '\n') {
            if (s_rx_idx > 0) {
                s_rx_line[s_rx_idx] = '\0';
                uart_parse_cmd(s_rx_line);
                s_rx_idx = 0;
            }
        } else if (s_rx_idx < sizeof(s_rx_line) - 1) {
            s_rx_line[s_rx_idx++] = ch;
        }
    }

    /* 2. Gui log CSV 10 lan/giay (100ms) len may tinh qua ngat IT de ve do thi */
    if (huart1.gState == HAL_UART_STATE_READY) {
        int len = snprintf(s_tx_buf, sizeof(s_tx_buf),
                           "%.1f,%.1f,%.1f,%.1f,%.2f,%u,%u\r\n",
                           g_sys.lux, g_sys.setpoint,
                           g_sys.duty * 100.0f, g_sys.led_mA,
                           g_sys.vsys, g_sys.range, g_sys.mode);
        if (len > 0) {
            HAL_UART_Transmit_IT(&huart1, (uint8_t *)s_tx_buf, (uint16_t)len);
        }
    }
    /* TODO (nguoi 3) */
}
