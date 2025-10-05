#include <adc_engine.h>
#include <SEGGER_RTT.h>
#include <main.h>

adc_results_t i_bat;
adc_results_t v_mot;
adc_results_t i_phase[3];

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern ADC_HandleTypeDef hadc4;
extern ADC_HandleTypeDef hadc5;
extern DMA_HandleTypeDef hdma_adc1;
extern DMA_HandleTypeDef hdma_adc2;
extern DMA_HandleTypeDef hdma_adc3;
extern DMA_HandleTypeDef hdma_adc4;
extern DMA_HandleTypeDef hdma_adc5;

extern DAC_HandleTypeDef hdac3;
extern DAC_HandleTypeDef hdac4;

extern OPAMP_HandleTypeDef hopamp3;
extern OPAMP_HandleTypeDef hopamp5;
extern OPAMP_HandleTypeDef hopamp6;

typedef struct {
	ADC_HandleTypeDef* hadc;
	OPAMP_HandleTypeDef* hopamp;
	DAC_HandleTypeDef* hdac;
	uint32_t channel;
	int16_t bias;
} i_phase_config_t;

// i_bat is on PA0 (Arduino A0) and v_mot is on PA4 (Arduino A2)
// i_phase[0] is on PB2, i_phase[1] is on PA1 (Arduino A1) and i_phase[2] is on PB15

i_phase_config_t i_phase_config[3] = {
	{ .hadc = &hadc3, .hopamp = &hopamp3, .hdac = &hdac3, .channel = DAC_CHANNEL_2, .bias = 2048 + 40 },
	{ .hadc = &hadc4, .hopamp = &hopamp6, .hdac = &hdac3, .channel = DAC_CHANNEL_1, .bias = 2048 + 25 },
	{ .hadc = &hadc5, .hopamp = &hopamp5, .hdac = &hdac4, .channel = DAC_CHANNEL_2, .bias = 2048 + 40 }
};

void adc_engine_init() {

	for(int i = 0; i < 3; i++) {
		i_phase_config_t p = i_phase_config[i];
		if(HAL_OK != HAL_OPAMP_Start(p.hopamp)) {
			SEGGER_RTT_printf(0, "Problem starting OPAMP for phase %d\r\n", i);
			Error_Handler();
		}
		switch(p.channel) {
		case DAC_CHANNEL_1:
			p.hdac->Instance->DHR12R1 = p.bias;
			break;
		case DAC_CHANNEL_2:
			p.hdac->Instance->DHR12R2 = p.bias;
			break;
		}
		if(HAL_OK != HAL_DAC_Start(p.hdac, p.channel)) {
			SEGGER_RTT_printf(0, "Problem starting bias DAC channel for phase %d\r\n", i);
			Error_Handler();
		}
	}

	if(HAL_OK != HAL_ADC_Start_DMA(&hadc1, (uint32_t *) i_bat.samples, 2*N_SAMPLES_PER_CYCLE)) {
		SEGGER_RTT_printf(0, "Problem starting ADC1\r\n");
		Error_Handler();
	}

	if(HAL_OK != HAL_ADC_Start_DMA(&hadc2, (uint32_t *) v_mot.samples, 2*N_SAMPLES_PER_CYCLE)) {
		SEGGER_RTT_printf(0, "Problem starting ADC2\r\n");
		Error_Handler();
	}


	for(int i = 0; i < 3; i++) {
		i_phase_config_t p = i_phase_config[i];
		if(HAL_OK != HAL_ADC_Start_DMA(p.hadc, (uint32_t *) i_phase[i].samples, 2*N_SAMPLES_PER_CYCLE)) {
			SEGGER_RTT_printf(0, "Problem starting ADC for phase %d\r\n", i);
			Error_Handler();
		}
	}
}

int adc_engine_get_phase_current(int i, int k) {
	return -(i_phase[i].samples[k] - i_phase_config[i].bias);
}
