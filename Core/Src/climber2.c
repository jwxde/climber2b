#include "main.h"
#include <SEGGER_RTT.h>
#include <adc_engine.h>
#include <driver_control.h>
#include <as5048.h>
#include <math.h>

#define ITM_Port32(n) (*((volatile unsigned long *)(0xE0000000 + 4*n)))

uint16_t current_angle;
as5048_msgs_t as5048_commands;
as5048_msgs_t as5048_results;
driver_control_t* driver_control;

int n = 0;

extern TIM_HandleTypeDef htim2;
extern SPI_HandleTypeDef hspi3;
extern DMA_HandleTypeDef hdma_spi3_rx;

extern TIM_HandleTypeDef htim2;
extern DMA_HandleTypeDef hdma_tim2_ch2;


void main_setup() {

	ITM_Port32(31) = 1;


	SEGGER_RTT_printf(0, "Init done ...\r\n");
	ITM_Port32(31) = 2;

	as5048_commands_init(as5048_commands.half_words);
	HAL_StatusTypeDef s;
	s = HAL_DMA_Start(&hdma_tim2_ch2, (uint32_t) as5048_commands.words, (uint32_t) &hspi3.Instance->DR, 4);
	if(s != HAL_OK) {
	  SEGGER_RTT_printf(0, "Problem initializing DMA for TIM2: %d", s);
	  Error_Handler();
	}
	__HAL_TIM_ENABLE_DMA(&htim2, TIM_DMA_CC2);

	s = HAL_DMA_Start(&hdma_spi3_rx, (uint32_t) &hspi3.Instance->DR, (uint32_t) as5048_results.words, 4);
	if(s != HAL_OK) {
	  SEGGER_RTT_printf(0, "Problem initializing DMA for SPI3: %d\r\n", s);
	  Error_Handler();
	}
	SET_BIT(hspi3.Instance->CR2, SPI_CR2_RXDMAEN);

	s = HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
	if(s != HAL_OK) {
	  SEGGER_RTT_printf(0, "Problem starting TIM2 channel 1: %d", s);
	  Error_Handler();
	}

	s = HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
	if(s != HAL_OK) {
	  SEGGER_RTT_printf(0, "Problem starting TIM2 channel 2: %d\r\n", s);
	  Error_Handler();
	}

	driver_control = driver_control_create();
	driver_control_init(driver_control);

	__HAL_SPI_ENABLE(&hspi3);

	adc_engine_init();

}

void main_loop() {
	HAL_Delay(50);
	int c = SEGGER_RTT_GetKey();
	if(c >= 0) {
		SEGGER_RTT_printf(0, "Got key '%c'\r\n", c);
	} else {
		float alpha = n/72.0 * 2*M_PI;
		int a = 2000.0 * cos(alpha);
		int b = 2000.0 * sin(alpha);
		driver_control_set_rates(driver_control, a, b);
		SEGGER_RTT_printf(0, "angle %d, angle_sp %d, phase currents %d, %d, %d\r\n",
				read_angle(as5048_results.half_words),
				(int) floorf(alpha * (1 << 14) / 2.0 / M_PI),
				adc_engine_get_phase_current(0, 0),
				adc_engine_get_phase_current(1, 0),
				adc_engine_get_phase_current(2, 0));
		n++;
	}
}

void error_handler_message() {
	  SEGGER_RTT_printf(0, "Invoked error handler, stopping all action\r\n");
}
