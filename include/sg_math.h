#ifndef SG_MATH_H
#define SG_MATH_H

#include <math.h>
#include <stdint.h>

typedef struct { float x, y; }       Vec2;
typedef struct { float x, y, z; }    Vec3;
typedef struct { float x, y, z, w; } Vec4;
typedef struct { float m[4][4]; }    Mat4;

static inline Vec2 vec2(float x, float y) { return (Vec2){x, y}; }
static inline Vec3 vec3(float x, float y, float z) { return (Vec3){x, y, z}; }
static inline Vec4 vec4(float x, float y, float z, float w) { return (Vec4){x, y, z, w}; }

static inline Vec2 vec2_add(Vec2 a, Vec2 b) { return vec2(a.x+b.x, a.y+b.y); }
static inline Vec3 vec3_add(Vec3 a, Vec3 b) { return vec3(a.x+b.x, a.y+b.y, a.z+b.z); }
static inline Vec4 vec4_add(Vec4 a, Vec4 b) { return vec4(a.x+b.x, a.y+b.y, a.z+b.z, a.w+b.w); }

static inline Vec2 vec2_sub(Vec2 a, Vec2 b) { return vec2(a.x-b.x, a.y-b.y); }
static inline Vec3 vec3_sub(Vec3 a, Vec3 b) { return vec3(a.x-b.x, a.y-b.y, a.z-b.z); }

static inline Vec2 vec2_scale(Vec2 a, float s) { return vec2(a.x*s, a.y*s); }
static inline Vec3 vec3_scale(Vec3 a, float s) { return vec3(a.x*s, a.y*s, a.z*s); }
static inline Vec4 vec4_scale(Vec4 a, float s) { return vec4(a.x*s, a.y*s, a.z*s, a.w*s); }

static inline float vec2_dot(Vec2 a, Vec2 b) { return a.x*b.x + a.y*b.y; }
static inline float vec3_dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

static inline Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return vec3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x);
}

static inline float vec3_len(Vec3 v) { return sqrtf(v.x*v.x + v.y*v.y + v.z*v.z); }

static inline Vec3 vec3_normalize(Vec3 v) {
    float l = vec3_len(v);
    if (l < 1e-8f) return vec3(0, 0, 0);
    float inv = 1.0f / l;
    return vec3(v.x*inv, v.y*inv, v.z*inv);
}

static inline Vec3 vec3_lerp(Vec3 a, Vec3 b, float t) {
    return vec3(a.x + (b.x-a.x)*t, a.y + (b.y-a.y)*t, a.z + (b.z-a.z)*t);
}

static inline Vec2 vec2_lerp(Vec2 a, Vec2 b, float t) {
    return vec2(a.x + (b.x-a.x)*t, a.y + (b.y-a.y)*t);
}

