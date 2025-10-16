#include <stdbool.h>
typedef void driver_control_t;

/** Create driver control */
driver_control_t* driver_control_create();
/** Initialize driver */
void driver_control_init(driver_control_t *dc);
void driver_control_set_trim(driver_control_t *d, int tu1, int tv1, int tw1, int tu2, int tv2, int tw2);
void driver_control_set_rates(driver_control_t *dc, int a, int b);

/**
 * Enable (or disable) the driver
 * @param drivers_on should the drivers be activated?
 */
void driver_control_motor_enable(driver_control_t *dc, bool drivers_on);

