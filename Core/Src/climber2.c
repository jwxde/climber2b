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

// -- commander

typedef struct command_handler command_handler_t;
typedef void command_func_t();
typedef int scalar_func_t(int* v);

struct command_handler {
	command_handler_t* next;
	command_handler_t* down;
	command_func_t* cf;
	scalar_func_t* cs;
	char* name;
	char command_char;
};

// -- commander implementation

char buf[81];
int buf_i = -1;

bool handleKey(int key, command_handler_t** current_handler) {
	command_handler_t* ch = *current_handler;
	if(buf_i >= 0) {
		if (ch->cs == NULL) {
			SEGGER_RTT_printf(0, "Collecting input but no handler function!\r\n");
			buf_i = -1;
			return true;
		}
		if (key == '\r' || key == '\n') {
			if(buf_i > 80) {
				SEGGER_RTT_printf(0, "No more space in string buffer, how could this happen?\r\n");
				buf_i = -1;
				return true;
			}
			if(buf_i == 0) {
				SEGGER_RTT_printf(0, "Current value '%s' is %d\r\n", ch->name, ch->cs(NULL));
				buf_i = -1;
				return true;
			}
			buf[buf_i] = 0;
			int v;
			if (1 == sscanf(buf, "%d", &v)) {
				SEGGER_RTT_printf(0, "Set value of '%s' to %d\r\n", ch->name, ch->cs(&v));
			} else {
				SEGGER_RTT_printf(0, "Could not parse input '%s'\r\n", buf);
			}
			buf_i = -1;
			return true;
		}
		if (buf_i >= 80) {
			SEGGER_RTT_printf(0, "Too many input characters\r\n");
			buf_i = -1;
			return true;
		}
		buf[buf_i++] = key;
		return false;
	}
	while(ch != NULL && key != ch->command_char) {
		ch = ch->next;
	}
	if (ch != NULL && key == ch->command_char) {
		if(ch->down) {
			*current_handler = ch->down;
			return false;
		}
		if(ch->cf != NULL) {
			ch->cf();
			return true;
		}
		if(ch->cs != NULL) {
			buf_i = 0;
			*current_handler = ch;
			return false;
		}
		SEGGER_RTT_printf(0, "No action registered for key %c\r\n", key);
		return true;
	} else {
		SEGGER_RTT_printf(0, "Unknown key %c\r\n", key);
		return true;
	}
}

command_handler_t* _baseHandler(command_handler_t* h, char* name, int key) {
	command_handler_t* nh = malloc(sizeof(command_handler_t));
	nh->command_char = key;
	nh->next = h;
	if(name == NULL) {
		nh->name = "unknown";
	} else {
		nh->name = name;
	}
	nh->down = NULL;
	nh->cf = NULL;
	nh->cs = NULL;
	return nh;
}

command_handler_t* addHandler(command_handler_t* h, char* name, int key, command_func_t* f) {
	command_handler_t* nh = _baseHandler(h, name, key);
	nh->cf = f;
	return nh;
}

command_handler_t* addScalar(command_handler_t* h, char* name, int key, scalar_func_t* f) {
	command_handler_t* nh = _baseHandler(h, name, key);
	nh->cs = f;
	return nh;
}

command_handler_t* addLevel(command_handler_t* h, char* name, int key, command_handler_t* level) {
	command_handler_t* nh = _baseHandler(h, name, key);
	nh->down = level;
	return nh;
}

// ----

command_handler_t* ch;
command_handler_t* current_command;

int v_d = 0;
int angle_sp = 0;
// TODO: These should come from flash or be obtained by automatic calibration
int tu1 = -800, tu2 = -2200, tv1 = 0, tv2 = -2500, tw1 = -1200, tw2 = -3500;
bool trim_changed;

int v_d_handler(int* v) {
	if(v != NULL) v_d = *v;
	return v_d;
}

int trim_handler(int* v, int c) {
	if(v != NULL) {
		switch(c) {
		case 'u': tu1 = *v; trim_changed = true; break;
		case 'v': tv1 = *v; trim_changed = true; break;
		case 'w': tw1 = *v; trim_changed = true; break;
		case 'U': tu2 = *v; trim_changed = true; break;
		case 'V': tv2 = *v; trim_changed = true; break;
		case 'W': tw2 = *v; trim_changed = true; break;
		}
	}
	switch(c) {
	case 'u': return tu1;
	case 'v': return tv1;
	case 'w': return tw1;
	case 'U': return tu2;
	case 'V': return tv2;
	case 'W': return tw2;
	}
	return -123456;
}

int tu1_handler(int* v) {
	return trim_handler(v, 'u');
}
int tv1_handler(int* v) {
	return trim_handler(v, 'v');
}
int tw1_handler(int* v) {
	return trim_handler(v, 'w');
}
int tu2_handler(int* v) {
	return trim_handler(v, 'U');
}
int tv2_handler(int* v) {
	return trim_handler(v, 'V');
}
int tw2_handler(int* v) {
	return trim_handler(v, 'W');
}

int angle_sp_handler(int* v) {
	if(v != NULL) angle_sp = *v;
	return angle_sp;
}

void move_forward() {
	angle_sp += 128;
}

void move_backward() {
	angle_sp -= 128;
}

void info() {
	SEGGER_RTT_printf(0, "angle %d, angle_sp = %d, phase currents %d, %d, %d\r\n",
			read_angle(as5048_results.half_words),
			angle_sp,
			adc_engine_get_phase_current(0, 0),
			adc_engine_get_phase_current(1, 0),
			adc_engine_get_phase_current(2, 0));
}

void register_commands() {
	ch = NULL;
	ch = addScalar(ch, "angle_sp", 'a', angle_sp_handler);
	ch = addScalar(ch,  "v_d", 'v',  v_d_handler);
	ch = addHandler(ch, "forward", 'f', move_forward);
	ch = addHandler(ch, "backward", 'b', move_backward);
	ch = addHandler(ch, "info", 'i', info);
	command_handler_t* t = NULL;
	t = addScalar(t, "u1", 'u', tu1_handler);
	t = addScalar(t, "v1", 'v', tv1_handler);
	t = addScalar(t, "w1", 'w', tw1_handler);
	t = addScalar(t, "u2", 'U', tu2_handler);
	t = addScalar(t, "v2", 'V', tv2_handler);
	t = addScalar(t, "w2", 'W', tw2_handler);
	ch = addLevel(ch, "trim", 't', t);
}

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

	register_commands();
	current_command = ch;

}

void main_loop() {
	HAL_Delay(50);
	int c = SEGGER_RTT_GetKey();
	if(c >= 0) {
		if(handleKey(c, &current_command)) {
			current_command = ch;
		}
		if(trim_changed) {
			driver_control_set_trim(driver_control, tu1, tv1, tw1, tu2, tv2, tw2);
			trim_changed = false;
		}
	} else {
		float alpha = angle_sp/4096.0 * 2.0 * M_PI;
		int a = v_d * cos(alpha);
		int b = v_d * sin(alpha);
		driver_control_set_rates(driver_control, a, b);
	}
}

void error_handler_message() {
	  SEGGER_RTT_printf(0, "Invoked error handler, stopping all action\r\n");
}
