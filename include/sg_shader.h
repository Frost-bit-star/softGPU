#ifndef SG_SHADER_H
#define SG_SHADER_H

#include "sg_math.h"
#include <stdint.h>

typedef Vec4 (*SGVertexShaderFn)(Vec3 position, uint32_t color, Vec2 uv, void *uniforms);

typedef struct {
    uint32_t color;
    Vec2     uv;
    Vec3     world_pos;
} SGFragmentInput;

typedef uint32_t (*SGFragmentShaderFn)(SGFragmentInput input, int frame, void *uniforms);

typedef struct {
    const char *name;
    SGVertexShaderFn   vertex;
    SGFragmentShaderFn fragment;
} SGBuiltinShader;

typedef struct {
    int        width;
    int        height;
    int        frame;
    float      time;
    Mat4       mvp;
    Vec3       light_dir;
    Vec3       camera_pos;
    uint32_t   palette[8];
    float      params[8];
} SGShaderUniforms;

SGVertexShaderFn   sg_shader_get_vertex(const char *name);
SGFragmentShaderFn sg_shader_get_fragment(const char *name);
const char        *sg_shader_list(void);
void               sg_shader_free_list(char *list);

Vec4 sg_vs_passthrough(Vec3 position, uint32_t color, Vec2 uv, void *uniforms);
uint32_t           sg_fs_solid(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_gradient(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_checker(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_plasma(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_radial(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_mandelbrot(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_fire(SGFragmentInput in, int frame, void *u);
uint32_t           sg_fs_rainbow(SGFragmentInput in, int frame, void *u);

#endif
