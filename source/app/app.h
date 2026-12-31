#pragma once
#include <stdint.h>
#include "plat.h"
#define APP_NAME "SLOW SLIP"
#define APP_SPLASH_RGB RGB(194,242,142)
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 132u)
#define APP_TOUCH
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
/* Leave AMB-1's project pair alone, keep shared calibration at 0xDC000. */
#define SLIP_SETTINGS_OFF 0xB7000u
#define APP_STORE_MAP {SLIP_SETTINGS_OFF, 0xDC000u}
#define APP_STORE_BOUNCE 1
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *,const char *);
#define APP_HOST_EXPECT
int app_expect(const char *, int *);
