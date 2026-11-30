/* Small SDL2_gfx-compatible frame limiter used by the OpenBOR SDL backend. */
#ifndef OPENBOR_SDL2_FRAMERATE_H
#define OPENBOR_SDL2_FRAMERATE_H

#include <SDL.h>

typedef struct FPSmanager
{
    Uint32 last_ticks;
    Uint32 frame_delay;
} FPSmanager;

static inline void SDL_initFramerate(FPSmanager *manager)
{
    manager->last_ticks = SDL_GetTicks();
    manager->frame_delay = 0;
}

static inline void SDL_setFramerate(FPSmanager *manager, int rate)
{
    manager->frame_delay = (rate > 0) ? (1000u / (Uint32)rate) : 0;
}

static inline void SDL_framerateDelay(FPSmanager *manager)
{
    Uint32 now = SDL_GetTicks();
    Uint32 elapsed = now - manager->last_ticks;
    if(manager->frame_delay > elapsed)
        SDL_Delay(manager->frame_delay - elapsed);
    manager->last_ticks = SDL_GetTicks();
}

#endif
