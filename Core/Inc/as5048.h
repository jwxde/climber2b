typedef union {
	uint32_t words[2];
	uint16_t half_words[4];
} as5048_msgs_t;

void as5048_commands_init(uint16_t* commands);
int16_t read_angle(uint16_t *results);
