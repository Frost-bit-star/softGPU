#include "sg_command.h"
#include "sg_font.h"
#include <string.h>
#include <stdlib.h>

void sg_cmd_buffer_init(SGCommandBuffer *cb) {
    cb->count = 0;
}

static SGCommand *cmd_push(SGCommandBuffer *cb) {
    if (cb->count >= SG_MAX_COMMANDS) return NULL;
    SGCommand *cmd = &cb->commands[cb->count++];
    memset(cmd, 0, sizeof(SGCommand));
    return cmd;
}

void sg_cmd_buffer_clear(SGCommandBuffer *cb, uint32_t color) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_CLEAR;
    cmd->u.clear.color = color;
}

void sg_cmd_buffer_bind_pipeline(SGCommandBuffer *cb, int index) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_BIND_PIPELINE;
    cmd->u.bind_pipeline.pipeline_index = index;
}

void sg_cmd_buffer_draw_triangles(SGCommandBuffer *cb, SGVertex *verts, int vcount,
                                   SGTriangle *tris, int tcount) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_DRAW_TRIANGLES;
    int vc = vcount < SG_MAX_VERTICES ? vcount : SG_MAX_VERTICES;
    int tc = tcount < SG_MAX_VERTICES ? tcount : SG_MAX_VERTICES;
    memcpy(cmd->u.draw_triangles.vertices, verts, vc * sizeof(SGVertex));
    cmd->u.draw_triangles.vertex_count = vc;
    memcpy(cmd->u.draw_triangles.triangles, tris, tc * sizeof(SGTriangle));
    cmd->u.draw_triangles.triangle_count = tc;
}

void sg_cmd_buffer_draw_rect(SGCommandBuffer *cb, int x, int y, int w, int h, uint32_t color) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_DRAW_RECT;
    cmd->u.draw_rect.x = x;
    cmd->u.draw_rect.y = y;
    cmd->u.draw_rect.w = w;
    cmd->u.draw_rect.h = h;
    cmd->u.draw_rect.color = color;
}

void sg_cmd_buffer_draw_line(SGCommandBuffer *cb, Vec2 p0, Vec2 p1, uint32_t color, float width) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_DRAW_LINE;
    cmd->u.draw_line.p0 = p0;
    cmd->u.draw_line.p1 = p1;
    cmd->u.draw_line.color = color;
    cmd->u.draw_line.width = width > 0 ? width : 1.0f;
}

void sg_cmd_buffer_draw_polygon(SGCommandBuffer *cb, Vec2 *points, int count, uint32_t color) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_DRAW_POLYGON;
    int c = count < 256 ? count : 256;
    memcpy(cmd->u.draw_polygon.points, points, c * sizeof(Vec2));
    cmd->u.draw_polygon.count = c;
    cmd->u.draw_polygon.color = color;
}

void sg_cmd_buffer_shader(SGCommandBuffer *cb, const char *name, SGShaderUniforms uniforms) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_SHADER;
    cmd->u.shader.shader_name = name;
    cmd->u.shader.uniforms = uniforms;
}

void sg_cmd_buffer_set_viewport(SGCommandBuffer *cb, int x, int y, int w, int h) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_SET_VIEWPORT;
    cmd->u.viewport.x = x;
    cmd->u.viewport.y = y;
    cmd->u.viewport.w = w;
    cmd->u.viewport.h = h;
}

void sg_cmd_buffer_draw_text(SGCommandBuffer *cb, const char *text, int x, int y, uint32_t color, int scale) {
    SGCommand *cmd = cmd_push(cb);
    if (!cmd) return;
    cmd->type = SG_CMD_DRAW_TEXT;
    strncpy(cmd->u.draw_text.text, text, 255);
    cmd->u.draw_text.text[255] = 0;
    cmd->u.draw_text.x = x;
    cmd->u.draw_text.y = y;
    cmd->u.draw_text.color = color;
    cmd->u.draw_text.scale = scale > 0 ? scale : 1;
}

