#include <commander.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <SEGGER_RTT.h>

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
