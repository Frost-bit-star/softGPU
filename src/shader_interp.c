#include "sg_shader.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

Vec4 sg_vs_passthrough(Vec3 position, uint32_t color, Vec2 uv, void *uniforms) {
    (void)color; (void)uv;
    SGShaderUniforms *u = (SGShaderUniforms *)uniforms;
    Vec4 clip = mat4_mul_vec4(u->mvp, vec4(position.x, position.y, position.z, 1.0f));
    return clip;
}

uint32_t sg_fs_solid(SGFragmentInput in, int frame, void *u) {
    (void)in; (void)frame; (void)u;
    SGShaderUniforms *su = (SGShaderUniforms *)u;
    return su->palette[0] ? su->palette[0] : 0xFFFFFFFF;
}

uint32_t sg_fs_gradient(SGFragmentInput in, int frame, void *u) {
    (void)in; (void)frame;
    SGShaderUniforms *su = (SGShaderUniforms *)u;
    float t = su->params[0];
    uint32_t c0 = su->palette[0] ? su->palette[0] : 0xFFFF0000;
    uint32_t c1 = su->palette[1] ? su->palette[1] : 0xFF0000FF;
    float dx = (float)frame;
    (void)dx;
    float freq = su->params[1] > 0 ? su->params[1] : 0.01f;
    float blend = fmodf((float)in.uv.x + t * 0.01f, 1.0f);
    if (blend < 0) blend += 1.0f;
    (void)freq;
    uint8_t r = (uint8_t)( ((c0>>16)&0xFF) * (1-blend) + ((c1>>16)&0xFF) * blend );
    uint8_t g = (uint8_t)( ((c0>>8)&0xFF) * (1-blend) + ((c1>>8)&0xFF) * blend );
    uint8_t b = (uint8_t)( (c0&0xFF) * (1-blend) + (c1&0xFF) * blend );
    return 0xFF000000 | ((uint32_t)r<<16) | ((uint32_t)g<<8) | b;
}

uint32_t sg_fs_checker(SGFragmentInput in, int frame, void *u) {
    (void)frame;
    SGShaderUniforms *su = (SGShaderUniforms *)u;
    float scale = su->params[0] > 0 ? su->params[0] : 10.0f;
    uint32_t c0 = su->palette[0] ? su->palette[0] : 0xFFFFFFFF;
    uint32_t c1 = su->palette[1] ? su->palette[1] : 0xFF000000;
    int cx = (int)(in.uv.x * scale);
    int cy = (int)(in.uv.y * scale);
    return ((cx + cy) & 1) ? c1 : c0;
}

