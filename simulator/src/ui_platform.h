#pragma once
#include <stdint.h>
#include <stdbool.h>
void simulator_ui_platform_init(uint32_t device, const char *path);
void simulator_ui_platform_shutdown(void);
void simulator_ui_connection(bool connected);
void simulator_ui_error(unsigned code);
