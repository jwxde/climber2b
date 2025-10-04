#include <adc_engine.h>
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


void adc_engine_init() {
	HAL_ADC_Start_DMA(&hadc1, (uint32_t *) i_bat.samples, 2*N_SAMPLES_PER_CYCLE);
	HAL_ADC_Start_DMA(&hadc2, (uint32_t *) v_mot.samples, 2*N_SAMPLES_PER_CYCLE);
	HAL_ADC_Start_DMA(&hadc3, (uint32_t *) i_phase[0].samples, 2*N_SAMPLES_PER_CYCLE);
	HAL_ADC_Start_DMA(&hadc4, (uint32_t *) i_phase[1].samples, 2*N_SAMPLES_PER_CYCLE);
	HAL_ADC_Start_DMA(&hadc5, (uint32_t *) i_phase[2].samples, 2*N_SAMPLES_PER_CYCLE);
}