static void bresenham_line(SGFramebuffer *fb, int x0, int y0, int x1, int y1, uint32_t color, float width) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    int hw = (int)(width * 0.5f);
    if (hw < 1) hw = 1;
    for (;;) {
        for (int oy = -hw; oy <= hw; oy++)
            for (int ox = -hw; ox <= hw; ox++) {
                int px = x0 + ox, py = y0 + oy;
                if (px >= 0 && px < fb->width && py >= 0 && py < fb->height)
                    fb->color[py * fb->width + px] = color;
            }
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void fill_polygon(SGFramebuffer *fb, Vec2 *points, int count, uint32_t color) {
    if (count < 3) return;
    int min_y = fb->height, max_y = 0;
    for (int i = 0; i < count; i++) {
        int py = (int)points[i].y;
        if (py < min_y) min_y = py;
        if (py > max_y) max_y = py;
    }
    if (min_y < 0) min_y = 0;
    if (max_y >= fb->height) max_y = fb->height - 1;

    for (int y = min_y; y <= max_y; y++) {
        int nodes[512], n = 0;
        int j = count - 1;
        for (int i = 0; i < count; i++) {
            int yi = (int)points[i].y, yj = (int)points[j].y;
            if ((yi < y && yj >= y) || (yj < y && yi >= y)) {
                float frac = (float)(y - yi) / (float)(yj - yi);
                nodes[n++] = (int)(points[i].x + frac * (points[j].x - points[i].x));
                if (n >= 510) break;
            }
            j = i;
        }
        for (int i = 0; i < n - 1; i += 2) {
            int x0 = nodes[i], x1 = nodes[i+1];
            if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
            if (x0 < 0) x0 = 0;
            if (x1 >= fb->width) x1 = fb->width - 1;
            for (int x = x0; x <= x1; x++)
                fb->color[y * fb->width + x] = color;
        }
    }
}

void sg_cmd_buffer_execute(SGCommandBuffer *cb, SGFramebuffer *fb, SGPipeline **pipelines,
                            int pipeline_count, int frame) {
    SGPipeline *pipe = NULL;

    for (int ci = 0; ci < cb->count; ci++) {
        SGCommand *cmd = &cb->commands[ci];
        switch (cmd->type) {
        case SG_CMD_CLEAR:
            sg_framebuffer_clear(fb, cmd->u.clear.color);
            break;

        case SG_CMD_BIND_PIPELINE: {
            int idx = cmd->u.bind_pipeline.pipeline_index;
            if (idx >= 0 && idx < pipeline_count)
                pipe = pipelines[idx];
            break;
        }

        case SG_CMD_DRAW_TRIANGLES: {
            if (!pipe) break;
            for (int ti = 0; ti < cmd->u.draw_triangles.triangle_count; ti++) {
                SGTriangle *tri = &cmd->u.draw_triangles.triangles[ti];
                SGVertex v0 = cmd->u.draw_triangles.vertices[tri->indices[0]];
                SGVertex v1 = cmd->u.draw_triangles.vertices[tri->indices[1]];
                SGVertex v2 = cmd->u.draw_triangles.vertices[tri->indices[2]];

                Vec4 c0 = pipe->vertex_shader(v0.pos, v0.color, v0.uv, &pipe->uniforms);
                Vec4 c1 = pipe->vertex_shader(v1.pos, v1.color, v1.uv, &pipe->uniforms);
                Vec4 c2 = pipe->vertex_shader(v2.pos, v2.color, v2.uv, &pipe->uniforms);

                if (c0.w != 0) { c0.x /= c0.w; c0.y /= c0.w; c0.z /= c0.w; }
                if (c1.w != 0) { c1.x /= c1.w; c1.y /= c1.w; c1.z /= c1.w; }
                if (c2.w != 0) { c2.x /= c2.w; c2.y /= c2.w; c2.z /= c2.w; }

                float sx0 = (c0.x * 0.5f + 0.5f) * fb->width;
                float sy0 = (1.0f - (c0.y * 0.5f + 0.5f)) * fb->height;
                float sx1 = (c1.x * 0.5f + 0.5f) * fb->width;
                float sy1 = (1.0f - (c1.y * 0.5f + 0.5f)) * fb->height;
                float sx2 = (c2.x * 0.5f + 0.5f) * fb->width;
                float sy2 = (1.0f - (c2.y * 0.5f + 0.5f)) * fb->height;

                if (pipe->wireframe) {
                    bresenham_line(fb, (int)sx0, (int)sy0, (int)sx1, (int)sy1, 0xFFFFFFFF, 1);
                    bresenham_line(fb, (int)sx1, (int)sy1, (int)sx2, (int)sy2, 0xFFFFFFFF, 1);
                    bresenham_line(fb, (int)sx2, (int)sy2, (int)sx0, (int)sy0, 0xFFFFFFFF, 1);
                    break;
                }

                int min_x = (int)sx0, max_x = (int)sx0;
                int min_y = (int)sy0, max_y = (int)sy0;
                if ((int)sx1 < min_x) min_x = (int)sx1;
                if ((int)sx1 > max_x) max_x = (int)sx1;
                if ((int)sy1 < min_y) min_y = (int)sy1;
                if ((int)sy1 > max_y) max_y = (int)sy1;
                if ((int)sx2 < min_x) min_x = (int)sx2;
                if ((int)sx2 > max_x) max_x = (int)sx2;
                if ((int)sy2 < min_y) min_y = (int)sy2;
                if ((int)sy2 > max_y) max_y = (int)sy2;

                if (min_x < 0) min_x = 0;
                if (min_y < 0) min_y = 0;
                if (max_x >= fb->width)  max_x = fb->width - 1;
                if (max_y >= fb->height) max_y = fb->height - 1;

                float area = (sx1 - sx0) * (sy2 - sy0) - (sx2 - sx0) * (sy1 - sy0);

                for (int y = min_y; y <= max_y; y++) {
                    for (int x = min_x; x <= max_x; x++) {
                        float py = y + 0.5f;
                        float w0 = (sx1 - sx0) * (py - sy0) - (sx2 - sx0) * (sy1 - sy0);
                        float w1 = (sx2 - sx1) * (py - sy1) - (sx0 - sx1) * (sy2 - sy1);
                        float w2 = (sx0 - sx2) * (py - sy2) - (sx1 - sx2) * (sy0 - sy2);

                        if (area >= 0) {
                            if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                        } else {
                            if (w0 > 0 || w1 > 0 || w2 > 0) continue;
                        }

                        float inv_area = 1.0f / fabsf(area);
                        w0 *= inv_area; w1 *= inv_area; w2 *= inv_area;

                        float z = w0 * c0.z + w1 * c1.z + w2 * c2.z;
                        int idx = y * fb->width + x;
                        if (pipe->depth_test && z > fb->depth[idx]) continue;
                        if (pipe->depth_write) fb->depth[idx] = z;

                        float u0 = w0 / (c0.w ? c0.w : 1);
                        float u1 = w1 / (c1.w ? c1.w : 1);
                        float u2 = w2 / (c2.w ? c2.w : 1);
                        float inv_w = 1.0f / (u0 + u1 + u2);
                        float u_i = (u0 * v0.uv.x + u1 * v1.uv.x + u2 * v2.uv.x) * inv_w;
                        float v_i = (u0 * v0.uv.y + u1 * v1.uv.y + u2 * v2.uv.y) * inv_w;

                        uint32_t vert_color = color_lerp(
                            color_lerp(v0.color, v1.color, w0 / (w0 + w1 + w2 + 0.0001f)),
                            v2.color, w2 / (w0 + w1 + w2 + 0.0001f));
                        (void)vert_color;

                        SGFragmentInput fi;
                        fi.color = v0.color;
                        fi.uv = vec2(clampf(u_i, 0, 1), clampf(v_i, 0, 1));
                        fi.world_pos = vec3(0, 0, 0);

                        if (pipe->fragment_shader) {
                            fb->color[idx] = pipe->fragment_shader(fi, frame, &pipe->uniforms);
                        }
                    }
                }
            }
            break;
        }

        case SG_CMD_DRAW_RECT: {
            int x0 = cmd->u.draw_rect.x, y0 = cmd->u.draw_rect.y;
            int x1 = x0 + cmd->u.draw_rect.w, y1 = y0 + cmd->u.draw_rect.h;
            if (x0 < 0) x0 = 0;
            if (y0 < 0) y0 = 0;
            if (x1 > fb->width) x1 = fb->width;
            if (y1 > fb->height) y1 = fb->height;
            uint32_t c = cmd->u.draw_rect.color;
            for (int y = y0; y < y1; y++)
                for (int x = x0; x < x1; x++)
                    fb->color[y * fb->width + x] = c;
            break;
        }

        case SG_CMD_DRAW_LINE:
            bresenham_line(fb,
                (int)cmd->u.draw_line.p0.x, (int)cmd->u.draw_line.p0.y,
                (int)cmd->u.draw_line.p1.x, (int)cmd->u.draw_line.p1.y,
                cmd->u.draw_line.color, cmd->u.draw_line.width);
            break;

        case SG_CMD_DRAW_POLYGON:
            fill_polygon(fb, cmd->u.draw_polygon.points, cmd->u.draw_polygon.count,
                         cmd->u.draw_polygon.color);
            break;

        case SG_CMD_SHADER: {
            SGFragmentShaderFn fs = sg_shader_get_fragment(cmd->u.shader.shader_name);
            if (!fs) break;
            SGShaderUniforms uniforms = cmd->u.shader.uniforms;
            for (int y = 0; y < fb->height; y++) {
                for (int x = 0; x < fb->width; x++) {
                    SGFragmentInput fi;
                    fi.uv = vec2((float)x / fb->width, (float)y / fb->height);
                    fi.color = 0;
                    fi.world_pos = vec3(0, 0, 0);
                    fb->color[y * fb->width + x] = fs(fi, frame, &uniforms);
                }
            }
            break;
        }

        case SG_CMD_SET_VIEWPORT:
            break;

        case SG_CMD_DRAW_TEXT:
            sg_draw_text(fb, cmd->u.draw_text.text, cmd->u.draw_text.x,
                         cmd->u.draw_text.y, cmd->u.draw_text.color, cmd->u.draw_text.scale);
            break;
        }
    }
}
