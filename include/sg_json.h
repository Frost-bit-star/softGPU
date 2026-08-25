#ifndef SG_JSON_H
#define SG_JSON_H

#include <stdint.h>

typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;
typedef struct JsonPair  JsonPair;

struct JsonPair {
    char      *key;
    JsonValue *value;
};

struct JsonValue {
    JsonType type;
    union {
        int        bool_val;
        double     num_val;
        char      *str_val;
        struct { JsonValue **items; int count; } arr;
        struct { JsonPair  *pairs;  int count; } obj;
    } u;
};

JsonValue *json_parse(const char *src);
void       json_free(JsonValue *v);

JsonValue *json_object_get(const JsonValue *obj, const char *key);
int        json_array_count(const JsonValue *arr);
JsonValue *json_array_get(const JsonValue *arr, int i);
double     json_number(const JsonValue *v);
int        json_int(const JsonValue *v, int def);
double     json_float(const JsonValue *v, double def);
int        json_bool(const JsonValue *v, int def);
const char *json_string(const JsonValue *v, const char *def);

int   json_objectGetInt(const JsonValue *obj, const char *key, int def);
double json_objectGetFloat(const JsonValue *obj, const char *key, double def);
const char *json_objectGetString(const JsonValue *obj, const char *key, const char *def);

#endif
