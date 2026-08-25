#include "sg_device.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    int x, y, w, h;
} TileInfo;

typedef struct {
    SGFramebuffer *fb;
    SGPipeline    *pipe;
    TileInfo       tile;
    int            frame;
} TileJob;

static void rasterize_tile(void *data, int tile_x, int tile_y, void *user_data) {
    (void)tile_x; (void)tile_y; (void)user_data;
    TileJob *job = (TileJob *)data;
    SGFramebuffer *fb = job->fb;
    SGPipeline *pipe = job->pipe;
    int frame = job->frame;
    int x0 = job->tile.x, y0 = job->tile.y;
    int x1 = x0 + job->tile.w;
    int y1 = y0 + job->tile.h;
    if (x1 > fb->width) x1 = fb->width;
    if (y1 > fb->height) y1 = fb->height;

    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            SGFragmentInput fi;
            fi.uv = vec2((float)x / fb->width, (float)y / fb->height);
            fi.color = 0;
            fi.world_pos = vec3(0, 0, 0);
            if (pipe->fragment_shader)
                fb->color[y * fb->width + x] = pipe->fragment_shader(fi, frame, &pipe->uniforms);
        }
    }
}

void sg_rasterize_fullscreen(SGDevice *dev, SGPipeline *pipe, int frame) {
    int tw = dev->tile_size;
    SGFramebuffer *fb = dev->framebuffer;
    int cols = (fb->width + tw - 1) / tw;
    int rows = (fb->height + tw - 1) / tw;

    for (int ty = 0; ty < rows; ty++) {
        for (int tx = 0; tx < cols; tx++) {
            TileJob *job = (TileJob *)calloc(1, sizeof(TileJob));
            job->fb = dev->framebuffer;
            job->pipe = pipe;
            job->tile.x = tx * tw;
            job->tile.y = ty * tw;
            job->tile.w = tw;
            job->tile.h = tw;
            job->frame = frame;
            sg_threadpool_submit(dev->threadpool, rasterize_tile, job, tx, ty);
        }
    }
    sg_threadpool_wait(dev->threadpool);
}
