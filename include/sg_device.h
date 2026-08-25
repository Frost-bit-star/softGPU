#ifndef SG_DEVICE_H
#define SG_DEVICE_H

#include "sg_framebuffer.h"
#include "sg_pipeline.h"
#include "sg_command.h"
#include "sg_threadpool.h"

#define SG_MAX_PIPELINES 64

typedef struct {
    SGFramebuffer *framebuffer;
    SGPipeline    *pipelines[SG_MAX_PIPELINES];
    int            pipeline_count;
    int            current_pipeline;
    SGThreadPool  *threadpool;
    int            tile_size;
} SGDevice;

SGDevice *sg_device_create(int width, int height);
void      sg_device_destroy(SGDevice *dev);
int       sg_device_add_pipeline(SGDevice *dev, SGPipeline *pipeline);
void      sg_device_set_pipeline(SGDevice *dev, int index);
void      sg_device_execute(SGDevice *dev, SGCommandBuffer *cb, int frame);

#endif
