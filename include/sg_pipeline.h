#ifndef SG_PIPELINE_H
#define SG_PIPELINE_H

#include "sg_shader.h"

typedef enum {
    SG_CULL_NONE,
    SG_CULL_BACK,
    SG_CULL_FRONT
} SGCullMode;

typedef struct {
    SGVertexShaderFn   vertex_shader;
    SGFragmentShaderFn fragment_shader;
    SGCullMode         cull_mode;
    int                depth_test;
    int                depth_write;
    int                wireframe;
    SGShaderUniforms   uniforms;
} SGPipeline;

SGPipeline *sg_pipeline_create(void);
void        sg_pipeline_free(SGPipeline *p);
void        sg_pipeline_set_vertex_shader(SGPipeline *p, SGVertexShaderFn fn);
void        sg_pipeline_set_fragment_shader(SGPipeline *p, SGFragmentShaderFn fn);
SGPipeline *sg_pipeline_builtin(const char *fragment_name);

#endif
