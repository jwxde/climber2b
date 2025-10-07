#include <stdbool.h>
typedef void driver_control_t;

/** Create driver control */
driver_control_t* driver_control_create();
/** Initialize driver */
void driver_control_init(driver_control_t *dc);
/**
 * Enable (or disable) the driver
 * @param drivers_on should the drivers be activated?
 */
void driver_control_motor_enable(driver_control_t *dc, bool drivers_on);

void driver_control_set_rates(driver_control_t *dc, int a, int b);
