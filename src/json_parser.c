#include "sg_json.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>

typedef struct {
    const char *src;
    int pos;
    int len;
} JsonParser;

static void skip_whitespace(JsonParser *p) {
    while (p->pos < p->len && isspace((unsigned char)p->src[p->pos])) p->pos++;
}

static char peek(JsonParser *p) {
    skip_whitespace(p);
    return p->pos < p->len ? p->src[p->pos] : 0;
}

static char next(JsonParser *p) {
    skip_whitespace(p);
    return p->pos < p->len ? p->src[p->pos++] : 0;
}

static int expect(JsonParser *p, char c) {
    char got = next(p);
    return got == c;
}

static JsonValue *make_val(JsonType t) {
    JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
    v->type = t;
    return v;
}

static char *strndup_(const char *s, int n) {
    char *r = (char *)malloc(n + 1);
    memcpy(r, s, n);
    r[n] = 0;
    return r;
}

static JsonValue *parse_string(JsonParser *p) {
    if (!expect(p, '"')) return NULL;
    int start = p->pos;
    while (p->pos < p->len && p->src[p->pos] != '"') {
        if (p->src[p->pos] == '\\') p->pos++;
        p->pos++;
    }
    JsonValue *v = make_val(JSON_STRING);
    v->u.str_val = strndup_(p->src + start, p->pos - start);
    expect(p, '"');
    return v;
}

static JsonValue *parse_number(JsonParser *p) {
    skip_whitespace(p);
    int start = p->pos;
    if (p->pos < p->len && p->src[p->pos] == '-') p->pos++;
    while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) p->pos++;
    if (p->pos < p->len && p->src[p->pos] == '.') {
        p->pos++;
        while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) p->pos++;
    }
    if (p->pos < p->len && (p->src[p->pos] == 'e' || p->src[p->pos] == 'E')) {
        p->pos++;
        if (p->pos < p->len && (p->src[p->pos] == '+' || p->src[p->pos] == '-')) p->pos++;
        while (p->pos < p->len && isdigit((unsigned char)p->src[p->pos])) p->pos++;
    }
    JsonValue *v = make_val(JSON_NUMBER);
    v->u.num_val = strtod(p->src + start, NULL);
    return v;
}

static JsonValue *parse_value(JsonParser *p);

static JsonValue *parse_array(JsonParser *p) {
    expect(p, '[');
    JsonValue *v = make_val(JSON_ARRAY);
    int cap = 16;
    v->u.arr.items = (JsonValue **)malloc(cap * sizeof(JsonValue *));
    v->u.arr.count = 0;
    while (peek(p) != ']' && peek(p) != 0) {
        if (v->u.arr.count >= cap) {
            cap *= 2;
            v->u.arr.items = (JsonValue **)realloc(v->u.arr.items, cap * sizeof(JsonValue *));
        }
        v->u.arr.items[v->u.arr.count++] = parse_value(p);
        if (peek(p) == ',') next(p);
    }
    expect(p, ']');
    return v;
}

static JsonValue *parse_object(JsonParser *p) {
    expect(p, '{');
    JsonValue *v = make_val(JSON_OBJECT);
    int cap = 16;
    v->u.obj.pairs = (JsonPair *)malloc(cap * sizeof(JsonPair));
    v->u.obj.count = 0;
    while (peek(p) != '}' && peek(p) != 0) {
        JsonValue *key = parse_string(p);
        expect(p, ':');
        JsonValue *val = parse_value(p);
        if (v->u.obj.count >= cap) {
            cap *= 2;
            v->u.obj.pairs = (JsonPair *)realloc(v->u.obj.pairs, cap * sizeof(JsonPair));
        }
        v->u.obj.pairs[v->u.obj.count].key = key->u.str_val;
        v->u.obj.pairs[v->u.obj.count].value = val;
        free(key);
        v->u.obj.count++;
        if (peek(p) == ',') next(p);
    }
    expect(p, '}');
    return v;
}

static JsonValue *parse_value(JsonParser *p) {
    char c = peek(p);
    if (c == '"')  return parse_string(p);
    if (c == '{')  return parse_object(p);
    if (c == '[')  return parse_array(p);
    if (c == 't' || c == 'f' || c == 'n') {
        JsonValue *v;
        if (strncmp(p->src + p->pos, "true", 4) == 0) {
            v = make_val(JSON_BOOL); v->u.bool_val = 1; p->pos += 4; return v;
        }
        if (strncmp(p->src + p->pos, "false", 5) == 0) {
            v = make_val(JSON_BOOL); v->u.bool_val = 0; p->pos += 5; return v;
        }
        if (strncmp(p->src + p->pos, "null", 4) == 0) {
            v = make_val(JSON_NULL); p->pos += 4; return v;
        }
        return NULL;
    }
    if (isdigit((unsigned char)c) || c == '-')
        return parse_number(p);
    next(p);
    return NULL;
}

JsonValue *json_parse(const char *src) {
    JsonParser p = {src, 0, (int)strlen(src)};
    return parse_value(&p);
}

static void free_val(JsonValue *v) {
    if (!v) return;
    switch (v->type) {
    case JSON_STRING: free(v->u.str_val); break;
    case JSON_ARRAY:
        for (int i = 0; i < v->u.arr.count; i++) free_val(v->u.arr.items[i]);
        free(v->u.arr.items);
        break;
    case JSON_OBJECT:
        for (int i = 0; i < v->u.obj.count; i++) {
            free(v->u.obj.pairs[i].key);
            free_val(v->u.obj.pairs[i].value);
        }
        free(v->u.obj.pairs);
        break;
    default: break;
    }
    free(v);
}

void json_free(JsonValue *v) { free_val(v); }

JsonValue *json_object_get(const JsonValue *obj, const char *key) {
    if (!obj || obj->type != JSON_OBJECT) return NULL;
    for (int i = 0; i < obj->u.obj.count; i++)
        if (strcmp(obj->u.obj.pairs[i].key, key) == 0)
            return obj->u.obj.pairs[i].value;
    return NULL;
}

int json_array_count(const JsonValue *arr) {
    return (arr && arr->type == JSON_ARRAY) ? arr->u.arr.count : 0;
}

JsonValue *json_array_get(const JsonValue *arr, int i) {
    if (!arr || arr->type != JSON_ARRAY || i < 0 || i >= arr->u.arr.count) return NULL;
    return arr->u.arr.items[i];
}

double json_number(const JsonValue *v) {
    return (v && v->type == JSON_NUMBER) ? v->u.num_val : 0;
}

int json_int(const JsonValue *v, int def) {
    return (v && v->type == JSON_NUMBER) ? (int)v->u.num_val : def;
}

double json_float(const JsonValue *v, double def) {
    return (v && v->type == JSON_NUMBER) ? v->u.num_val : def;
}

int json_bool(const JsonValue *v, int def) {
    if (!v) return def;
    if (v->type == JSON_BOOL) return v->u.bool_val;
    if (v->type == JSON_NUMBER) return (int)v->u.num_val;
    return def;
}

const char *json_string(const JsonValue *v, const char *def) {
    return (v && v->type == JSON_STRING) ? v->u.str_val : def;
}

int json_objectGetInt(const JsonValue *obj, const char *key, int def) {
    return json_int(json_object_get(obj, key), def);
}

double json_objectGetFloat(const JsonValue *obj, const char *key, double def) {
    return json_float(json_object_get(obj, key), def);
}

const char *json_objectGetString(const JsonValue *obj, const char *key, const char *def) {
    return json_string(json_object_get(obj, key), def);
}
