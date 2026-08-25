#include "sg_json.h"
#include "sg_device.h"
#include "sg_math.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(sz + 1);
    size_t r = fread(buf, 1, sz, f);
    (void)r;
    buf[sz] = 0;
    fclose(f);
    return buf;
}

static uint32_t parse_color_json(const JsonValue *v) {
    if (!v) return 0xFF000000;
    if (v->type == JSON_NUMBER) return (uint32_t)v->u.num_val;
    if (v->type == JSON_ARRAY && v->u.arr.count >= 3) {
        int r = json_int(json_array_get(v, 0), 0);
        int g = json_int(json_array_get(v, 1), 0);
        int b = json_int(json_array_get(v, 2), 0);
        int a = json_int(json_array_get(v, 3), 255);
        return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    return 0xFF000000;
}

static void load_commands(JsonValue *cmds_arr, SGCommandBuffer *cb,
                           SGPipeline *pipe, SGDevice *dev, int frame) {
    (void)pipe;
    if (!cmds_arr || cmds_arr->type != JSON_ARRAY) return;

    for (int ci = 0; ci < cmds_arr->u.arr.count; ci++) {
        JsonValue *cmd = cmds_arr->u.arr.items[ci];
        if (!cmd || cmd->type != JSON_OBJECT) continue;
        const char *type = json_objectGetString(cmd, "type", "");

        if (strcmp(type, "clear") == 0) {
            sg_cmd_buffer_clear(cb, parse_color_json(json_object_get(cmd, "color")));
        }
        else if (strcmp(type, "draw_rect") == 0) {
            int x = json_objectGetInt(cmd, "x", 0);
            int y = json_objectGetInt(cmd, "y", 0);
            int w = json_objectGetInt(cmd, "w", 100);
            int h = json_objectGetInt(cmd, "h", 100);
            sg_cmd_buffer_draw_rect(cb, x, y, w, h, parse_color_json(json_object_get(cmd, "color")));
        }
        else if (strcmp(type, "draw_line") == 0) {
            JsonValue *pts = json_object_get(cmd, "points");
            if (pts && pts->type == JSON_ARRAY && pts->u.arr.count >= 2) {
                JsonValue *p0 = json_array_get(pts, 0);
                JsonValue *p1 = json_array_get(pts, 1);
                Vec2 a = vec2((float)json_int(json_array_get(p0, 0), 0),
                              (float)json_int(json_array_get(p0, 1), 0));
                Vec2 b = vec2((float)json_int(json_array_get(p1, 0), 0),
                              (float)json_int(json_array_get(p1, 1), 0));
                float lw = (float)json_objectGetFloat(cmd, "width", 1.0);
                sg_cmd_buffer_draw_line(cb, a, b, parse_color_json(json_object_get(cmd, "color")), lw);
            }
        }
        else if (strcmp(type, "draw_polygon") == 0) {
            JsonValue *pts = json_object_get(cmd, "points");
            if (pts && pts->type == JSON_ARRAY && pts->u.arr.count >= 3) {
                int count = pts->u.arr.count;
                Vec2 *points = (Vec2 *)malloc(count * sizeof(Vec2));
                for (int j = 0; j < count; j++) {
                    JsonValue *pt = json_array_get(pts, j);
                    if (pt && pt->type == JSON_ARRAY && pt->u.arr.count >= 2) {
                        points[j].x = (float)json_float(json_array_get(pt, 0), 0);
                        points[j].y = (float)json_float(json_array_get(pt, 1), 0);
                    } else {
                        points[j] = vec2(0, 0);
                    }
                }
                sg_cmd_buffer_draw_polygon(cb, points, count, parse_color_json(json_object_get(cmd, "color")));
                free(points);
            }
        }
        else if (strcmp(type, "triangles") == 0) {
            JsonValue *verts_arr = json_object_get(cmd, "vertices");
            JsonValue *inds_arr = json_object_get(cmd, "indices");
            if (!verts_arr || verts_arr->type != JSON_ARRAY) continue;
            int vcount = verts_arr->u.arr.count;
            SGVertex *verts = (SGVertex *)calloc(vcount, sizeof(SGVertex));
            for (int j = 0; j < vcount; j++) {
                JsonValue *vt = json_array_get(verts_arr, j);
                if (!vt || vt->type != JSON_OBJECT) continue;
                JsonValue *pos = json_object_get(vt, "pos");
                if (pos && pos->type == JSON_ARRAY && pos->u.arr.count >= 2) {
                    verts[j].pos.x = (float)json_float(json_array_get(pos, 0), 0);
                    verts[j].pos.y = (float)json_float(json_array_get(pos, 1), 0);
                    verts[j].pos.z = (float)json_float(json_array_get(pos, 2), 0);
                }
                JsonValue *col = json_object_get(vt, "color");
                if (col && col->type == JSON_ARRAY && col->u.arr.count >= 3) {
                    int r = json_int(json_array_get(col, 0), 255);
                    int g = json_int(json_array_get(col, 1), 255);
                    int b = json_int(json_array_get(col, 2), 255);
                    int a = json_int(json_array_get(col, 3), 255);
                    verts[j].color = make_color(r, g, b, a);
                }
                JsonValue *uv = json_object_get(vt, "uv");
                if (uv && uv->type == JSON_ARRAY && uv->u.arr.count >= 2) {
                    verts[j].uv.x = (float)json_float(json_array_get(uv, 0), 0);
                    verts[j].uv.y = (float)json_float(json_array_get(uv, 1), 0);
                }
            }
            int tcount = 0;
            SGTriangle *tris = NULL;
            if (inds_arr && inds_arr->type == JSON_ARRAY) {
                tcount = inds_arr->u.arr.count / 3;
                tris = (SGTriangle *)calloc(tcount, sizeof(SGTriangle));
                for (int j = 0; j < tcount; j++) {
                    JsonValue *tri_idx = json_array_get(inds_arr, j);
                    if (tri_idx && tri_idx->type == JSON_ARRAY && tri_idx->u.arr.count >= 3) {
                        tris[j].indices[0] = json_int(json_array_get(tri_idx, 0), 0);
                        tris[j].indices[1] = json_int(json_array_get(tri_idx, 1), 1);
                        tris[j].indices[2] = json_int(json_array_get(tri_idx, 2), 2);
                    }
                }
            } else {
                tcount = vcount / 3;
                tris = (SGTriangle *)calloc(tcount, sizeof(SGTriangle));
                for (int j = 0; j < tcount; j++) {
                    tris[j].indices[0] = j * 3;
                    tris[j].indices[1] = j * 3 + 1;
                    tris[j].indices[2] = j * 3 + 2;
                }
            }
            sg_cmd_buffer_draw_triangles(cb, verts, vcount, tris, tcount);
            free(verts);
            free(tris);
        }
        else if (strcmp(type, "shader") == 0) {
            const char *shader_name = json_objectGetString(cmd, "name", "solid");
            SGShaderUniforms uniforms;
            memset(&uniforms, 0, sizeof(uniforms));
            uniforms.width = dev->framebuffer->width;
            uniforms.height = dev->framebuffer->height;
            uniforms.frame = frame;
            uniforms.time = (float)frame / 30.0f;
            JsonValue *params = json_object_get(cmd, "params");
            if (params && params->type == JSON_OBJECT) {
                uniforms.params[0] = (float)json_objectGetFloat(params, "p0", 0);
                uniforms.params[1] = (float)json_objectGetFloat(params, "p1", 0);
                uniforms.params[2] = (float)json_objectGetFloat(params, "p2", 0);
                uniforms.params[3] = (float)json_objectGetFloat(params, "p3", 0);
            }
            JsonValue *pal = json_object_get(cmd, "palette");
            if (pal && pal->type == JSON_ARRAY) {
                for (int j = 0; j < pal->u.arr.count && j < 8; j++)
                    uniforms.palette[j] = parse_color_json(json_array_get(pal, j));
            }
            sg_cmd_buffer_shader(cb, shader_name, uniforms);
        }
        else if (strcmp(type, "text") == 0) {
            const char *txt = json_objectGetString(cmd, "text", "");
            int tx = json_objectGetInt(cmd, "x", 10);
            int ty = json_objectGetInt(cmd, "y", 10);
            int sc = json_objectGetInt(cmd, "scale", 2);
            uint32_t tc = parse_color_json(json_object_get(cmd, "color"));
            if (tc == 0) tc = 0xFFFFFFFF;
            sg_cmd_buffer_draw_text(cb, txt, tx, ty, tc, sc);
        }
    }
}

static void print_usage(void) {
    printf("SoftGPU — CPU-based software renderer\n\n");
    printf("Usage:\n");
    printf("  softgpu render <scene.json> [options]\n");
    printf("  softgpu --shaders\n");
    printf("  softgpu --help\n\n");
    printf("Options:\n");
    printf("  -o <file>          Output file (default: out.png)\n");
    printf("  --frames <n>       Number of frames to render (default: 1)\n");
    printf("  --tile-size <n>    Tile size for parallel rendering (default: 32)\n");
    printf("  --threads <n>      Number of threads (default: auto)\n");
}

int main(int argc, char **argv) {
    if (argc < 2) { print_usage(); return 0; }

    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage();
        return 0;
    }

    if (strcmp(argv[1], "--shaders") == 0) {
        printf("Available shaders: solid, gradient, checker, plasma, radial, mandelbrot, fire, rainbow\n");
        return 0;
    }

    if (strcmp(argv[1], "render") != 0) {
        fprintf(stderr, "Unknown command: %s\n", argv[1]);
        print_usage();
        return 1;
    }

    if (argc < 3) {
        fprintf(stderr, "Usage: softgpu render <scene.json> [options]\n");
        return 1;
    }

    const char *scene_path = argv[2];
    const char *out_path = "out.png";
    int frames = 1;
    int tile_size = 32;
    int threads = 0;

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
            out_path = argv[++i];
        else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
            frames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--tile-size") == 0 && i + 1 < argc)
            tile_size = atoi(argv[++i]);
        else if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc)
            threads = atoi(argv[++i]);
    }

    char *json_str = read_file(scene_path);
    if (!json_str) {
        fprintf(stderr, "Cannot read: %s\n", scene_path);
        return 1;
    }

    JsonValue *scene = json_parse(json_str);
    free(json_str);
    if (!scene) {
        fprintf(stderr, "Failed to parse scene JSON\n");
        return 1;
    }

    int width  = json_objectGetInt(scene, "width", 800);
    int height = json_objectGetInt(scene, "height", 600);
    int scene_frames = json_objectGetInt(scene, "frames", 0);
    if (scene_frames > 0 && frames == 1) frames = scene_frames;

    uint32_t clear_color = parse_color_json(json_object_get(scene, "clear_color"));
    if (clear_color == 0) clear_color = 0xFF1a1a2e;

    const char *shader_name = json_objectGetString(scene, "shader", NULL);
    JsonValue *cmds_arr = json_object_get(scene, "commands");

    SGDevice *dev = sg_device_create(width, height);
    dev->tile_size = tile_size;
    if (threads > 0) {
        sg_threadpool_destroy(dev->threadpool);
        dev->threadpool = sg_threadpool_create(threads);
    }

    SGPipeline *pipe = sg_pipeline_create();
    if (shader_name) {
        pipe->vertex_shader = sg_shader_get_vertex(shader_name);
        pipe->fragment_shader = sg_shader_get_fragment(shader_name);
        pipe->uniforms.width = width;
        pipe->uniforms.height = height;
    }
    sg_device_add_pipeline(dev, pipe);

    printf("SoftGPU: %dx%d, %d frame(s)\n", width, height, frames);

    int ext_len = (int)strlen(out_path);

    for (int f = 0; f < frames; f++) {
        sg_framebuffer_clear(dev->framebuffer, clear_color);

        SGCommandBuffer *cb = (SGCommandBuffer *)calloc(1, sizeof(SGCommandBuffer));
        sg_cmd_buffer_init(cb);

        load_commands(cmds_arr, cb, pipe, dev, f);

        sg_cmd_buffer_execute(cb, dev->framebuffer, dev->pipelines, dev->pipeline_count, f);
        free(cb);

        char filename[512];
        if (frames > 1) {
            if (strstr(out_path, "%d") || strstr(out_path, "%0") || strstr(out_path, "%04d")) {
                snprintf(filename, sizeof(filename), out_path, f);
            } else {
                const char *ext = strrchr(out_path, '.');
                int base_len = ext ? (int)(ext - out_path) : ext_len;
                snprintf(filename, sizeof(filename), "%.*s_%04d%s", base_len, out_path, f, ext ? ext : ".png");
            }
        } else {
            snprintf(filename, sizeof(filename), "%s", out_path);
        }

        sg_png_write(filename, dev->framebuffer->color, width, height);
        printf("  Frame %d/%d -> %s\n", f + 1, frames, filename);
    }

    json_free(scene);
    sg_device_destroy(dev);
    printf("Done.\n");
    return 0;
}
