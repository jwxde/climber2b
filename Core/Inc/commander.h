#include <stdbool.h>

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

command_handler_t* addHandler(command_handler_t* h, char* name, int key, command_func_t* f);
command_handler_t* addScalar(command_handler_t* h, char* name, int key, scalar_func_t* f);
command_handler_t* addLevel(command_handler_t* h, char* name, int key, command_handler_t* level);

bool handleKey(int key, command_handler_t** current_handler);
