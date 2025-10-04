#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stm32g4xx_hal.h>
#include <stm32g4xx_hal_spi.h>

#define AS5048_REG_ANGLE 0x3FFF
#define AS5048_REG_MAGNITUDE 0x3FFE
#define AS5048_REG_DIAG 0x3FFD
#define AS5048_REG_ERR 0x0001

#define AS5048_READ (1<<14)

void as5048_commands_init(uint16_t* commands) {
	for (int i = 0; i < 4; i++) {
		uint16_t command;
		switch (i) {
		case 0: command = AS5048_READ | AS5048_REG_ANGLE; break;
		case 1: command = AS5048_READ | AS5048_REG_MAGNITUDE; break;
		case 2: command = AS5048_READ | AS5048_REG_DIAG; break;
		case 3: command = AS5048_READ | AS5048_REG_ERR; break;
		}
	    command |= __builtin_parity(command)<<15;
		commands[i] = command;
	}
}

static bool spi_parity_ok = true;
static bool spi_error = false;

void check_spi_response(int r) {
    spi_parity_ok = __builtin_parity(r) == 0;
    spi_error = (r & 0x7fff) >> 14;
}

int16_t read_angle(uint16_t *results) {
    check_spi_response(results[1]);
    if(!spi_parity_ok) return -1;
    if(spi_error) return -2;
    return results[1] & 0x3fff;
}
