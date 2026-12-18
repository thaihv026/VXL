/*
 * lux.c - Khoi do lux tu chuyen thang (NGUOI 1)
 *
 * CHUC NANG
 *   Bien anh sang thanh dien ap (photodiode BPW34 + TIA MCP6001), tu chon
 *   1 trong 4 thang Rf qua mux 74HC4052 (noi Kelvin) de tin hieu luon nam
 *   trong dai ADC, roi tinh ra gia tri lux da hieu chuan.
 *
 * VAO
 *   g_sys.v_lux   (V)  dien ap tai dau Rf, 0.2 .. 3.0 V (thang 3 toi da 2.8 V)
 *   g_sys.v_vref  (V)  ~0.2 V
 *
 * RA
 *   Chan RANGE_S0 (PB10), RANGE_S1 (PB11): chon thang = S1*2 + S0
 *   g_sys.lux, g_sys.range, g_sys.settling, g_sys.overrange
 *
 *   Thang  S1 S0   Rf      Lux toan thang (uoc luong)
 *     0     0  0   1 M     ~60
 *     1     0  1   100 k   ~600
 *     2     1  0   10 k    ~6000
 *     3     1  1   1 k     ~50000
 */
#include "lux.h"
#include "app_common.h"
#include "app_config.h"
#include "main.h"

#define V_SAT        	2.80f	// span bao hoa
#define V_SPAN_TARGET 	2.50f 	// span toi da mong muon o than moi
#define V_SPAN_UP	 	2.70f	// nguong len thang
#define V_SPAN_DOWN 	0.22f	// nguong xuong than
#define SKIP_SWITCH    1u      /* so nhip bo qua sau khi doi thang        */
#define SKIP_BOOT      2u      /* so nhip bo qua luc khoi dong            */

static const float RF[4]     = {1.0e6f, 1.0e5f, 1.0e4f, 1.0e3f}; /* thay bang gia tri hieu chuan */
static float       offset[4] = {0};          /* diem toi tung thang, lay khi hieu chuan */
static uint8_t     skip      = 0;

static void set_range(uint8_t range)
{
	uint32_t set = ((uint32_t)(range & 3u)) << 10;
	uint32_t reset = ((uint32_t)(~range & 3u)) << (10 + 16);
	GPIOB->BSRR |= set | reset;

	g_sys.range = range;
	g_sys.settling = true;
	skip = SKIP_SWITCH;
}

static uint8_t select_range(float span)
{
	uint8_t range = g_sys.range;

	if (span >= V_SPAN_DOWN && span <= V_SPAN_UP) {
		return range;
	}
    if (span > V_SAT) {
		return (range < 3u) ? (range + 1u) : 3u;
	}

	float iph = span/RF[range];
	if (iph < 0.0f) iph = 0.0f;
	for (uint8_t k = 0; k < 4u; k++) {
		if (iph * RF[k] <= V_SPAN_TARGET) return k;
	}
	return 3u;
}

void lux_init(void)
{
    set_range(3);
    skip = SKIP_BOOT;
}

void lux_task_10ms(void)
{
	if (skip < 0u) {
		skip--;
		return;
	}
	g_sys.settling = false;

	uint8_t range = g_sys.range;
	float span = g_sys.v_lux - g_sys.v_vref - offset[range];

	g_sys.overrange = (range == 3u && span > V_SAT);

	uint8_t range_new = select_range(span);
	if (range_new != range) {
		set_range(range_new);
		return;
	}

	float iph = span / RF[range];
	g_sys.lux = iph /47e-9f;
	if (g_sys.lux < 0) g_sys.lux = 0;

}
