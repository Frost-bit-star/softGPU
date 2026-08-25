#include "sg_device.h"
#include <stdlib.h>
#include <string.h>

SGDevice *sg_device_create(int width, int height) {
    SGDevice *dev = (SGDevice *)calloc(1, sizeof(SGDevice));
    dev->framebuffer = sg_framebuffer_create(width, height);
    dev->pipeline_count = 0;
    dev->current_pipeline = 0;
    dev->tile_size = 32;
    dev->threadpool = sg_threadpool_create(sg_threadpool_cpu_count());
    return dev;
}

void sg_device_destroy(SGDevice *dev) {
    if (!dev) return;
    sg_threadpool_destroy(dev->threadpool);
    sg_framebuffer_free(dev->framebuffer);
    for (int i = 0; i < dev->pipeline_count; i++)
        sg_pipeline_free(dev->pipelines[i]);
    free(dev);
}

int sg_device_add_pipeline(SGDevice *dev, SGPipeline *pipeline) {
    if (dev->pipeline_count >= SG_MAX_PIPELINES) return -1;
    dev->pipelines[dev->pipeline_count] = pipeline;
    return dev->pipeline_count++;
}

void sg_device_set_pipeline(SGDevice *dev, int index) {
    if (index >= 0 && index < dev->pipeline_count)
        dev->current_pipeline = index;
}

void sg_device_execute(SGDevice *dev, SGCommandBuffer *cb, int frame) {
    sg_cmd_buffer_execute(cb, dev->framebuffer, dev->pipelines, dev->pipeline_count, frame);
}