uint32_t sg_fs_plasma(SGFragmentInput in, int frame, void *u) {
    (void)u;
    float fx = in.uv.x * 8.0f - 4.0f;
    float fy = in.uv.y * 8.0f - 4.0f;
    float t = (float)frame * 0.1f;
    float v1 = sinf(fx + t);
    float v2 = sinf(fy * 0.5f + t * 0.7f);
    float v3 = sinf((fx + fy) * 0.5f + t * 0.3f);
    float v4 = sinf(sqrtf(fx*fx + fy*fy + 1.0f) + t * 0.5f);
    float v = (v1 + v2 + v3 + v4) * 0.25f + 0.5f;
    uint8_t r = (uint8_t)(sinf(v * 3.14159f * 2.0f) * 127 + 128);
    uint8_t g = (uint8_t)(sinf(v * 3.14159f * 2.0f + 2.094f) * 127 + 128);
    uint8_t b = (uint8_t)(sinf(v * 3.14159f * 2.0f + 4.189f) * 127 + 128);
    return 0xFF000000 | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

uint32_t sg_fs_radial(SGFragmentInput in, int frame, void *u) {
    (void)frame;
    SGShaderUniforms *su = (SGShaderUniforms *)u;
    float cx = su->params[0] > 0 ? su->params[0] : 0.5f;
    float cy = su->params[1] > 0 ? su->params[1] : 0.5f;
    uint32_t c0 = su->palette[0] ? su->palette[0] : 0xFFFFFFFF;
    uint32_t c1 = su->palette[1] ? su->palette[1] : 0xFF000000;
    float dx = in.uv.x - cx;
    float dy = in.uv.y - cy;
    float d = sqrtf(dx*dx + dy*dy) * 2.0f;
    if (d > 1.0f) d = 1.0f;
    uint8_t r = (uint8_t)( ((c0>>16)&0xFF) * (1-d) + ((c1>>16)&0xFF) * d );
    uint8_t g = (uint8_t)( ((c0>>8)&0xFF) * (1-d) + ((c1>>8)&0xFF) * d );
    uint8_t b = (uint8_t)( (c0&0xFF) * (1-d) + (c1&0xFF) * d );
    return 0xFF000000 | ((uint32_t)r<<16) | ((uint32_t)g<<8) | b;
}

uint32_t sg_fs_mandelbrot(SGFragmentInput in, int frame, void *u) {
    (void)u;
    float zoom = 1.0f + (float)frame * 0.002f;
    float cx = (in.uv.x - 0.5f) * 3.0f / zoom - 0.5f;
    float cy = (in.uv.y - 0.5f) * 3.0f / zoom;
    float zx = 0, zy = 0;
    int iter = 0;
    while (zx*zx + zy*zy < 4.0f && iter < 64) {
        float tmp = zx*zx - zy*zy + cx;
        zy = 2.0f*zx*zy + cy;
        zx = tmp;
        iter++;
    }
    if (iter >= 64) return 0xFF000000;
    float t = (float)iter / 64.0f;
    uint8_t r = (uint8_t)(9 * (1-t) * t*t*t * 255);
    uint8_t g = (uint8_t)(15 * (1-t)*(1-t) * t*t * 255);
    uint8_t b = (uint8_t)(8.5f * (1-t)*(1-t)*(1-t) * t * 255);
    return 0xFF000000 | ((uint32_t)r<<16) | ((uint32_t)g<<8) | b;
}

uint32_t sg_fs_fire(SGFragmentInput in, int frame, void *u) {
    (void)u;
    float y = in.uv.y;
    float t = (float)frame * 0.05f;
    float noise = sinf(in.uv.x * 20.0f + t) * 0.1f + sinf(in.uv.x * 40.0f - t * 1.3f) * 0.05f;
    float v = (1.0f - y) + noise;
    if (v < 0) v = 0;
    if (v > 1) v = 1;
    uint8_t r = (uint8_t)(v * 255);
    uint8_t g = (uint8_t)(v * v * 200);
    uint8_t b = (uint8_t)(v * v * v * 100);
    return 0xFF000000 | ((uint32_t)r<<16) | ((uint32_t)g<<8) | b;
}

uint32_t sg_fs_rainbow(SGFragmentInput in, int frame, void *u) {
    (void)u;
    float t = (float)frame * 0.02f;
    float hue = fmodf(in.uv.x * 2.0f + in.uv.y + t, 1.0f);
    if (hue < 0) hue += 1.0f;
    float h = hue * 6.0f;
    int hi = (int)h;
    float f = h - hi;
    float p = 0, q = 1.0f - f, r_ = f;
    uint8_t rr, gg, bb;
    switch (hi % 6) {
        case 0: rr=255; gg=(uint8_t)(f*255); bb=0; break;
        case 1: rr=(uint8_t)(q*255); gg=255; bb=0; break;
        case 2: rr=0; gg=255; bb=(uint8_t)(r_*255); break;
        case 3: rr=0; gg=(uint8_t)(q*255); bb=255; break;
        case 4: rr=(uint8_t)(r_*255); gg=0; bb=255; break;
        default: rr=255; gg=0; bb=(uint8_t)(q*255); break;
    }
    (void)p;
    return 0xFF000000 | ((uint32_t)rr<<16) | ((uint32_t)gg<<8) | bb;
}

typedef struct { const char *name; SGVertexShaderFn vs; SGFragmentShaderFn fs; } ShaderEntry;

static const ShaderEntry builtin_shaders[] = {
    {"passthrough", sg_vs_passthrough, NULL},
    {"solid",       sg_vs_passthrough, sg_fs_solid},
    {"gradient",    sg_vs_passthrough, sg_fs_gradient},
    {"checker",     sg_vs_passthrough, sg_fs_checker},
    {"plasma",      sg_vs_passthrough, sg_fs_plasma},
    {"radial",      sg_vs_passthrough, sg_fs_radial},
    {"mandelbrot",  sg_vs_passthrough, sg_fs_mandelbrot},
    {"fire",        sg_vs_passthrough, sg_fs_fire},
    {"rainbow",     sg_vs_passthrough, sg_fs_rainbow},
    {NULL, NULL, NULL}
};

SGVertexShaderFn sg_shader_get_vertex(const char *name) {
    for (int i = 0; builtin_shaders[i].name; i++)
        if (strcmp(builtin_shaders[i].name, name) == 0)
            return builtin_shaders[i].vs;
    return sg_vs_passthrough;
}

SGFragmentShaderFn sg_shader_get_fragment(const char *name) {
    for (int i = 0; builtin_shaders[i].name; i++)
        if (strcmp(builtin_shaders[i].name, name) == 0)
            return builtin_shaders[i].fs;
    return sg_fs_solid;
}

const char *sg_shader_list(void) {
    int total = 0;
    for (int i = 0; builtin_shaders[i].name; i++) total++;
    int buf_size = total * 32;
    char *buf = (char *)malloc(buf_size);
    buf[0] = 0;
    for (int i = 0; builtin_shaders[i].name; i++) {
        if (i > 0) strcat(buf, ", ");
        strcat(buf, builtin_shaders[i].name);
    }
    return buf;
}

void sg_shader_free_list(char *list) {
    free(list);
}
