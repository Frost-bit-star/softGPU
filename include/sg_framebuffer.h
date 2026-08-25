#ifndef SG_FRAMEBUFFER_H
#define SG_FRAMEBUFFER_H

#include <stdint.h>

typedef struct {
    uint32_t *color;
    float    *depth;
    int       width;
    int       height;
} SGFramebuffer;

SGFramebuffer *sg_framebuffer_create(int width, int height);
void           sg_framebuffer_free(SGFramebuffer *fb);
void           sg_framebuffer_clear_color(SGFramebuffer *fb, uint32_t color);
void           sg_framebuffer_clear_depth(SGFramebuffer *fb);
void           sg_framebuffer_clear(SGFramebuffer *fb, uint32_t color);
void           sg_framebuffer_set_pixel(SGFramebuffer *fb, int x, int y, uint32_t color);
uint32_t       sg_framebuffer_get_pixel(SGFramebuffer *fb, int x, int y);
int            sg_png_write(const char *path, uint32_t *pixels, int w, int h);

#endif
