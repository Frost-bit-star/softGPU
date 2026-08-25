#ifndef SG_FONT_H
#define SG_FONT_H

#include "sg_framebuffer.h"
#include <stdint.h>

void sg_draw_text(SGFramebuffer *fb, const char *text, int x, int y,
                  uint32_t color, int scale);
void sg_draw_text_centered(SGFramebuffer *fb, const char *text, int cx, int cy,
                           uint32_t color, int scale);
int  sg_text_width(const char *text, int scale);
int  sg_text_height(int scale);

#endif
