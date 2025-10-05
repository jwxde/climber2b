/*
 * adc_engine.h
 *
 *  Created on: Oct 4, 2025
 *      Author: jan
 */

#ifndef INC_ADC_ENGINE_H_
#define INC_ADC_ENGINE_H_

#include <stdint.h>

#define N_SAMPLES_PER_CYCLE 100

typedef struct {
	uint16_t samples[N_SAMPLES_PER_CYCLE*2];
	uint16_t current_cycle_start;
	uint16_t last_cycle_start;
} adc_results_t;

void adc_engine_init();
int adc_engine_get_phase_current(int i, int k);

#endif /* INC_ADC_ENGINE_H_ */
