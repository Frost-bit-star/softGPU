#ifndef SG_COMMAND_H
#define SG_COMMAND_H

#include "sg_pipeline.h"
#include "sg_framebuffer.h"
#include "sg_math.h"

typedef enum {
    SG_CMD_CLEAR,
    SG_CMD_BIND_PIPELINE,
    SG_CMD_DRAW_TRIANGLES,
    SG_CMD_DRAW_RECT,
    SG_CMD_DRAW_LINE,
    SG_CMD_DRAW_POLYGON,
    SG_CMD_SHADER,
    SG_CMD_SET_VIEWPORT,
    SG_CMD_DRAW_TEXT
} SGCommandType;

#define SG_MAX_VERTICES 16384
#define SG_MAX_COMMANDS 4096

typedef struct {
    Vec3     pos;
    uint32_t color;
    Vec2     uv;
} SGVertex;

typedef struct {
    int indices[3];
} SGTriangle;

typedef struct {
    SGCommandType type;
    union {
        struct { uint32_t color; } clear;
        struct { int pipeline_index; } bind_pipeline;
        struct {
            SGVertex  vertices[SG_MAX_VERTICES];
            int       vertex_count;
            SGTriangle triangles[SG_MAX_VERTICES];
            int       triangle_count;
        } draw_triangles;
        struct { int x, y, w, h; uint32_t color; } draw_rect;
        struct { Vec2 p0, p1; uint32_t color; float width; } draw_line;
        struct {
            Vec2    points[256];
            int     count;
            uint32_t color;
        } draw_polygon;
        struct {
            const char *shader_name;
            SGShaderUniforms uniforms;
        } shader;
        struct { int x, y, w, h; } viewport;
        struct { char text[256]; int x, y, scale; uint32_t color; } draw_text;
    } u;
} SGCommand;

typedef struct {
    SGCommand commands[SG_MAX_COMMANDS];
    int       count;
} SGCommandBuffer;

void sg_cmd_buffer_init(SGCommandBuffer *cb);
void sg_cmd_buffer_clear(SGCommandBuffer *cb, uint32_t color);
void sg_cmd_buffer_bind_pipeline(SGCommandBuffer *cb, int index);
void sg_cmd_buffer_draw_triangles(SGCommandBuffer *cb, SGVertex *verts, int vcount, SGTriangle *tris, int tcount);
void sg_cmd_buffer_draw_rect(SGCommandBuffer *cb, int x, int y, int w, int h, uint32_t color);
void sg_cmd_buffer_draw_line(SGCommandBuffer *cb, Vec2 p0, Vec2 p1, uint32_t color, float width);
void sg_cmd_buffer_draw_polygon(SGCommandBuffer *cb, Vec2 *points, int count, uint32_t color);
void sg_cmd_buffer_shader(SGCommandBuffer *cb, const char *name, SGShaderUniforms uniforms);
void sg_cmd_buffer_set_viewport(SGCommandBuffer *cb, int x, int y, int w, int h);
void sg_cmd_buffer_draw_text(SGCommandBuffer *cb, const char *text, int x, int y, uint32_t color, int scale);
void sg_cmd_buffer_execute(SGCommandBuffer *cb, SGFramebuffer *fb, SGPipeline **pipelines, int pipeline_count, int frame);

#endif
