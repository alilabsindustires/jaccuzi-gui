#ifndef HW_MANAGER_H
#define HW_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

void hw_init_early(void);
void hw_start_background_task(void);
void hw_update_raw_touch_sample(uint16_t raw_x, uint16_t raw_y, bool pressed);

#endif // HW_MANAGER_H
