#ifndef OPENBOR_UWP_GAMEPADS_H
#define OPENBOR_UWP_GAMEPADS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { UWP_PAD_SLOTS = 4, UWP_PAD_KEY_BASE = 1024 };
enum uwp_button {
    PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_A, PAD_B, PAD_X, PAD_Y,
    PAD_LB, PAD_RB, PAD_MENU, PAD_VIEW, PAD_LT, PAD_RT, PAD_LS, PAD_RS,
    PAD_BUTTON_COUNT
};

void uwp_pads_poll(void);
uint32_t uwp_pad_held(int slot);
uint32_t uwp_pad_pressed(int slot);
const char *uwp_pad_keyname(int code);
void uwp_pads_close(void);

#ifdef __cplusplus
}
#endif
#endif
