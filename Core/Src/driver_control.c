#include "driver_control.h"
#include "main.h"
#include <stdint.h>
#include <stdbool.h>
#include <SEGGER_RTT.h>
// #include "motor.h"

/*
 * We use timer A, B and C for the motor phases. Timer E is used for the converter.
 * Pin assignments on Nucleo 64:
 * - CHA1: PA8 = CN10-23/D7, CHA2: PA9 = CN10-21/D8
 * - CHB1: PA10 = CN10-33/D2, CHB2: PA11 = CN10-14
 * - CHC1: PB12 = CN10-16, CHC2; PB13 = CN10-30
 * - CHE1: PC8 = CN10-2, CHE2: PC9 = CN10-1
 * For every timer, channel 1 is used to switch the half bridge, channel 2 to enable it.
 */

// TODO: Insert intermediary states with same power, e.g. {sqrt(3), 0, -sqrt(3)}.
// TODO: Possibly repeat this exercise one more time
// TODO: Can't we just compute this in a recursive procedure?
// The recipe is this: Insert one element between two others that is the sum of them,
// then adjust power. This way you can start from a basic triplet. Interestingly at the first
// level no power adjustment is needed.
// Could do the power adjustment by using a sqrt function or by searching for an adusted power
// level.
// How to represent this with integers? Will need to introduce another scale.
/** one unit of current */
#define n1 8192
/** two units of current */
#define n2 2*8192
/** sqrt(3) units of current */
#define n3 14189
// We picked 8192 because that lets us approximate sqrt(3) really well: sqrt(3)*8192 is 14188.960

struct driver_control_pwm {
    // Three slices for motor PWM, one for the trigger
    HRTIM_HandleTypeDef* hhrtim;
    int center;
    int e1[3];
    int e2[3];
};

typedef struct driver_control_pwm driver_control_pwm_t;

extern HRTIM_HandleTypeDef hhrtim1;

driver_control_t* driver_control_create() {
    driver_control_pwm_t* dc = (driver_control_pwm_t *) malloc(sizeof(driver_control_pwm_t));
    dc->hhrtim = &hhrtim1;
    return (driver_control_t*) dc;
}

void driver_control_init(driver_control_t *d) {

    driver_control_pwm_t *dc = (driver_control_pwm_t*) d;
    if (dc->hhrtim == NULL) {
    	SEGGER_RTT_printf(0, "HRTIM not set.\r\n");
    	Error_Handler();
    }

    dc->center = 0x3520;
    for(int i = 0; i < 3; i++) {
    	dc->e1[i] = dc->center;
    	dc->e2[i] = 3 * dc->center;
    }

    HAL_HRTIM_SimpleBaseStart(dc->hhrtim, HRTIM_TIMERINDEX_MASTER);
    HAL_HRTIM_SimpleBaseStart(dc->hhrtim, HRTIM_TIMERINDEX_TIMER_A);
    HAL_HRTIM_SimpleBaseStart(dc->hhrtim, HRTIM_TIMERINDEX_TIMER_B);
    HAL_HRTIM_SimpleBaseStart(dc->hhrtim, HRTIM_TIMERINDEX_TIMER_C);
    HAL_HRTIM_SimpleOCStart(dc->hhrtim, HRTIM_TIMERINDEX_TIMER_A, HRTIM_OUTPUT_TA1);
    HAL_HRTIM_SimpleOCStart(dc->hhrtim, HRTIM_TIMERINDEX_TIMER_B, HRTIM_OUTPUT_TB1);
    HAL_HRTIM_SimpleOCStart(dc->hhrtim, HRTIM_TIMERINDEX_TIMER_C, HRTIM_OUTPUT_TC1);
}

void driver_control_set_rates(driver_control_t *d, int a, int b) {

    driver_control_pwm_t *dc = (driver_control_pwm_t*) d;

    // Compute three values of sum 0.
    // Scale for n1, n2, n3 is 2*8192 = 1 << 14.
    // We need to stay below 1 << 29 which is guaranteed as long as abs(a), abs(b) < 1 << 14 as well.
    long u = (a * n2) >> 14;
    long v = (- a * n1 + b * n3) >> 14;
    // long w = - a * n1 - b * n3;

    int offset_u = (dc->center * u) >> 14;
    int offset_v = (dc->center * v) >> 14;
    int offset_w = -(offset_u + offset_v);

    int limit = dc->center - 0x0500;
    if(offset_u < -limit) {
    	offset_u = - limit;
    	SEGGER_RTT_printf(0, "Limiting u");
    }
    if(offset_u > limit) {
    	offset_u = limit;
    	SEGGER_RTT_printf(0, "Limiting u");
    }
    if(offset_v < -limit) {
    	offset_v = - limit;
    	SEGGER_RTT_printf(0, "Limiting v");
    }
    if(offset_v > limit) {
    	offset_v = limit;
    	SEGGER_RTT_printf(0, "Limiting v");
    }
    if(offset_w < -limit) {
    	offset_w = - limit;
    	SEGGER_RTT_printf(0, "Limiting w");
    }
    if(offset_w > limit) {
    	offset_w = limit;
    	SEGGER_RTT_printf(0, "Limiting w");
    }

    dc->hhrtim->Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = dc->e1[0] - offset_u;
    dc->hhrtim->Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR = dc->e1[1] - offset_v;
    dc->hhrtim->Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_C].CMP1xR = dc->e1[2] - offset_w;
    dc->hhrtim->Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP3xR = dc->e2[0] + offset_u;
    dc->hhrtim->Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP3xR = dc->e2[1] + offset_v;
    dc->hhrtim->Instance->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_C].CMP3xR = dc->e2[2] + offset_w;

    SEGGER_RTT_printf(0, "Phases %5d %5d %5d\r\n", dc->center - offset_u, dc->center - offset_v, dc->center - offset_w);

}

void driver_control_motor_enable(driver_control_t *d, bool drivers_on) {
    driver_control_pwm_t *dc = (driver_control_pwm_t*) d;
    // TODO
}

// vi: sw=4 sts=4 et