static inline uint32_t color_lerp(uint32_t c0, uint32_t c1, float t) {
    float r0 = (float)((c0 >> 16) & 0xFF), r1 = (float)((c1 >> 16) & 0xFF);
    float g0 = (float)((c0 >> 8) & 0xFF),  g1 = (float)((c1 >> 8) & 0xFF);
    float b0 = (float)(c0 & 0xFF),          b1 = (float)(c1 & 0xFF);
    float a0 = (float)((c0 >> 24) & 0xFF), a1 = (float)((c1 >> 24) & 0xFF);
    uint8_t r = (uint8_t)(r0 + (r1 - r0) * t);
    uint8_t g = (uint8_t)(g0 + (g1 - g0) * t);
    uint8_t b = (uint8_t)(b0 + (b1 - b0) * t);
    uint8_t a = (uint8_t)(a0 + (a1 - a0) * t);
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

static inline uint32_t make_color(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

static inline uint32_t make_color_rgb(uint8_t r, uint8_t g, uint8_t b) {
    return make_color(r, g, b, 255);
}

static inline float clampf(float x, float lo, float hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

static inline float fabsf_(float x) { return x < 0 ? -x : x; }

static inline Mat4 mat4_identity(void) {
    Mat4 m = {{{0}}};
    m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f;
    return m;
}

static inline Vec4 mat4_mul_vec4(Mat4 m, Vec4 v) {
    return vec4(
        m.m[0][0]*v.x + m.m[0][1]*v.y + m.m[0][2]*v.z + m.m[0][3]*v.w,
        m.m[1][0]*v.x + m.m[1][1]*v.y + m.m[1][2]*v.z + m.m[1][3]*v.w,
        m.m[2][0]*v.x + m.m[2][1]*v.y + m.m[2][2]*v.z + m.m[2][3]*v.w,
        m.m[3][0]*v.x + m.m[3][1]*v.y + m.m[3][2]*v.z + m.m[3][3]*v.w
    );
}

static inline Mat4 mat4_mul(Mat4 a, Mat4 b) {
    Mat4 r = {{{0}}};
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            for (int k = 0; k < 4; k++)
                r.m[i][j] += a.m[i][k] * b.m[k][j];
    return r;
}

static inline Mat4 mat4_perspective(float fov_y, float aspect, float near, float far) {
    Mat4 m = {{{0}}};
    float tan_half = tanf(fov_y * 0.5f);
    m.m[0][0] = 1.0f / (aspect * tan_half);
    m.m[1][1] = 1.0f / tan_half;
    m.m[2][2] = -(far + near) / (far - near);
    m.m[2][3] = -(2.0f * far * near) / (far - near);
    m.m[3][2] = -1.0f;
    return m;
}

static inline Mat4 mat4_ortho(float l, float r, float b, float t, float n, float f) {
    Mat4 m = {{{0}}};
    m.m[0][0] = 2.0f / (r - l);
    m.m[1][1] = 2.0f / (t - b);
    m.m[2][2] = -2.0f / (f - n);
    m.m[0][3] = -(r + l) / (r - l);
    m.m[1][3] = -(t + b) / (t - b);
    m.m[2][3] = -(f + n) / (f - n);
    m.m[3][3] = 1.0f;
    return m;
}

static inline Mat4 mat4_look_at(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = vec3_normalize(vec3_sub(center, eye));
    Vec3 s = vec3_normalize(vec3_cross(f, up));
    Vec3 u = vec3_cross(s, f);
    Mat4 m = mat4_identity();
    m.m[0][0] = s.x;  m.m[0][1] = s.y;  m.m[0][2] = s.z;
    m.m[1][0] = u.x;  m.m[1][1] = u.y;  m.m[1][2] = u.z;
    m.m[2][0] = -f.x; m.m[2][1] = -f.y; m.m[2][2] = -f.z;
    m.m[0][3] = -vec3_dot(s, eye);
    m.m[1][3] = -vec3_dot(u, eye);
    m.m[2][3] = vec3_dot(f, eye);
    return m;
}

static inline Mat4 mat4_translate(float x, float y, float z) {
    Mat4 m = mat4_identity();
    m.m[0][3] = x; m.m[1][3] = y; m.m[2][3] = z;
    return m;
}

static inline Mat4 mat4_scale(float x, float y, float z) {
    Mat4 m = {{{0}}};
    m.m[0][0] = x; m.m[1][1] = y; m.m[2][2] = z; m.m[3][3] = 1.0f;
    return m;
}

static inline Mat4 mat4_rotate_z(float angle) {
    Mat4 m = mat4_identity();
    float c = cosf(angle), s = sinf(angle);
    m.m[0][0] = c;  m.m[0][1] = -s;
    m.m[1][0] = s;  m.m[1][1] = c;
    return m;
}

static inline Mat4 mat4_rotate_x(float angle) {
    Mat4 m = mat4_identity();
    float c = cosf(angle), s = sinf(angle);
    m.m[1][1] = c;  m.m[1][2] = -s;
    m.m[2][1] = s;  m.m[2][2] = c;
    return m;
}

static inline Mat4 mat4_rotate_y(float angle) {
    Mat4 m = mat4_identity();
    float c = cosf(angle), s = sinf(angle);
    m.m[0][0] = c;  m.m[0][2] = s;
    m.m[2][0] = -s; m.m[2][2] = c;
    return m;
}

#endif
