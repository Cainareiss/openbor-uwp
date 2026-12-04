#ifndef OPENBOR_UWP_PRESENT_H
#define OPENBOR_UWP_PRESENT_H
#include <SDL.h>

/* Destination in physical renderer pixels, independent of the module's texture size. */
static inline SDL_Rect uwp_game_rect(int w, int h, int src_w, int src_h, int stretch)
{
    SDL_Rect dst = {0, 0, w, h};
    if (stretch || src_w <= 0 || src_h <= 0) return dst;
    if ((Sint64)w * src_h > (Sint64)h * src_w) {
        dst.w = (int)((Sint64)h * src_w / src_h);
        dst.x = (w - dst.w) / 2;
    } else {
        dst.h = (int)((Sint64)w * src_h / src_w);
        dst.y = (h - dst.h) / 2;
    }
    return dst;
}
#endif
