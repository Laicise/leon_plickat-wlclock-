#ifndef WLCLOCK_RENDER_H
#define WLCLOCK_RENDER_H

#include<stdbool.h>

struct Wlclock_surface;

void render_background_frame (struct Wlclock_surface *surface);
void render_digital_frame (struct Wlclock_surface *surface);
void init_digital_clock_dimensions (void);

#endif
