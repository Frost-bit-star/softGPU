#include "sg_pipeline.h"
#include <stdlib.h>
#include <string.h>

SGPipeline *sg_pipeline_create(void) {
    SGPipeline *p = (SGPipeline *)calloc(1, sizeof(SGPipeline));
    p->vertex_shader   = sg_vs_passthrough;
    p->fragment_shader = sg_fs_solid;
    p->cull_mode       = SG_CULL_BACK;
    p->depth_test      = 1;
    p->depth_write     = 1;
    p->wireframe       = 0;
    memset(&p->uniforms, 0, sizeof(SGShaderUniforms));
    p->uniforms.light_dir = vec3(0, 0, -1);
    return p;
}

void sg_pipeline_free(SGPipeline *p) {
    free(p);
}

void sg_pipeline_set_vertex_shader(SGPipeline *p, SGVertexShaderFn fn) {
    p->vertex_shader = fn;
}

void sg_pipeline_set_fragment_shader(SGPipeline *p, SGFragmentShaderFn fn) {
    p->fragment_shader = fn;
}

SGPipeline *sg_pipeline_builtin(const char *fragment_name) {
    SGPipeline *p = sg_pipeline_create();
    p->vertex_shader   = sg_shader_get_vertex(fragment_name);
    p->fragment_shader = sg_shader_get_fragment(fragment_name);
    return p;
}
