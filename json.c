/*******************************************
* SPDX-License-Identifier: MIT             *
* Copyright (C) 2019-.... Jing Leng        *
* Contact: Jing Leng <lengjingzju@163.com> *
* URL: https://github.com/lengjingzju/json *
*******************************************/
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include "jnum.h"
#include "json.h"

#if !defined(_MSC_VER)
#include <unistd.h>
#if !defined(_WIN32)
#define O_BINARY                        0
#else
#define O_BINARY                        0x8000 // MinGW-gcc
#endif
#else
#include <io.h>
#include <BaseTsd.h>     // for SSIZE_T
#ifndef ssize_t
typedef SSIZE_T ssize_t;
#endif
#define open                            _open
#define close                           _close
#define read                            _read
#define write                           _write
#pragma warning(disable: 4996)
#endif

/**************** configuration ****************/

/*
 * Algorithm to convert double to string
 * 0: ljson dtoa developed by Jing Leng, fastest and best
 * 1: sprintf of C standard library, slowest
 * 2: grisu2 dtoa developed by Google
 * 3: dragonbox dtoa developed by Raffaello Giulietti, faster than grisu2
 */
#ifndef JSON_DTOA_ALGORITHM
#define JSON_DTOA_ALGORITHM             0
#endif

#if JSON_DTOA_ALGORITHM == 1
static inline int json_dtoa(double num, char *buffer)
{
    return sprintf(buffer, "%1.16g", num);
}
#elif JSON_DTOA_ALGORITHM == 2
extern int grisu2_dtoa(double num, char *buffer);
#define json_dtoa                       grisu2_dtoa
#elif JSON_DTOA_ALGORITHM == 3
extern int dragonbox_dtoa(double num, char *buffer);
#define json_dtoa                       dragonbox_dtoa
#else
#define json_dtoa                       jnum_dtoa
#endif

/* Whether to use manual loop unfolding */
#ifndef JSON_MANUAL_LOOP_UNFOLD
#if defined(_MSC_VER)
/* MSVC's performance deteriorates after using unfolding */
#define JSON_MANUAL_LOOP_UNFOLD         0
#else
#define JSON_MANUAL_LOOP_UNFOLD         1
#endif
#endif

/* Whether to allow C-like single-line comments and multi-line comments */
#ifndef JSON_PARSE_SKIP_COMMENT
#define JSON_PARSE_SKIP_COMMENT         0
#endif

/* Whether to allow comma in last element of array or object */
#ifndef JSON_PARSE_LAST_COMMA
#define JSON_PARSE_LAST_COMMA           1
#endif

/* Whether to allow empty key */
#ifndef JSON_PARSE_EMPTY_KEY
#define JSON_PARSE_EMPTY_KEY            0
#endif

/* Whether to allow special characters such as newline in the string */
#ifndef JSON_PARSE_SPECIAL_CHAR
#define JSON_PARSE_SPECIAL_CHAR         1
#endif

/* Whether to allow single quoted string/key and unquoted key */
#ifndef JSON_PARSE_SPECIAL_QUOTES
#define JSON_PARSE_SPECIAL_QUOTES       0
#endif

/* Whether to allow HEX number */
#ifndef JSON_PARSE_HEX_NUM
#define JSON_PARSE_HEX_NUM              1
#endif

/* Whether to allow special number such as starting with '.', '+', '0' */
#ifndef JSON_PARSE_SPECIAL_NUM
#define JSON_PARSE_SPECIAL_NUM          1
#endif

/* Whether to allow special double such as nan, inf, -inf */
#ifndef JSON_PARSE_SPECIAL_DOUBLE
#define JSON_PARSE_SPECIAL_DOUBLE       1
#endif

/* Whether to allow json starting with non-array and non-object */
#ifndef JSON_PARSE_SINGLE_VALUE
#define JSON_PARSE_SINGLE_VALUE         1
#endif

/* Whether to allow characters other than spaces after finishing parsing */
#ifndef JSON_PARSE_FINISHED_CHAR
#define JSON_PARSE_FINISHED_CHAR        0
#endif

/**************** debug ****************/

/* error print */
#ifndef JSON_ERROR_PRINT_ENABLE
#define JSON_ERROR_PRINT_ENABLE         0
#endif

#if JSON_ERROR_PRINT_ENABLE
#define JsonErr(fmt, ...) do {                                      \
    printf("[JsonErr][%s:%d] ", __func__, __LINE__);                \
    printf(fmt, ##__VA_ARGS__);                                     \
} while(0)

#define JsonPareseErr(s)      do {                                  \
    if (parse_ptr->str) {                                           \
        char ptmp[32] = {0};                                        \
        strncpy(ptmp, parse_ptr->str + parse_ptr->offset, 31);      \
        JsonErr("====%s====\n%s\n", s, ptmp);                       \
    } else {                                                        \
        JsonErr("%s\n", s);                                         \
    }                                                               \
} while(0)

#else
#define JsonErr(fmt, ...)     do {} while(0)
#define JsonPareseErr(s)      do {} while(0)
#endif

/**************** gcc builtin ****************/

#if defined(__GNUC__) || defined(__clang__)
#define UNUSED_ATTR                     __attribute__((unused))
#define FALLTHROUGH_ATTR                __attribute__((fallthrough))
#define INLINE_ATTR                     __attribute__((always_inline))
#define likely(cond)                    __builtin_expect(!!(cond), 1)
#define unlikely(cond)                  __builtin_expect(!!(cond), 0)
#else
#define UNUSED_ATTR
#define FALLTHROUGH_ATTR
#define INLINE_ATTR
#define likely(cond)                    (cond)
#define unlikely(cond)                  (cond)
#endif

#if JSON_PARSE_SPECIAL_QUOTES
#define UNUSED_END_CH
#else
#define UNUSED_END_CH                   UNUSED_ATTR
#endif

/**************** definition ****************/

/* head apis */
#define json_malloc                     malloc
#define json_calloc                     calloc
#define json_realloc                    realloc
#define json_strdup                     strdup
#define json_free                       free

#define JSON_ITEM_NUM_PLUS_DEF          16
#define JSON_POOL_MEM_SIZE_DEF          8192

/* print choice size */
#define JSON_PRINT_UTF16_SUPPORT        0
#define JSON_PRINT_NUM_INIT_DEF         1024
#define JSON_PRINT_NUM_PLUS_DEF         64
#define JSON_PRINT_DEPTH_DEF            16
#define JSON_PRINT_SIZE_PLUS_DEF        8192
#define JSON_FORMAT_ITEM_SIZE_DEF       40
#define JSON_UNFORMAT_ITEM_SIZE_DEF     32

/* file parse choice size */
#define JSON_PARSE_ERROR_STR            "Z"
#define JSON_PARSE_READ_SIZE_DEF        8192
#define JSON_PARSE_NUM_DIV_DEF          8

/**************** json list ****************/

/* args of json_list_entry is different to list_entry of linux */
#define json_list_entry(ptr, type)              ((type *)(ptr))
#define json_list_entry_first(head, type)       json_list_entry((head)->next->next, type)
#define json_list_entry_last(head, type)        json_list_entry((head)->next, type)
#define json_list_entry_next(pos, member, type) json_list_entry((pos)->member.next, type)

static inline void INIT_JSON_LIST_HEAD(struct json_list *head)
{
    head->next = head;
}

static inline bool json_list_empty(struct json_list *head)
{
    return head->next == head;
}

/*static inline void json_list_add_head(struct json_list *list, struct json_list *head)
{
    if (json_list_empty(head)) {
        list->next = list;
        head->next = list;
    } else {
        list->next = head->next->next;
        head->next->next = list;
    }
}*/

static inline void json_list_add_tail(struct json_list *list, struct json_list *head)
{
    if (unlikely(json_list_empty(head))) {
        list->next = list;
        head->next = list;
    } else {
        list->next = head->next->next;
        head->next->next = list;
        head->next = list;
    }
}

static inline void json_list_replace(struct json_list *list, struct json_list *cur, struct json_list *prev, struct json_list *head)
{
    if (cur->next == cur) {
        list->next = list;
        head->next = list;
    } else {
        prev->next = list;
        list->next = cur->next;
        cur->next = cur;
        if (head->next == cur)
            head->next = list;
    }
}

static inline void json_list_del(struct json_list *list, struct json_list *prev, struct json_list *head)
{
    if (list->next == list) {
        head->next = head;
    } else {
        prev->next = list->next;
        list->next = list;
        if (head->next == list)
            head->next = prev;
    }
}

/**************** json normal apis ****************/

void json_memory_free(void *ptr)
{
    if (ptr)
        json_free(ptr);
}

static inline int _item_total_get(json_object *json)
{
    int cnt = 0;

    switch (json->ikey.type) {
    case JSON_ARRAY:
    case JSON_OBJECT:
        if (!json_list_empty(&json->value.head)) {
            struct json_list *head = &json->value.head;
            json_object *first = json_list_entry_first(head, json_object);
            json_object *item = first;

            do {
                cnt += _item_total_get(item);
                item = json_list_entry_next(item, list, json_object);
            } while (item != first);
        }
        break;
    default:
        break;
    }
    ++cnt;

    return cnt;
}

int json_item_total_get(json_object *json)
{
    if (!json)
        return 0;
    return _item_total_get(json);
}

void json_del_object(json_object *json)
{
    if (!json)
        return;

    if (json->key)
        json_free(json->key);

    switch (json->ikey.type) {
    case JSON_STRING:
        if (json->value.vstr)
            json_free(json->value.vstr);
        break;
    case JSON_BINARY:
        if (json->value.vbin)
            json_free(json->value.vbin);
        break;
    case JSON_ARRAY:
    case JSON_OBJECT:
        {
            struct json_list *head = &json->value.head;
            while (!json_list_empty(head)) {
                json_object *pitem = json_list_entry_last(head, json_object);
                json_object *item = json_list_entry_first(head, json_object);

                json_list_del(&item->list, &pitem->list, head);
                json_del_object(item);
            }
        }
        break;
    default:
        break;
    }

    json_free(json);
}

json_object *json_new_object(json_type_t type)
{
    json_object *json = NULL;

    if ((json = (json_object *)json_calloc(1, sizeof(json_object))) == NULL) {
        JsonErr("malloc failed!\n");
        return NULL;
    }

    json->ikey.type = type;
    switch (type) {
    case JSON_ARRAY:
    case JSON_OBJECT:
        INIT_JSON_LIST_HEAD(&json->value.head);
        break;
    default:
        break;
    }

    return json;
}

json_object *json_create_item(json_type_t type, void *value)
{
    json_object *json = NULL;

    if ((json = (json_object *)json_calloc(1, sizeof(json_object))) == NULL) {
        JsonErr("malloc failed!\n");
        return NULL;
    }

    json->ikey.type = type;
    switch (type) {
    case JSON_NULL:
        break;
    case JSON_BOOL:   json->value.vnum.vbool = *(bool *)value;      break;
    case JSON_INT:    json->value.vnum.vint  = *(int32_t *)value;   break;
    case JSON_HEX:    json->value.vnum.vhex  = *(uint32_t *)value;  break;
    case JSON_LINT:   json->value.vnum.vlint = *(int64_t *)value;   break;
    case JSON_LHEX:   json->value.vnum.vlhex = *(uint64_t *)value;  break;
    case JSON_DOUBLE: json->value.vnum.vdbl  = *(double *)value;    break;
    case JSON_STRING:
        if (json_set_string_value(json, (json_string_t *)value) < 0) {
            json_free(json);
            return NULL;
        }
        break;
    case JSON_BINARY:
        if (json_set_binary_value(json, (json_binary_t *)value) < 0) {
            json_free(json);
            return NULL;
        }
        break;
    case JSON_ARRAY:
    case JSON_OBJECT:
        INIT_JSON_LIST_HEAD(&json->value.head);
        break;
    default:
        break;
    }

    return json;
}

json_object *json_create_item_array(json_type_t type, void *values, int count)
{
    int i = 0;
    void *value = NULL;
    json_object *json = NULL, *node = NULL;

    if ((json = json_create_array()) == NULL) {
        JsonErr("create array failed!\n");
        return NULL;
    }

    for (i = 0; i < count; ++i) {
        switch (type) {
        case JSON_BOOL:   value = ((bool *)values) + i;         break;
        case JSON_INT:    value = ((int32_t *)values) + i;      break;
        case JSON_HEX:    value = ((uint32_t *)values) + i;     break;
        case JSON_LINT:   value = ((int64_t *)values) + i;      break;
        case JSON_LHEX:   value = ((uint64_t *)values) + i;     break;
        case JSON_DOUBLE: value = ((double *)values) + i;       break;
        case JSON_STRING: value = ((json_string_t *)values) + i;break;
        case JSON_BINARY: value = ((json_binary_t *)values) + i;break;
        default:          JsonErr("not support json type.\n");  goto err;
        }

        if ((node = json_create_item(type, value)) == NULL) {
            JsonErr("create item failed!\n");
            goto err;
        }
        json_list_add_tail(&node->list, &json->value.head);
    }

    return json;
err:
    json_del_object(json);
    return NULL;
}

json_strinfo_t json_string_info_get(const char *str, const json_strinfo_t *orig)
{
    json_strinfo_t info;
    int i = 0;

    if (orig) {
        info = *orig;
        info.escaped = 0;
        info.len = 0;
    } else {
        memset(&info, 0, sizeof(info));
    }

    if (str) {
        for (i = 0; str[i]; ++i) {
            switch (str[i]) {
            case '\"': case '\\': case '\b': case '\f': case '\n': case '\r': case '\t': case '\v':
                info.escaped = 1;
                break;
            default:
#if JSON_PRINT_UTF16_SUPPORT
                if ((unsigned char)str[i] < ' ')
                    info.escaped = 1;
#endif
                break;
            }
        }
        info.len = i;
    }

    return info;
}

static inline uint32_t _string_hash_code(const char *str, int len)
{
    int i = 0;
    uint32_t hash = 0;

    if (!len)
        return 0;

    for (i = 0; i < len; ++i)
        hash = (hash << 5) - hash + (uint8_t)str[i];
    return hash;
}

uint32_t json_string_hash_code(json_string_t *jstr)
{
    json_string_info_update(jstr);
    return _string_hash_code(jstr->str, jstr->info.len);
}

int json_string_strdup(const char *src, json_strinfo_t *isrc, char **dst, json_strinfo_t *idst)
{
    json_strinfo_t tinfo;
    if (!isrc) {
        memset(&tinfo, 0, sizeof(tinfo));
        isrc = &tinfo;
    }
    if (!isrc->len)
        *isrc = json_string_info_get(src, isrc);
    if (!idst->len)
        *idst = json_string_info_get(*dst, idst);

    if (isrc->len) {
        if (idst->len < isrc->len) {
            char *new_str = (char *)json_realloc(*dst, isrc->len + 1);
            if (new_str) {
                *dst = new_str;
            } else {
                JsonErr("malloc failed!\n");
                json_free(*dst);
                *dst = NULL;
                idst->len = 0;
                return -1;
            }
        }
        idst->escaped = isrc->escaped;
        idst->len = isrc->len;
        memcpy(*dst, src, isrc->len);
        (*dst)[idst->len] = '\0';
    } else {
        idst->escaped = 0;
        idst->len = 0;
        if (*dst) {
            json_free(*dst);
            *dst = NULL;
        }
    }

    return 0;
}

int json_set_binary_value(json_object *json, json_binary_t *jbin)
{
    if (json->ikey.type != JSON_BINARY) {
        return -1;
    }

    json_strinfo_t *isrc = &jbin->info;
    json_strinfo_t *idst = &json->istr;

    if (isrc->len) {
        if (idst->len < isrc->len) {
            char *new_str = (char *)json_realloc(json->value.vbin, isrc->len + 1);
            if (new_str) {
                json->value.vbin = new_str;
            } else {
                JsonErr("malloc failed!\n");
                json_free(json->value.vbin);
                json->value.vbin = NULL;
                idst->len = 0;
                return -1;
            }
        }
        *idst = *isrc;
        memcpy(json->value.vbin, jbin->bin, isrc->len);
        ((char *)json->value.vbin)[idst->len] = '\0';
    } else {
        idst->escaped = 0;
        idst->len = 0;
        if (json->value.vbin) {
            json_free(json->value.vbin);
            json->value.vbin = NULL;
        }
    }

    return 0;
}

int json_get_number_value(json_object *json, json_type_t type, void *value)
{
#define _get_number(json, etype, val) do {                                    \
    switch (json->ikey.type) {                                                \
    case JSON_BOOL:   *(etype *)val = (etype)json->value.vnum.vbool;   break; \
    case JSON_INT:    *(etype *)val = (etype)json->value.vnum.vint;    break; \
    case JSON_HEX:    *(etype *)val = (etype)json->value.vnum.vhex;    break; \
    case JSON_LINT:   *(etype *)val = (etype)json->value.vnum.vlint;   break; \
    case JSON_LHEX:   *(etype *)val = (etype)json->value.vnum.vlhex;   break; \
    case JSON_DOUBLE: *(etype *)val = (etype)json->value.vnum.vdbl;    break; \
    default: *(etype *)val = (etype)0; JsonErr("wrong type!\n");   return -1; \
    }                                                                         \
} while(0)

    switch (type) {
    case JSON_BOOL:   _get_number(json, bool, value);       break;
    case JSON_INT:    _get_number(json, int32_t, value);    break;
    case JSON_HEX:    _get_number(json, uint32_t, value);   break;
    case JSON_LINT:   _get_number(json, int64_t, value);    break;
    case JSON_LHEX:   _get_number(json, uint64_t, value);   break;
    case JSON_DOUBLE: _get_number(json, double, value);     break;
    default:          JsonErr("wrong type!\n");         return -1;
    }

    return json->ikey.type == type ? 0 : json->ikey.type;
}

int json_set_number_value(json_object *json, json_type_t type, void *value)
{
    int ret = 0;

    switch (json->ikey.type) {
    case JSON_BOOL:
    case JSON_INT:
    case JSON_HEX:
    case JSON_LINT:
    case JSON_LHEX:
    case JSON_DOUBLE:
        break;
    default:
        JsonErr("wrong type!\n");
        return -1;
    }

    switch (type) {
    case JSON_BOOL:   json->value.vnum.vbool = *(bool *)value;      break;
    case JSON_INT:    json->value.vnum.vint  = *(int32_t *)value;   break;
    case JSON_HEX:    json->value.vnum.vhex  = *(uint32_t *)value;  break;
    case JSON_LINT:   json->value.vnum.vlint = *(int64_t *)value;   break;
    case JSON_LHEX:   json->value.vnum.vlhex = *(uint64_t *)value;  break;
    case JSON_DOUBLE: json->value.vnum.vdbl  = *(double *)value;    break;
    default:                                                    return -1;
    }

    if (json->ikey.type != type) {
        ret = json->ikey.type;
        json->ikey.type = type;
    }

    return ret;
}

int json_get_array_size(json_object *json)
{
    int count = 0;
    if (json->ikey.type == JSON_ARRAY) {
        struct json_list *head = &json->value.head;
        if (!json_list_empty(head)) {
            json_object *first = json_list_entry_first(head, json_object);
            json_object *item = first;

            do {
                ++count;
                item = json_list_entry_next(item, list, json_object);
            } while (item != first);
        }
    }

    return count;
}

int json_get_object_size(json_object *json)
{
    int count = 0;

    if (json->ikey.type == JSON_OBJECT) {
        struct json_list *head = &json->value.head;
        if (!json_list_empty(head)) {
            json_object *first = json_list_entry_first(head, json_object);
            json_object *item = first;

            do {
                ++count;
                item = json_list_entry_next(item, list, json_object);
            } while (item != first);
        }
    }

    return count;
}

json_object *json_get_array_item(json_object *json, int seq, json_object **prev)
{
    int count = 0;

    if (json->ikey.type == JSON_ARRAY) {
        struct json_list *head = &json->value.head;
        if (!json_list_empty(head)) {
            json_object *pitem = json_list_entry_last(head, json_object);
            json_object *first = json_list_entry_first(head, json_object);
            json_object *item = first;

            if (!!prev && !!(*prev)) {
                item = json_list_entry_next(*prev, list, json_object);
                return (item != first) ? item : NULL;
            }

            do {
                if (count++ == seq) {
                    if (prev)
                        *prev = pitem;
                    return item;
                }

                pitem = item;
                item = json_list_entry_next(item, list, json_object);
            } while (item != first);
        }
    }

    return NULL;
}

json_object *json_get_object_item(json_object *json, const char *key, json_object **prev)
{
    if (json->ikey.type == JSON_OBJECT) {
        if (key && key[0]) {
            struct json_list *head = &json->value.head;
            if (!json_list_empty(head)) {
                json_object *pitem = json_list_entry_last(head, json_object);
                json_object *first = json_list_entry_first(head, json_object);
                json_object *item = first;

                if (!!prev && !!(*prev)) {
                    item = json_list_entry_next(*prev, list, json_object);
                    if (item->key && strcmp(key, item->key) == 0) {
                        return item;
                    }
                    item = first;
                }

                do {
                    if (item->key && strcmp(key, item->key) == 0) {
                        if (prev)
                            *prev = pitem;
                        return item;
                    }

                    pitem = item;
                    item = json_list_entry_next(item, list, json_object);
                } while (item != first);
            }
        } else {
            struct json_list *head = &json->value.head;
            if (!json_list_empty(head)) {
                json_object *pitem = json_list_entry_last(head, json_object);
                json_object *first = json_list_entry_first(head, json_object);
                json_object *item = first;

                if (!!prev && !!(*prev)) {
                    item = json_list_entry_next(*prev, list, json_object);
                    if (!item->ikey.len) {
                        return item;
                    }
                    item = first;
                }

                do {
                    if (!item->ikey.len) {
                        if (prev)
                            *prev = pitem;
                        return item;
                    }

                    pitem = item;
                    item = json_list_entry_next(item, list, json_object);
                } while (item != first);
            }
        }
    }

    return NULL;
}

json_object *json_search_object_item(json_items_t *items, json_string_t *jkey, uint32_t hash)
{
    int left = 0, right = 0, middle = 0, i = 0, count = 0;
    json_object *json = NULL;
    if (!hash)
        hash = json_string_hash_code(jkey);

    count = items->count;
    if (!count)
        return NULL;

    right = count - 1;
    while (left <= right) {
        middle = (left + right) >> 1;
        if (hash == items->items[middle].hash) {
            if (!items->conflicted)
                return items->items[middle].json;

            if (jkey->info.len) {
                for (i = middle; i < count; ++i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json;
                    if (jkey->info.len == json->ikey.len && memcmp(jkey->str, json->key, jkey->info.len) == 0)
                        return json;
                }
                for (i = middle - 1; i >= 0; --i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json;
                    if (jkey->info.len == json->ikey.len && memcmp(jkey->str, json->key, jkey->info.len) == 0)
                        return json;
                }
            } else {
                for (i = middle; i < count; ++i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json;
                    if (!json->ikey.len)
                        return json;
                }
                for (i = middle - 1; i >= 0; --i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json;
                    if (!json->ikey.len)
                        return json;
                }
            }
            return NULL;
        }

        if (hash > items->items[middle].hash)
            left = middle + 1;
        else
            right = middle - 1;
    }

    return NULL;
}

static int _json_hash_cmp(const void *a, const void *b)
{
    uint32_t ha = ((const json_item_t *)a)->hash;
    uint32_t hb = ((const json_item_t *)b)->hash;
    return (ha > hb) - (ha < hb);
}

static inline void json_object_items_sort(json_items_t *items)
{
    items->conflicted = 0;
    if (items->count > 1) {
        uint32_t i = 0;
        qsort(items->items, items->count, sizeof(json_item_t), _json_hash_cmp);
        for (i = 1; i < items->count; ++i) {
            if (items->items[i-1].hash == items->items[i].hash) {
                items->conflicted = 1;
                break;
            }
        }
    }
}

void json_free_items(json_items_t *items)
{
    if (items->items)
        json_free(items->items);
    items->items = NULL;
    items->conflicted = 0;
    items->total = 0;
    items->count = 0;
}

int json_get_items(json_object *json, json_items_t *items)
{
    items->count = 0;

    if (json->ikey.type == JSON_ARRAY) {
        struct json_list *head = &json->value.head;
        if (!json_list_empty(head)) {
            json_object *first = json_list_entry_first(head, json_object);
            json_object *item = first;

            do {
                if (items->count == items->total) {
                    items->total += JSON_ITEM_NUM_PLUS_DEF;
                    json_item_t *new_items = (json_item_t *)json_realloc(items->items, items->total * sizeof(json_item_t));
                    if (new_items) {
                        items->items = new_items;
                    } else {
                        JsonErr("malloc failed!\n");
                        json_free(items->items);
                        items->items = NULL;
                        goto err;
                    }
                }
                items->items[items->count++].json = item;

                item = json_list_entry_next(item, list, json_object);
            } while (item != first);
        }
        return 0;
    }

    if (json->ikey.type == JSON_OBJECT) {
        struct json_list *head = &json->value.head;
        if (!json_list_empty(head)) {
            json_object *first = json_list_entry_first(head, json_object);
            json_object *item = first;

            do {
                if (items->count == items->total) {
                    items->total += JSON_ITEM_NUM_PLUS_DEF;
                    json_item_t *new_items = (json_item_t *)json_realloc(items->items, items->total * sizeof(json_item_t));
                    if (new_items) {
                        items->items = new_items;
                    } else {
                        JsonErr("malloc failed!\n");
                        json_free(items->items);
                        items->items = NULL;
                        goto err;
                    }
                }
                items->items[items->count].hash = _string_hash_code(item->key, item->ikey.len);
                items->items[items->count++].json = item;

                item = json_list_entry_next(item, list, json_object);
            } while (item != first);
        }

        json_object_items_sort(items);
        return 0;
    }

    return -1;
err:
    json_free_items(items);
    return -1;
}

int json_add_item_to_array(json_object *array, json_object *item)
{
    if (array->ikey.type == JSON_ARRAY) {
        json_list_add_tail(&item->list, &array->value.head);
        return 0;
    }
    return -1;
}

int json_add_item_to_object(json_object *object, json_object *item)
{
    if (object->ikey.type == JSON_OBJECT) {
        json_list_add_tail(&item->list, &object->value.head);
        return 0;
    }
    return -1;
}

json_object *json_detach_item_from_array(json_object *json, int seq)
{
    json_object *item = NULL, *pitem = NULL;

    if ((item = json_get_array_item(json, seq, &pitem)) == NULL)
        return NULL;
    json_list_del(&item->list, &pitem->list, &json->value.head);

    return item;
}

json_object *json_detach_item_from_object(json_object *json, const char *key)
{
    json_object *item = NULL, *pitem = NULL;

    if ((item = json_get_object_item(json, key, &pitem)) == NULL)
        return NULL;
    json_list_del(&item->list, &pitem->list, &json->value.head);

    return item;
}

int json_del_item_from_array(json_object *json, int seq)
{
    json_object *item = NULL;

    if ((item = json_detach_item_from_array(json, seq)) == NULL)
        return -1;
    json_del_object(item);

    return 0;
}

int json_del_item_from_object(json_object *json, const char *key)
{
    json_object *item = NULL;

    if ((item = json_detach_item_from_object(json, key)) == NULL)
        return -1;
    json_del_object(item);

    return 0;
}

int json_replace_item_in_array(json_object *array, int seq, json_object *new_item)
{
    json_object *item = NULL, *pitem = NULL;

    if (array->ikey.type == JSON_ARRAY) {
        if ((item = json_get_array_item(array, seq, &pitem)) != NULL) {
            json_list_replace(&new_item->list, &item->list, &pitem->list, &array->value.head);
            json_del_object(item);
        } else {
            json_list_add_tail(&new_item->list, &array->value.head);
        }

        return 0;
    }

    return -1;
}

int json_replace_item_in_object(json_object *object, json_object *new_item)
{
    json_object *item = NULL, *pitem = NULL;

    if (object->ikey.type == JSON_OBJECT) {
        if ((item = json_get_object_item(object, new_item->key, &pitem)) != NULL) {
            json_list_replace(&new_item->list, &item->list, &pitem->list, &object->value.head);
            json_del_object(item);
        } else {
            json_list_add_tail(&new_item->list, &object->value.head);
        }

        return 0;
    }

    return -1;
}

json_object *json_deepcopy(json_object *json)
{
    json_object *new_json = NULL;
    json_string_t jstr;
    json_binary_t jbin;

    switch (json->ikey.type) {
    case JSON_NULL:   new_json = json_create_null();                        break;
    case JSON_BOOL:   new_json = json_create_bool(json->value.vnum.vbool);  break;
    case JSON_INT:    new_json = json_create_int(json->value.vnum.vint);    break;
    case JSON_HEX:    new_json = json_create_hex(json->value.vnum.vhex);    break;
    case JSON_LINT:   new_json = json_create_lint(json->value.vnum.vlint);  break;
    case JSON_LHEX:   new_json = json_create_lhex(json->value.vnum.vlhex);  break;
    case JSON_DOUBLE: new_json = json_create_double(json->value.vnum.vdbl); break;
    case JSON_STRING: jstr.str = json->value.vstr; jstr.info = json->istr;
                      new_json = json_create_string(&jstr);                 break;
    case JSON_BINARY: jbin.bin = json->value.vbin; jbin.info = json->istr;
                      new_json = json_create_binary(&jbin);                 break;
    case JSON_ARRAY:  new_json = json_create_array();                       break;
    case JSON_OBJECT: new_json = json_create_object();                      break;
    default:                                                                break;
    }

    if (new_json) {
        if (json_string_strdup(json->key, &json->ikey, &new_json->key, &new_json->ikey) < 0) {
            JsonErr("add key failed!\n");
            json_del_object(new_json);
            return NULL;
        }
        if (json->ikey.type == JSON_ARRAY || json->ikey.type == JSON_OBJECT) {
            struct json_list *head = &json->value.head;
            if (!json_list_empty(head)) {
                json_object *first = json_list_entry_first(head, json_object);
                json_object *item = first;
                json_object *node = NULL;

                do {
                    if ((node = json_deepcopy(item)) == NULL) {
                        JsonErr("copy failed!\n");
                        json_del_object(new_json);
                        return NULL;
                    }
                    json_list_add_tail(&node->list, &new_json->value.head);

                    item = json_list_entry_next(item, list, json_object);
                } while (item != first);
            }
        }
    }

    return new_json;
}

int json_copy_item_to_array(json_object *array, json_object *item)
{
    json_object *node = NULL;

    if (array->ikey.type == JSON_ARRAY) {
        if ((node = json_deepcopy(item)) == NULL) {
            JsonErr("copy failed!\n");
            return -1;
        }
        json_list_add_tail(&node->list, &array->value.head);
        return 0;
    }

    return -1;
}

int json_copy_item_to_object(json_object *object, json_object *item)
{
    json_object *node = NULL;

    if (object->ikey.type == JSON_OBJECT) {
        if ((node = json_deepcopy(item)) == NULL) {
            JsonErr("copy failed!\n");
            return -1;
        }
        json_list_add_tail(&node->list, &object->value.head);
        return 0;
    }

    return -1;
}

json_object *json_add_new_item_to_array(json_object *array, json_type_t type, void *value)
{
    json_object *item = NULL;

    if (array->ikey.type == JSON_ARRAY) {
        switch (type) {
        case JSON_NULL:
        case JSON_BOOL:
        case JSON_INT:
        case JSON_HEX:
        case JSON_LINT:
        case JSON_LHEX:
        case JSON_DOUBLE:
        case JSON_STRING:
        case JSON_BINARY:
        case JSON_ARRAY:
        case JSON_OBJECT:
            if ((item = json_create_item(type, value)) == NULL) {
                JsonErr("create item failed!\n");
                return NULL;
            }
            json_list_add_tail(&item->list, &array->value.head);
            return item;
        default:
            JsonErr("not support json type.\n");
            return NULL;
        }
    }

    return NULL;
}

json_object *json_add_new_item_to_object(json_object *object, json_type_t type, json_string_t *jkey, void *value)
{
    json_object *item = NULL;

    if (object->ikey.type == JSON_OBJECT) {
        switch (type) {
        case JSON_NULL:
        case JSON_BOOL:
        case JSON_INT:
        case JSON_HEX:
        case JSON_LINT:
        case JSON_LHEX:
        case JSON_DOUBLE:
        case JSON_STRING:
        case JSON_BINARY:
        case JSON_ARRAY:
        case JSON_OBJECT:
            if ((item = json_create_item(type, value)) == NULL) {
                JsonErr("create item failed!\n");
                return NULL;
            }
            if (json_set_key(item, jkey) < 0) {
                JsonErr("add key failed!\n");
                json_del_object(item);
                return NULL;
            }
            json_list_add_tail(&item->list, &object->value.head);
            return item;
        default:
            JsonErr("not support json type.\n");
            return NULL;
        }
    }

    return NULL;
}

/**************** json pool memory apis ****************/

static json_mem_node_t s_invalid_json_mem_node;
static json_mem_t s_invalid_json_mem;

static void _json_mem_init(json_mem_mgr_t *mgr)
{
    INIT_JSON_LIST_HEAD(&mgr->head);
    mgr->cur_node = &s_invalid_json_mem_node;
    mgr->mem_size = JSON_POOL_MEM_SIZE_DEF;
}

static void _json_mem_free(json_mem_mgr_t *mgr)
{
    struct json_list *head = &mgr->head;
    while (!json_list_empty(head)) {
        json_mem_node_t *pitem = json_list_entry_last(head, json_mem_node_t);
        json_mem_node_t *item = json_list_entry_first(head, json_mem_node_t);

        json_list_del(&item->list, &pitem->list, head);
        json_free(item->ptr);
        json_free(item);
    }
    mgr->cur_node = &s_invalid_json_mem_node;
}

static void _json_mem_refresh(json_mem_mgr_t *mgr)
{
    struct json_list *head = &mgr->head;
    if (!json_list_empty(head)) {
        json_mem_node_t *first = json_list_entry_first(head, json_mem_node_t);
        json_mem_node_t *pitem = first;
        json_mem_node_t *item = json_list_entry_next(pitem, list, json_mem_node_t);

        while (item != first) {
            json_list_del(&item->list, &pitem->list, &mgr->head);
            json_free(item->ptr);
            json_free(item);
            item = json_list_entry_next(pitem, list, json_mem_node_t);
        }
        first->cur = first->ptr;
        mgr->cur_node = first;
    }
}

static void *_json_mem_new(size_t size, json_mem_mgr_t *mgr)
{
    json_mem_node_t *node = NULL;

    if ((node = (json_mem_node_t *)json_malloc(sizeof(json_mem_node_t))) == NULL) {
        JsonErr("malloc failed!\n");
        return NULL;
    }
    node->size = size;
    if ((node->ptr = (char *)json_malloc(node->size)) == NULL) {
        JsonErr("malloc failed! %d\n", (int)node->size);
        json_free(node);
        return NULL;
    }
    node->cur = node->ptr;
    json_list_add_tail(&node->list, &mgr->head);

    return node;
}

static void *pjson_memory_alloc_block(size_t size, json_mem_mgr_t *mgr)
{
    void *p = NULL;
    if ((_json_mem_new((mgr->mem_size >= size) ? mgr->mem_size : size, mgr) == NULL)) {
        return NULL;
    }
    mgr->cur_node = (json_mem_node_t *)(mgr->head.next);
    p = mgr->cur_node->cur;
    mgr->cur_node->cur += size;
    return p;
}

static inline void *pjson_memory_alloc(size_t size, json_mem_mgr_t *mgr)
{
    if (likely((mgr->cur_node->cur - mgr->cur_node->ptr) + size <= mgr->cur_node->size)) {
        void *p = mgr->cur_node->cur;
        mgr->cur_node->cur += size;
        return p;
    }
    return pjson_memory_alloc_block(size, mgr);
}

void pjson_memory_init(json_mem_t *mem)
{
    _json_mem_init(&mem->obj_mgr);
    _json_mem_init(&mem->key_mgr);
    _json_mem_init(&mem->str_mgr);
}

void pjson_memory_free(json_mem_t *mem)
{
    _json_mem_free(&mem->obj_mgr);
    _json_mem_free(&mem->key_mgr);
    _json_mem_free(&mem->str_mgr);
}

void pjson_memory_refresh(json_mem_t *mem)
{
    _json_mem_refresh(&mem->obj_mgr);
    _json_mem_refresh(&mem->key_mgr);
    _json_mem_refresh(&mem->str_mgr);
}

unsigned int pjson_memory_statistics(json_mem_mgr_t *mgr)
{
    unsigned int size = 0;

    if (!json_list_empty(&mgr->head)) {
        struct json_list *head = &mgr->head;
        json_mem_node_t *first = json_list_entry_first(head, json_mem_node_t);
        json_mem_node_t *item = first;

        do {
            size += item->size;
            item = json_list_entry_next(item, list, json_mem_node_t);
        } while (item != first);
    }

    return size;
}

json_object *pjson_new_object(json_type_t type, json_mem_t *mem)
{
    json_object *json = NULL;

    if ((json = (json_object *)pjson_memory_alloc(sizeof(json_object), &mem->obj_mgr)) == NULL) {
        JsonErr("malloc failed!\n");
        return NULL;
    }
    memset(json, 0, sizeof(json_object));
    json->ikey.type = type;

    switch (type) {
    case JSON_ARRAY:
    case JSON_OBJECT:
        INIT_JSON_LIST_HEAD(&json->value.head);
        break;
    default:
        break;
    }

    return json;
}

json_object *pjson_create_item(json_type_t type, void *value, json_mem_t *mem)
{
    json_object *json = NULL;

    if ((json = (json_object *)pjson_memory_alloc(sizeof(json_object), &mem->obj_mgr)) == NULL) {
        JsonErr("malloc failed!\n");
        return NULL;
    }
    memset(json, 0, sizeof(json_object));
    json->ikey.type = type;

    switch (type) {
    case JSON_NULL:
        break;
    case JSON_BOOL:   json->value.vnum.vbool = *(bool *)value;      break;
    case JSON_INT:    json->value.vnum.vint  = *(int32_t *)value;   break;
    case JSON_HEX:    json->value.vnum.vhex  = *(uint32_t *)value;  break;
    case JSON_LINT:   json->value.vnum.vlint = *(int64_t *)value;   break;
    case JSON_LHEX:   json->value.vnum.vlhex = *(uint64_t *)value;  break;
    case JSON_DOUBLE: json->value.vnum.vdbl  = *(double *)value;    break;
    case JSON_STRING:
        if (pjson_set_string_value(json, (json_string_t *)value, mem) < 0)
            return NULL;
        break;
    case JSON_BINARY:
        if (pjson_set_binary_value(json, (json_binary_t *)value, mem) < 0)
            return NULL;
        break;
    case JSON_ARRAY:
    case JSON_OBJECT:
        INIT_JSON_LIST_HEAD(&json->value.head);
        break;
    default:
        break;
    }

    return json;
}

json_object *pjson_create_item_array(json_type_t item_type, void *values, int count, json_mem_t *mem)
{
    int i = 0;
    void *value = NULL;
    json_object *json = NULL, *node = NULL;

    if ((json = pjson_create_array(mem)) == NULL) {
        JsonErr("create array failed!\n");
        return NULL;
    }

    for (i = 0; i < count; ++i) {
        switch (item_type) {
        case JSON_BOOL:   value = ((bool *)values) + i;         break;
        case JSON_INT:    value = ((int32_t *)values) + i;      break;
        case JSON_HEX:    value = ((uint32_t *)values) + i;     break;
        case JSON_LINT:   value = ((int64_t *)values) + i;      break;
        case JSON_LHEX:   value = ((uint64_t *)values) + i;     break;
        case JSON_DOUBLE: value = ((double *)values) + i;       break;
        case JSON_STRING: value = ((json_string_t *)values) + i;break;
        case JSON_BINARY: value = ((json_binary_t *)values) + i;break;
        default: JsonErr("not support json type.\n");     return NULL;
        }

        if ((node = pjson_create_item(item_type, value, mem)) == NULL) {
            JsonErr("create item failed!\n");
            return NULL;
        }
        json_list_add_tail(&node->list, &json->value.head);
    }

    return json;
}

int pjson_string_strdup(const char *src, json_strinfo_t *isrc, char **dst, json_strinfo_t *idst, json_mem_mgr_t *mgr)
{
    json_strinfo_t tinfo;
    if (!isrc) {
        memset(&tinfo, 0, sizeof(tinfo));
        isrc = &tinfo;
    }
    if (!isrc->len)
        *isrc = json_string_info_get(src, isrc);
    if (!idst->len)
        *idst = json_string_info_get(*dst, idst);

    if (isrc->len) {
        if (idst->len < isrc->len) {
            if ((*dst = (char *)pjson_memory_alloc(isrc->len + 1, mgr)) == NULL) {
                JsonErr("malloc failed!\n");
                idst->len = 0;
                return -1;
            }
        }
        idst->escaped = isrc->escaped;
        idst->len = isrc->len;
        memcpy(*dst, src, isrc->len);
        (*dst)[idst->len] = '\0';
    } else {
        idst->escaped = 0;
        idst->len = 0;
        *dst = NULL;
    }

    return 0;
}

int pjson_set_binary_value(json_object *json, json_binary_t *jbin, json_mem_t *mem)
{
    if (json->ikey.type != JSON_BINARY) {
        return -1;
    }

    json_strinfo_t *isrc = &jbin->info;
    json_strinfo_t *idst = &json->istr;

    if (isrc->len) {
        if (idst->len < isrc->len) {
            if ((json->value.vbin = (char *)pjson_memory_alloc(isrc->len + 1, &mem->str_mgr)) == NULL) {
                JsonErr("malloc failed!\n");
                idst->len = 0;
                return -1;
            }
        }
        *idst = *isrc;
        memcpy(json->value.vbin, jbin->bin, isrc->len);
        ((char *)json->value.vbin)[idst->len] = '\0';
    } else {
        idst->escaped = 0;
        idst->len = 0;
        json->value.vbin = NULL;
    }

    return 0;
}

int pjson_replace_item_in_array(json_object *array, int seq, json_object *new_item)
{
    json_object *item = NULL, *pitem = NULL;

    if (array->ikey.type == JSON_ARRAY) {
        if ((item = json_get_array_item(array, seq, &pitem)) != NULL) {
            json_list_replace(&new_item->list, &item->list, &pitem->list, &array->value.head);
        } else {
            json_list_add_tail(&new_item->list, &array->value.head);
        }

        return 0;
    }

    return -1;
}

int pjson_replace_item_in_object(json_object *object, json_object *new_item)
{
    json_object *item = NULL, *pitem = NULL;

    if (object->ikey.type == JSON_OBJECT) {
        if ((item = json_get_object_item(object, new_item->key, &pitem)) != NULL) {
            json_list_replace(&new_item->list, &item->list, &pitem->list, &object->value.head);
        } else {
            json_list_add_tail(&new_item->list, &object->value.head);
        }

        return 0;
    }

    return -1;
}

json_object *pjson_deepcopy(json_object *json, json_mem_t *mem)
{
    json_object *new_json = NULL;
    json_string_t jstr;
    json_binary_t jbin;

    switch (json->ikey.type) {
    case JSON_NULL:   new_json = pjson_create_null(mem);                          break;
    case JSON_BOOL:   new_json = pjson_create_bool(json->value.vnum.vbool, mem);  break;
    case JSON_INT:    new_json = pjson_create_int(json->value.vnum.vint, mem);    break;
    case JSON_HEX:    new_json = pjson_create_hex(json->value.vnum.vhex, mem);    break;
    case JSON_LINT:   new_json = pjson_create_lint(json->value.vnum.vlint, mem);  break;
    case JSON_LHEX:   new_json = pjson_create_lhex(json->value.vnum.vlhex, mem);  break;
    case JSON_DOUBLE: new_json = pjson_create_double(json->value.vnum.vdbl, mem); break;
    case JSON_STRING: jstr.str = json->value.vstr; jstr.info = json->istr;
                      new_json = pjson_create_string(&jstr, mem);                 break;
    case JSON_BINARY: jbin.bin = json->value.vbin; jbin.info = json->istr;
                      new_json = pjson_create_binary(&jbin, mem);                 break;
    case JSON_ARRAY:  new_json = pjson_create_array(mem);                         break;
    case JSON_OBJECT: new_json = pjson_create_object(mem);                        break;
    default:                                                                      break;
    }

    if (new_json) {
        if (pjson_string_strdup(json->key, &json->ikey, &new_json->key, &new_json->ikey, &mem->key_mgr) < 0) {
            JsonErr("add key failed!\n");
            return NULL;
        }
        if (json->ikey.type == JSON_ARRAY || json->ikey.type == JSON_OBJECT) {
            struct json_list *head = &json->value.head;
            if (!json_list_empty(head)) {
                json_object *first = json_list_entry_first(head, json_object);
                json_object *item = first;
                json_object *node = NULL;

                do {
                    if ((node = pjson_deepcopy(item, mem)) == NULL) {
                        JsonErr("copy failed!\n");
                        return NULL;
                    }
                    json_list_add_tail(&node->list, &new_json->value.head);

                    item = json_list_entry_next(item, list, json_object);
                } while (item != first);
            }
        }
    }

    return new_json;
}

int pjson_copy_item_to_array(json_object *array, json_object *item, json_mem_t *mem)
{
    json_object *node = NULL;

    if (array->ikey.type == JSON_ARRAY) {
        if ((node = pjson_deepcopy(item, mem)) == NULL) {
            JsonErr("copy failed!\n");
            return -1;
        }
        json_list_add_tail(&node->list, &array->value.head);
        return 0;
    }

    return -1;
}

int pjson_copy_item_to_object(json_object *object, json_object *item, json_mem_t *mem)
{
    json_object *node = NULL;

    if (object->ikey.type == JSON_OBJECT) {
        if ((node = pjson_deepcopy(item, mem)) == NULL) {
            JsonErr("copy failed!\n");
            return -1;
        }
        json_list_add_tail(&node->list, &object->value.head);
        return 0;
    }

    return -1;
}

json_object *pjson_add_new_item_to_array(json_object *array, json_type_t type, void *value, json_mem_t *mem)
{
    json_object *item = NULL;

    if (array->ikey.type == JSON_ARRAY) {
        switch (type) {
        case JSON_NULL:
        case JSON_BOOL:
        case JSON_INT:
        case JSON_HEX:
        case JSON_LINT:
        case JSON_LHEX:
        case JSON_DOUBLE:
        case JSON_STRING:
        case JSON_BINARY:
        case JSON_ARRAY:
        case JSON_OBJECT:
            if ((item = pjson_create_item(type, value, mem)) == NULL) {
                JsonErr("create item failed!\n");
                return NULL;
            }
            json_list_add_tail(&item->list, &array->value.head);
            return item;
        default:
            JsonErr("not support json type.\n");
            return NULL;
        }
    }

    return NULL;
}

json_object *pjson_add_new_item_to_object(json_object *object, json_type_t type, json_string_t *jkey, void *value, json_mem_t *mem)
{
    json_object *item = NULL;

    if (object->ikey.type == JSON_OBJECT) {
        switch (type) {
        case JSON_NULL:
        case JSON_BOOL:
        case JSON_INT:
        case JSON_HEX:
        case JSON_LINT:
        case JSON_LHEX:
        case JSON_DOUBLE:
        case JSON_STRING:
        case JSON_BINARY:
        case JSON_ARRAY:
        case JSON_OBJECT:
            if ((item = pjson_create_item(type, value, mem)) == NULL) {
                JsonErr("create item failed!\n");
                return NULL;
            }
            if (pjson_set_key(item, jkey, mem) < 0) {
                JsonErr("add key failed!\n");
                return NULL;
            }
            json_list_add_tail(&item->list, &object->value.head);
            return item;
        default:
            JsonErr("not support json type.\n");
            return NULL;
        }
    }

    return NULL;
}

/**************** json print apis ****************/

typedef struct _json_print_t {
    int fd;
    char *ptr;
    char *cur;
    int (*realloc)(struct _json_print_t *print_ptr, size_t slen);
    size_t size;

    size_t plus_size;
    size_t item_size;
    int item_total;
    int item_count;
    bool format_flag;
} json_print_t;

#define GET_BUF_USED_SIZE(bp) ((bp)->cur - (bp)->ptr)
#define GET_BUF_FREE_SIZE(bp) ((bp)->size - ((bp)->cur - (bp)->ptr))

static inline char _is_escape_char(uint8_t val)
{
#define ESCAPE_UTF16_VAL        1
    /*
    // To get char_escape_lut
    #include <stdio.h>
    #include <stdbool.h>

    void print_char_escape_lut(bool escape_utf16)
    {
        int i = 0, ch = 0;
        printf("static const char char_escape_lut[256] = {\n");
        for (i = 0; i < 256; ++i) {
            switch (i) {
            case '\"': ch = '\"'; break;
            case '\\': ch = '\\'; break;
            case '\b': ch = 'b' ; break;
            case '\f': ch = 'f' ; break;
            case '\n': ch = 'n' ; break;
            case '\r': ch = 'r' ; break;
            case '\t': ch = 't' ; break;
            case '\v': ch = 'v' ; break;
            default: ch = i < ' ' && escape_utf16 ? 1 : 0; break;
            }
            if ((i & 0xF) == 0)
                printf("    ");
            printf("%-3d, ", ch);
            if ((i & 0xF) == 0xF)
                printf("\n");
        }
        printf("};\n");
    }

    int main(void)
    {
        printf("#if JSON_PRINT_UTF16_SUPPORT\n\n");
        print_char_escape_lut(1);
        printf("#else\n\n");
        print_char_escape_lut(0);
        printf("#endif\n\n");
        return 0;
    }
    */

    static const char char_escape_lut[256] = {
#if JSON_PRINT_UTF16_SUPPORT
        1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 98 , 116, 110, 118, 102, 114, 1  , 1  ,
        1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  , 1  ,
#else
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 98 , 116, 110, 118, 102, 114, 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
#endif
        0  , 0  , 34 , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 92 , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  ,
        0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 0
    };

    return char_escape_lut[val];
}

static json_object** _item_array_realloc(json_object **item_array, json_object **stack_array, int item_total)
{
    if (item_array == stack_array) {
        item_array = (json_object **)json_malloc(sizeof(json_object *) * item_total);
        if (likely(item_array)) {
            memcpy(item_array, stack_array, sizeof(json_object *) * JSON_ITEM_NUM_PLUS_DEF);
        } else {
            JsonErr("malloc failed!\n");
        }
    } else {
        json_object **new_array = (json_object **)json_realloc(item_array, sizeof(json_object *) * item_total);
        if (likely(new_array)) {
            item_array = new_array;
        } else {
            JsonErr("malloc failed!\n");
            json_free(item_array);
            item_array = NULL;
        }
    }

    return item_array;
}

static int _print_file_ptr_realloc(json_print_t *print_ptr, size_t slen)
{
    size_t len = GET_BUF_USED_SIZE(print_ptr);

    if (len > 0) {
        size_t total = 0;
        while (total != len) {
            ssize_t writed = write(print_ptr->fd, print_ptr->ptr + total, len - total);
            if (writed <= 0) {
                JsonErr("write failed!\n");
                return -1;
            }
            total += writed;
        }
        print_ptr->cur = print_ptr->ptr;
    }

    len = slen + 1;
    if (print_ptr->size < len) {
        while (print_ptr->size < len)
            print_ptr->size += print_ptr->plus_size;
        char *new_str = (char *)json_realloc(print_ptr->ptr, print_ptr->size);
        if (likely(new_str)) {
            print_ptr->ptr = new_str;
            print_ptr->cur = print_ptr->ptr;
        } else {
            JsonErr("malloc failed!\n");
            json_free(print_ptr->ptr);
            print_ptr->ptr = NULL;
            print_ptr->cur = print_ptr->ptr;
            return -1;
        }
    }

    return 0;
}

static int _print_str_ptr_realloc(json_print_t *print_ptr, size_t slen)
{
    size_t used = GET_BUF_USED_SIZE(print_ptr);
    size_t len = used + slen + 1;

    while (print_ptr->item_total < print_ptr->item_count) {
        print_ptr->item_total += JSON_PRINT_NUM_PLUS_DEF;
        print_ptr->size += print_ptr->plus_size >> 2;
    }
    if (print_ptr->item_total - print_ptr->item_count > print_ptr->item_count) {
        print_ptr->size += print_ptr->size;
    } else {
        print_ptr->size += (uint64_t)print_ptr->size *
            (print_ptr->item_total - print_ptr->item_count) / print_ptr->item_count;
    }

    while (print_ptr->size < len)
        print_ptr->size += print_ptr->plus_size;

    char *new_str = (char *)json_realloc(print_ptr->ptr, print_ptr->size);
    if (likely(new_str)) {
        print_ptr->ptr = new_str;
        print_ptr->cur = print_ptr->ptr + used;
    } else {
        JsonErr("malloc failed!\n");
        json_free(print_ptr->ptr);
        print_ptr->ptr = NULL;
        print_ptr->cur = print_ptr->ptr;
        return -1;
    }

    return 0;
}

#define _PRINT_PTR_REALLOC(nz) do {                 \
    if (unlikely(GET_BUF_FREE_SIZE(print_ptr) < (nz)\
        && print_ptr->realloc(print_ptr, nz) < 0))  \
        goto err;                                   \
} while(0)

#define _PRINT_PTR_STRNCAT(str, slen) do {          \
    _PRINT_PTR_REALLOC((slen + 1));                 \
    memcpy(print_ptr->cur, str, slen);              \
    print_ptr->cur += slen;                         \
} while(0)

#define _PRINT_PTR_MEMCPY(str, slen) do {           \
    memcpy(print_ptr->cur, str, slen);              \
    print_ptr->cur += slen;                         \
} while(0)

#define _PRINT_PTR_NUMBER(fname, num) do {          \
    print_ptr->cur += fname(num, print_ptr->cur);   \
} while(0)

static inline int _print_addi_format(json_print_t *print_ptr, size_t depth, size_t addi_size)
{
    _PRINT_PTR_REALLOC((depth + 2 + addi_size));
    *print_ptr->cur++ = '\n';
    memset(print_ptr->cur, '\t', depth);
    print_ptr->cur += depth;

    return 0;
err:
    return -1;
}
#define _PRINT_ADDI_FORMAT(ptr, depth) do { if (unlikely(_print_addi_format(ptr, depth, 0) < 0)) goto err; } while(0)

static int _json_print_escape_string(json_print_t *print_ptr, const char *val, json_strinfo_t *info, size_t addi_size)
{
#define _JSON_PRINT_SEGMENT()   do {  \
    size = str - bak - 1;             \
    memcpy(cur, bak, size);           \
    cur += size;                      \
    bak = str;                        \
} while(0)

    unsigned char c = '\0', ch = '\0';
    size_t len = 0, size = 0, alloced = 0;
    const unsigned char *str = NULL, *bak = NULL, *end = NULL;
    char *cur = NULL;

    len = info->len;
    str = (const unsigned char *)val;
    bak = str;
    end = str + len;

#if JSON_PRINT_UTF16_SUPPORT
    alloced = (len << 2) + (len << 1) + 3 + addi_size;
#else
    alloced = (len << 1) + 3 + addi_size;
#endif
    _PRINT_PTR_REALLOC(alloced);
    cur = print_ptr->cur;
    *cur++ = '\"';

loop:
#if JSON_MANUAL_LOOP_UNFOLD
    while (end - str >= 8) {
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
    }
#endif
    while (end > str) {
        c = *str++; ch = _is_escape_char(c); if (unlikely(ch)) goto next;
    }
    goto end;

next:
    _JSON_PRINT_SEGMENT();
#if JSON_PRINT_UTF16_SUPPORT
    if (unlikely(ch == ESCAPE_UTF16_VAL)) {
        static const char hex_char_lut[] = {
            '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
        };
        memcpy(cur, "\\u00", 4);
        cur += 4;
        *cur++ = hex_char_lut[c >> 4 & 0xf];
        *cur++ = hex_char_lut[c & 0xf];
    }
    else
#endif
    {
        *cur++ = '\\';
        *cur++ = ch;
    }
    goto loop;

end:
    ++str;
    _JSON_PRINT_SEGMENT();
    *cur++ = '\"';
    print_ptr->cur = cur;
    return 0;

err:
    JsonErr("malloc failed!\n");
    return -1;
}

static inline int _json_print_string(json_print_t *print_ptr, const char *val, json_strinfo_t *info, size_t addi_size)
{
    if (likely(!info->escaped)) {
        char *cur = NULL;
        size_t len = info->len;
        _PRINT_PTR_REALLOC(len + 3 + addi_size);
        cur = print_ptr->cur;
        *cur++ = '\"';
        memcpy(cur, val, len);
        cur += len;
        *cur++ = '\"';
        print_ptr->cur = cur;
        return 0;
    }

    return _json_print_escape_string(print_ptr, val, info, addi_size);
err:
    JsonErr("malloc failed!\n");
    return -1;
}
#define _JSON_PRINT_STRING(ptr, val, info) do { if (unlikely(_json_print_string(ptr, val, info, 0) < 0)) goto err; } while(0)

static inline int _json_print_binary(json_print_t *print_ptr, const void *val, json_strinfo_t *info, size_t addi_size)
{
    char *cur = NULL;
    size_t len = info->len;

    _PRINT_PTR_REALLOC(len + 24 + addi_size);
    cur = print_ptr->cur;
    *cur++ = '<';
    cur += jnum_itoa(len, cur);
    *cur++ = ':';
    memcpy(cur, val, len);
    cur += len;
    *cur++ = '>';
    print_ptr->cur = cur;
    return 0;

err:
    JsonErr("malloc failed!\n");
    return -1;
}
#define _JSON_PRINT_BINARY(ptr, val, info) do { if (unlikely(_json_print_binary(ptr, val, info, 0) < 0)) goto err; } while(0)

#define _PRINT_ALLOC_ADDI_SIZE      64
#define _PRINT_PTR_REALLOC_SYNC(nz)             do {                              \
    print_ptr->cur = cur;                                                         \
    print_ptr->item_count = item_count;                                           \
    if (unlikely(GET_BUF_FREE_SIZE(print_ptr) < (nz + _PRINT_ALLOC_ADDI_SIZE)     \
        && print_ptr->realloc(print_ptr, nz + _PRINT_ALLOC_ADDI_SIZE) < 0))       \
        goto err;                                                                 \
    cur = print_ptr->cur;                                                         \
    item_count = print_ptr->item_count;                                           \
} while(0)

#define _PRINT_ADDI_FORMAT_SYNC(ptr, depth)     do {                              \
    print_ptr->cur = cur;                                                         \
    print_ptr->item_count = item_count;                                           \
    if (unlikely(_print_addi_format(ptr, depth, _PRINT_ALLOC_ADDI_SIZE) < 0))     \
        goto err;                                                                 \
    cur = print_ptr->cur;                                                         \
    item_count = print_ptr->item_count;                                           \
} while(0)

#define _JSON_PRINT_STRING_SYNC(ptr, val, info) do {                              \
    print_ptr->cur = cur;                                                         \
    print_ptr->item_count = item_count;                                           \
    if (unlikely(_json_print_string(ptr, val, info, _PRINT_ALLOC_ADDI_SIZE) < 0)) \
        goto err;                                                                 \
    cur = print_ptr->cur;                                                         \
    item_count = print_ptr->item_count;                                           \
} while(0)

#define _JSON_PRINT_BINARY_SYNC(ptr, val, info) do {                              \
    print_ptr->cur = cur;                                                         \
    print_ptr->item_count = item_count;                                           \
    if (unlikely(_json_print_binary(ptr, val, info, _PRINT_ALLOC_ADDI_SIZE) < 0)) \
        goto err;                                                                 \
    cur = print_ptr->cur;                                                         \
    item_count = print_ptr->item_count;                                           \
} while(0)

static int _json_print_value_format(json_print_t *print_ptr, json_object *json)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *parent = NULL;
    struct json_list *first = NULL;
    const char *brackets[2] = {"[]", "{}"};
    char rbracket = '\0';
    char *cur = print_ptr->cur;
    int item_count = print_ptr->item_count;
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    _PRINT_PTR_REALLOC_SYNC(0);
    goto next2;

next1:
    if (parent->ikey.type == JSON_OBJECT) {
        _PRINT_ADDI_FORMAT_SYNC(print_ptr, item_depth + 1);
        if (json->ikey.len) {
            _JSON_PRINT_STRING_SYNC(print_ptr, json->key, &json->ikey);
            memcpy(cur, ":\t", 2); cur += 2;
        } else {
#if !JSON_PARSE_EMPTY_KEY
            JsonErr("key is empty!\n");
            goto err;
#else
            memcpy(cur, "\"\":\t", 4); cur += 4;
#endif
        }
    } else {
        _PRINT_PTR_REALLOC_SYNC(0);
        if (&json->list != first) {
            if (json->ikey.type == JSON_ARRAY)
                _PRINT_ADDI_FORMAT_SYNC(print_ptr, item_depth + 1);
            else
                *cur++ = ' ';
        } else {
            if (json->ikey.type == JSON_OBJECT || json->ikey.type == JSON_ARRAY)
                _PRINT_ADDI_FORMAT_SYNC(print_ptr, item_depth + 1);
        }
    }

next2:
    switch (json->ikey.type) {
    case JSON_NULL:
        memcpy(cur, "null", 4); cur += 4;
        break;
    case JSON_BOOL:
        if (json->value.vnum.vbool) {
            memcpy(cur, "true", 4); cur += 4;
        } else {
            memcpy(cur, "false", 5); cur += 5;
        }
        break;
    case JSON_INT:
        cur += jnum_itoa(json->value.vnum.vint, cur);
        break;
    case JSON_HEX:
        cur += jnum_htoa(json->value.vnum.vhex, cur);
        break;
    case JSON_LINT:
        cur += jnum_ltoa(json->value.vnum.vlint, cur);
        break;
    case JSON_LHEX:
        cur += jnum_lhtoa(json->value.vnum.vlhex, cur);
        break;
    case JSON_DOUBLE:
        cur += json_dtoa(json->value.vnum.vdbl, cur);
        break;
    case JSON_STRING:
        if (unlikely(!json->istr.len)) {
            memcpy(cur, "\"\"", 2); cur += 2;
        } else {
            _JSON_PRINT_STRING_SYNC(print_ptr, json->value.vstr, &json->istr);
        }
        break;
    case JSON_BINARY:
        _JSON_PRINT_BINARY_SYNC(print_ptr, json->value.vbin, &json->istr);
        break;
    case JSON_ARRAY:
    case JSON_OBJECT:
        if (unlikely(json_list_empty(&json->value.head))) {
            memcpy(cur, brackets[json->ikey.type - JSON_ARRAY], 2); cur += 2;
            break;
        }
        *cur++ = brackets[json->ikey.type - JSON_ARRAY][0];

        if (unlikely(item_depth >= item_total - 1)) {
            item_total += JSON_ITEM_NUM_PLUS_DEF;
            item_array = _item_array_realloc(item_array, stack_array, item_total);
            if (unlikely(!item_array))
                goto err;
        }
        item_array[++item_depth] = json;
        parent = json;
        first = parent->value.head.next->next;
        rbracket = parent->ikey.type == JSON_OBJECT ? '}' : ']';
        json = json_list_entry(first, json_object);
        goto next1;

    default:
        break;
    }
    ++item_count;

next3:
    if (likely(item_depth >= 0)) {
        if (likely(json->list.next != first)) {
            *cur++ = ',';
            json = json_list_entry_next(json, list, json_object);
            goto next1;
        } else {
            if ((parent->ikey.type == JSON_OBJECT)
                || (json->ikey.type == JSON_OBJECT || json->ikey.type == JSON_ARRAY)) {
                if (likely(item_depth > 0)) {
                    _PRINT_ADDI_FORMAT_SYNC(print_ptr, item_depth);
                } else {
                    _PRINT_PTR_REALLOC_SYNC(0);
                    *cur++ = '\n';
                }
            }

            *cur++ = rbracket;
            ++item_count;

            if (likely(item_depth > 0)) {
                json = parent;
                parent = item_array[--item_depth];
                first = parent->value.head.next->next;
                rbracket = parent->ikey.type == JSON_OBJECT ? '}' : ']';
                goto next3;
            }
        }
    }

    print_ptr->cur = cur;   // store the pointer
    print_ptr->item_count = item_count;
    if (item_array != NULL && item_array != stack_array) {
        json_free(item_array);
    }
    return 0;
err:
    if (item_array != NULL && item_array != stack_array) {
        json_free(item_array);
    }
    return -1;
}

static int _json_print_value_unformat(json_print_t *print_ptr, json_object *json)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *parent = NULL;
    struct json_list *first = NULL;
    const char *brackets[2] = {"[]", "{}"};
    char rbracket = '\0';
    char *cur = print_ptr->cur;
    int item_count = print_ptr->item_count;
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    _PRINT_PTR_REALLOC_SYNC(0);
    goto next2;

next1:
    _PRINT_PTR_REALLOC_SYNC(0);
    if (parent->ikey.type == JSON_OBJECT) {
        if (json->ikey.len) {
            _JSON_PRINT_STRING_SYNC(print_ptr, json->key, &json->ikey);
            *cur++ = ':';
        } else {
#if !JSON_PARSE_EMPTY_KEY
            JsonErr("key is empty!\n");
            goto err;
#else
            memcpy(cur, "\"\":", 3); cur += 3;
#endif
        }
    }

next2:
    switch (json->ikey.type) {
    case JSON_NULL:
        memcpy(cur, "null", 4); cur += 4;
        break;
    case JSON_BOOL:
        if (json->value.vnum.vbool) {
            memcpy(cur, "true", 4); cur += 4;
        } else {
            memcpy(cur, "false", 5); cur += 5;
        }
        break;
    case JSON_INT:
        cur += jnum_itoa(json->value.vnum.vint, cur);
        break;
    case JSON_HEX:
        cur += jnum_htoa(json->value.vnum.vhex, cur);
        break;
    case JSON_LINT:
        cur += jnum_ltoa(json->value.vnum.vlint, cur);
        break;
    case JSON_LHEX:
        cur += jnum_lhtoa(json->value.vnum.vlhex, cur);
        break;
    case JSON_DOUBLE:
        cur += json_dtoa(json->value.vnum.vdbl, cur);
        break;
    case JSON_STRING:
        if (unlikely(!json->istr.len)) {
            memcpy(cur, "\"\"", 2); cur += 2;
        } else {
            _JSON_PRINT_STRING_SYNC(print_ptr, json->value.vstr, &json->istr);
        }
        break;
    case JSON_BINARY:
        _JSON_PRINT_BINARY_SYNC(print_ptr, json->value.vbin, &json->istr);
        break;
    case JSON_ARRAY:
    case JSON_OBJECT:
        if (unlikely(json_list_empty(&json->value.head))) {
            memcpy(cur, brackets[json->ikey.type - JSON_ARRAY], 2); cur += 2;
            break;
        }
        *cur++ = brackets[json->ikey.type - JSON_ARRAY][0];

        if (unlikely(item_depth >= item_total - 1)) {
            item_total += JSON_ITEM_NUM_PLUS_DEF;
            item_array = _item_array_realloc(item_array, stack_array, item_total);
            if (unlikely(!item_array))
                goto err;
        }
        item_array[++item_depth] = json;
        parent = json;
        first = parent->value.head.next->next;
        rbracket = parent->ikey.type == JSON_OBJECT ? '}' : ']';
        json = json_list_entry(first, json_object);
        goto next1;

    default:
        break;
    }
    ++item_count;

next3:
    if (likely(item_depth >= 0)) {
        if (likely(json->list.next != first)) {
            *cur++ = ',';
            json = json_list_entry_next(json, list, json_object);
            goto next1;
        } else {
            *cur++ = rbracket;
            ++item_count;

            if (likely(item_depth > 0)) {
                json = parent;
                parent = item_array[--item_depth];
                first = parent->value.head.next->next;
                rbracket = parent->ikey.type == JSON_OBJECT ? '}' : ']';
                _PRINT_PTR_REALLOC_SYNC(0);
                goto next3;
            }
        }
    }

    print_ptr->cur = cur;   // store the pointer
    print_ptr->item_count = item_count;
    if (item_array != NULL && item_array != stack_array) {
        json_free(item_array);
    }
    return 0;
err:
    if (item_array != NULL && item_array != stack_array) {
        json_free(item_array);
    }
    return -1;
}

static int _print_val_release(json_print_t *print_ptr, bool free_all_flag, size_t *length, json_print_ptr_t *ptr)
{
#define _clear_free_ptr(ptr)    do { if (ptr) json_free(ptr); ptr = NULL; } while(0)
#define _clear_close_fd(fd)     do { if (fd >= 0) close(fd); fd = -1; } while(0)
    int ret = 0;
    size_t used = GET_BUF_USED_SIZE(print_ptr);

    if (print_ptr->fd >= 0) {
        if (!free_all_flag && used > 0) {
            size_t total = 0;
            while (total != used) {
                ssize_t writed = write(print_ptr->fd, print_ptr->ptr + total, used - total);
                if (writed <= 0) {
                    JsonErr("write failed!\n");
                    ret = -1;
                    break;
                }
                total += writed;
            }
        }
        _clear_close_fd(print_ptr->fd);
        if (ptr) {
            ptr->size = print_ptr->size;
            ptr->p = print_ptr->ptr;
        } else {
            _clear_free_ptr(print_ptr->ptr);
        }
    } else {
        if (free_all_flag) {
            _clear_free_ptr(print_ptr->ptr);
        } else {
            if (length)
                *length = print_ptr->cur - print_ptr->ptr;
            *print_ptr->cur = '\0';

            if (ptr) {
                ptr->size = print_ptr->size;
                ptr->p = print_ptr->ptr;
            } else {
                /* Reduce size, never fail */
                char *new_ptr = (char *)json_realloc(print_ptr->ptr, used + 1);
                if (likely(new_ptr))
                    print_ptr->ptr = new_ptr;
            }
        }
    }

    return ret;
}

static int _print_val_init(json_print_t *print_ptr, json_print_choice_t *choice)
{
    print_ptr->format_flag = choice->format_flag;
    print_ptr->plus_size = choice->plus_size ? choice->plus_size : JSON_PRINT_SIZE_PLUS_DEF;

    print_ptr->fd = -1;
    if (choice->path) {
        print_ptr->realloc = _print_file_ptr_realloc;
        if ((print_ptr->fd = open(choice->path, O_CREAT|O_TRUNC|O_WRONLY|O_BINARY, 0666)) < 0) {
            JsonErr("open(%s) failed!\n", choice->path);
            goto err;
        }
        print_ptr->size = print_ptr->plus_size;
    } else {
        size_t item_size = 0;
        size_t total_size = 0;

        print_ptr->realloc = _print_str_ptr_realloc;
        item_size = (choice->format_flag) ? JSON_FORMAT_ITEM_SIZE_DEF : JSON_UNFORMAT_ITEM_SIZE_DEF;
        if (choice->item_size > item_size)
            item_size = choice->item_size;

        total_size = print_ptr->item_total * item_size;
        if (total_size < JSON_PRINT_SIZE_PLUS_DEF)
            total_size = JSON_PRINT_SIZE_PLUS_DEF;
        print_ptr->size = total_size;
    }

    if (choice->ptr && choice->ptr->p) {
        print_ptr->size = choice->ptr->size;
        print_ptr->ptr = choice->ptr->p;
        choice->ptr->p = NULL;
    } else {
        if ((print_ptr->ptr = (char *)json_malloc(print_ptr->size)) == NULL) {
            JsonErr("malloc failed!\n");
            goto err;
        }
    }
    print_ptr->cur = print_ptr->ptr;

    return 0;
err:
    _print_val_release(print_ptr, true, NULL, NULL);
    return -1;
}

char *json_print_common(json_object *json, json_print_choice_t *choice)
{
    json_print_t print_val = {0};

    if (!json)
        return NULL;

    print_val.item_total = choice->item_total ? choice->item_total : JSON_PRINT_NUM_INIT_DEF;
    if (_print_val_init(&print_val, choice) < 0)
        return NULL;

    if (choice->format_flag) {
        if (_json_print_value_format(&print_val, json) < 0) {
            JsonErr("print failed!\n");
            goto err;
        }
    } else {
        if (_json_print_value_unformat(&print_val, json) < 0) {
            JsonErr("print failed!\n");
            goto err;
        }
    }
    if (_print_val_release(&print_val, false, &choice->str_len, choice->ptr) < 0)
        goto err;

    return choice->path ? (char *)"ok" : print_val.ptr;
err:
    _print_val_release(&print_val, true, NULL, NULL);
    return NULL;
}

#if JSON_SAX_APIS_SUPPORT
typedef struct {
    json_type_t type;
    int num;
} json_sax_print_depth_t;

typedef struct {
    int total;
    int count;
    json_sax_print_depth_t *array;

    json_print_t print_val;
    json_type_t last_type;
    bool error_flag;
} json_sax_print_t;

int json_sax_print_value(json_sax_print_hd handle, json_type_t type, json_string_t *jkey, const void *value)
{
    json_sax_print_t *print_handle = (json_sax_print_t *)handle;
    json_print_t *print_ptr = &print_handle->print_val;
    json_string_t *jstr = NULL;
    json_binary_t *jbin = NULL;
    const char *lbrackets[2] = {"[", "{"};
    const char *rbrackets[2] = {"]", "}"};
    int cur_pos = print_handle->count - 1;

    if (unlikely(print_handle->error_flag)) {
        return -1;
    }

    if (likely(print_handle->count > 0
        && !((type == JSON_ARRAY || type == JSON_OBJECT) && (*(json_sax_cmd_t*)value) == JSON_SAX_FINISH))) {
        // add ","
        if (print_handle->array[cur_pos].num > 0)
            _PRINT_PTR_STRNCAT(",", 1);

        // add key
        if (print_handle->array[cur_pos].type == JSON_OBJECT) {
            if (print_ptr->format_flag) {
                if (unlikely(!jkey || !jkey->str || !jkey->str[0])) {
#if !JSON_PARSE_EMPTY_KEY
                    JsonErr("key is empty!\n");
                    goto err;
#else
                    _PRINT_ADDI_FORMAT(print_ptr, print_handle->count);
                    _PRINT_PTR_STRNCAT("\"\":\t", 4);
#endif
                } else {
                    _PRINT_ADDI_FORMAT(print_ptr, print_handle->count);
                    json_string_info_update(jkey);
                    _JSON_PRINT_STRING(print_ptr, jkey->str, &jkey->info);
                    _PRINT_PTR_STRNCAT(":\t", 2);
                }
            } else {
                if (unlikely(!jkey || !jkey->str || !jkey->str[0])) {
#if !JSON_PARSE_EMPTY_KEY
                    JsonErr("key is empty!\n");
                    goto err;
#else
                    _PRINT_PTR_STRNCAT("\"\":", 3);
#endif
                } else {
                    json_string_info_update(jkey);
                    _JSON_PRINT_STRING(print_ptr, jkey->str, &jkey->info);
                    _PRINT_PTR_STRNCAT(":", 1);
                }
            }
        } else {
            if (print_ptr->format_flag) {
                if (type == JSON_ARRAY) {
                    _PRINT_ADDI_FORMAT(print_ptr, print_handle->count);
                } else {
                    if (print_handle->array[cur_pos].num > 0) {
                        _PRINT_PTR_STRNCAT(" ", 1);
                    } else {
                        if (type == JSON_OBJECT)
                            _PRINT_ADDI_FORMAT(print_ptr, print_handle->count);
                    }
                }
            }
        }
    }

    // add value
    _PRINT_PTR_REALLOC(64);
    switch (type) {
    case JSON_NULL:
        _PRINT_PTR_MEMCPY("null", 4);
        break;
    case JSON_BOOL:
        if ((*(bool*)value)) {
            _PRINT_PTR_MEMCPY("true", 4);
        } else {
            _PRINT_PTR_MEMCPY("false", 5);
        }
        break;

    case JSON_INT:
        _PRINT_PTR_NUMBER(jnum_itoa, *(int32_t*)value);
        break;
    case JSON_HEX:
        _PRINT_PTR_NUMBER(jnum_htoa, *(uint32_t*)value);
        break;
    case JSON_LINT:
        _PRINT_PTR_NUMBER(jnum_ltoa, *(int64_t*)value);
        break;
    case JSON_LHEX:
        _PRINT_PTR_NUMBER(jnum_lhtoa, *(uint64_t*)value);
        break;
    case JSON_DOUBLE:
        _PRINT_PTR_NUMBER(json_dtoa, *(double*)value);
        break;
    case JSON_STRING:
        jstr = (json_string_t*)value;
        if (unlikely(!jstr || !jstr->str || !jstr->str[0])) {
            _PRINT_PTR_MEMCPY("\"\"", 2);
        } else {
            json_string_info_update(jstr);
            _JSON_PRINT_STRING(print_ptr, jstr->str, &jstr->info);
        }
        break;
    case JSON_BINARY:
        jbin = (json_binary_t*)value;
        _JSON_PRINT_BINARY(print_ptr, jbin->bin, &jbin->info);
        break;

    case JSON_ARRAY:
    case JSON_OBJECT:
        switch ((*(json_sax_cmd_t*)value)) {
        case JSON_SAX_START:
            if (unlikely(print_handle->count == print_handle->total)) {
                print_handle->total += JSON_PRINT_DEPTH_DEF;
                json_sax_print_depth_t *new_array = (json_sax_print_depth_t *)json_realloc(
                    print_handle->array, print_handle->total * sizeof(json_sax_print_depth_t));
                if (new_array) {
                    print_handle->array = new_array;
                } else {
                    JsonErr("malloc failed!\n");
                    json_free(print_handle->array);
                    print_handle->array = NULL;
                    goto err;
                }
            }

            _PRINT_PTR_STRNCAT(lbrackets[type - JSON_ARRAY], 1);
            if (print_handle->count > 0)
                ++print_handle->array[cur_pos].num;
            print_handle->array[print_handle->count].type = type;
            print_handle->array[print_handle->count].num = 0;
            ++print_handle->count;
            break;

        case JSON_SAX_FINISH:
            if (unlikely(print_handle->count == 0 || print_handle->array[cur_pos].type != type)) {
                JsonErr("unexpected array or object finish!\n");
                goto err;
            }
            if (print_ptr->format_flag) {
                if (print_handle->count > 1) {
                    if (print_handle->array[print_handle->count-1].num > 0) {
                        if (type == JSON_OBJECT) {
                            _PRINT_ADDI_FORMAT(print_ptr, cur_pos);
                        } else {
                            if (print_handle->last_type == JSON_OBJECT || print_handle->last_type == JSON_ARRAY)
                                _PRINT_ADDI_FORMAT(print_ptr, cur_pos);
                        }
                    }
                } else {
                    _PRINT_PTR_STRNCAT("\n", 1);
                }
            }

            _PRINT_PTR_STRNCAT(rbrackets[type - JSON_ARRAY], 1);
            --print_handle->count;
            print_handle->last_type = type;
            return 0;

        default:
            goto err;
        }
        break;

    default:
        goto err;
    }

    print_handle->last_type = type;
    if (cur_pos >= 0)
        ++print_handle->array[cur_pos].num;
    ++print_ptr->item_count;

    return 0;
err:
    print_handle->error_flag = true;
    return -1;
}

json_sax_print_hd json_sax_print_start(json_print_choice_t *choice)
{
    json_sax_print_t *print_handle = NULL;

    if ((print_handle = (json_sax_print_t *)json_calloc(1, sizeof(json_sax_print_t))) == NULL) {
        JsonErr("malloc failed!\n");
        return NULL;
    }
    print_handle->print_val.item_total = choice->item_total ? choice->item_total : JSON_PRINT_NUM_INIT_DEF;
    if (_print_val_init(&print_handle->print_val, choice) < 0) {
        json_free(print_handle);
        return NULL;
    }

    print_handle->total = JSON_PRINT_DEPTH_DEF;
    if ((print_handle->array = (json_sax_print_depth_t *)json_malloc(print_handle->total * sizeof(json_sax_print_depth_t))) == NULL) {
        _print_val_release(&print_handle->print_val, true, NULL, NULL);
        json_free(print_handle);
        JsonErr("malloc failed!\n");
        return NULL;
    }

    return print_handle;
}

char *json_sax_print_finish(json_sax_print_hd handle, size_t *length, json_print_ptr_t *ptr)
{
    char *ret = NULL;

    json_sax_print_t *print_handle = (json_sax_print_t *)handle;
    if (!print_handle)
        return NULL;
    if (print_handle->array)
        json_free(print_handle->array);
    if (print_handle->error_flag) {
        _print_val_release(&print_handle->print_val, true, NULL, NULL);
        json_free(print_handle);
        return NULL;
    }

    bool is_file = (print_handle->print_val.fd >= 0);
    if (_print_val_release(&print_handle->print_val, false, length, ptr) < 0) {
        json_free(print_handle);
        return NULL;
    }
    ret = is_file ? (char *)"ok" : print_handle->print_val.ptr;
    json_free(print_handle);

    return ret;
}
#endif

typedef struct _json_parse_t {
    int fd;
    size_t size;
    size_t offset;
    size_t readed;
    size_t read_size;
    bool reuse_flag;

    char *str;
    json_mem_t *mem;
    json_mem_mgr_t *bin_mgr;

    void (*skip_blank)(struct _json_parse_t *parse_ptr);
    int (*parse_string)(struct _json_parse_t *parse_ptr, int poffset,
        char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr);
    int (*parse_value)(struct _json_parse_t *parse_ptr, json_object **root);

#if JSON_SAX_APIS_SUPPORT
    json_sax_parser_t parser;
    json_sax_cb_t cb;
    json_sax_ret_t ret;
#endif
} json_parse_t;

#define IS_BLANK(c)     ((c) && (c) <= ' ')
#define IS_DIGIT(c)     ((c) >= '0' && (c) <= '9')
#define X10_DIGIT(v)    (((v) << 3) + ((v) << 1))   // v * 10

static inline bool _is_special_char(uint8_t val)
{
    /*
    // To get char_type_lut
    #include <stdio.h>
    #include <stdbool.h>

    void print_char_type_lut(char special_quotes, char special_char)
    {
        int i = 0, flag = 0;
        printf("static const char char_type_lut[256] = {\n");
        for (i = 0; i < 256; ++i) {
            switch (i) {
            case '\0': case '\\': case '\"':
                flag = 1;
                break;
            case '\'': case ':' :
                flag = special_quotes;
                break;
            case '\b': case '\f': case '\n': case '\r': case '\t': case '\v':
                flag = !special_char;
                break;
            default  :
                flag = 0;
                break;
            }
            if ((i & 0xF) == 0)
                printf("    ");
            printf("%d, ", flag);
            if ((i & 0xF) == 0xF)
                printf("\n");
        }
        printf("};\n");
    }

    int main(void)
    {
        printf("#if JSON_PARSE_SPECIAL_QUOTES\n\n");
        printf("#if JSON_PARSE_SPECIAL_CHAR\n\n");
        print_char_type_lut(true, true);
        printf("\n#else\n\n");
        print_char_type_lut(true, false);
        printf("#endif\n\n");
        printf("#else\n\n");
        printf("#if JSON_PARSE_SPECIAL_CHAR\n\n");
        print_char_type_lut(false, true);
        printf("\n#else\n\n");
        print_char_type_lut(false, false);
        printf("#endif\n\n");
        printf("#endif\n\n");

        return 0;
    }
    */

    static const char char_type_lut[256] = {
#if JSON_PARSE_SPECIAL_CHAR
        1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
#else
        1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0,
#endif
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
#if JSON_PARSE_SPECIAL_QUOTES
        0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
#else
        0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
#endif
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    return char_type_lut[val];
}

static inline void *_parse_alloc(json_parse_t *parse_ptr, size_t size, json_mem_mgr_t *mgr)
{
    if (parse_ptr->mem == &s_invalid_json_mem)
        return json_malloc(size);
    return pjson_memory_alloc(size, mgr);
}

static int _get_file_parse_ptr(json_parse_t *parse_ptr, int read_offset, size_t read_size, char **sstr)
{
    size_t offset = 0;
    ssize_t size = 0, rsize = 0;

    offset = parse_ptr->offset + read_offset;
    size = (ssize_t)(parse_ptr->readed - offset);

    if (likely(offset + read_size <= parse_ptr->readed)) {
        *sstr = parse_ptr->str + offset;
    } else if (parse_ptr->read_size == 0) {
        if (unlikely(!parse_ptr->str)) {
            *sstr = JSON_PARSE_ERROR_STR; /* Reduce the judgment pointer is NULL. */
            size = 0;
        } else if (size >= 0) {
            *sstr = parse_ptr->str + offset;
        } else {
            *sstr = JSON_PARSE_ERROR_STR; /* Reduce the judgment pointer is NULL. */
            size = 0;
        }
    } else {
        size = (ssize_t)(parse_ptr->readed - parse_ptr->offset);
        if (size && parse_ptr->offset)
            memmove(parse_ptr->str, parse_ptr->str + parse_ptr->offset, size);
        parse_ptr->offset = 0;
        parse_ptr->readed = size;

        if (read_size > parse_ptr->size) {
            while (read_size > parse_ptr->size)
                parse_ptr->size += parse_ptr->read_size;

            char *new_str = (char *)json_realloc(parse_ptr->str, parse_ptr->size + 1);
            if (new_str) {
                parse_ptr->str = new_str;
            } else {
                JsonErr("malloc failed!\n");
                json_free(parse_ptr->str);
                parse_ptr->str = NULL;
                parse_ptr->read_size = 0; /* EOF/poisoned: never refill again */
                parse_ptr->readed = 0;
                parse_ptr->offset = 0;
                *sstr = JSON_PARSE_ERROR_STR; /* Reduce the judgment pointer is NULL. */
                return 0;
            }
        }

        size = (ssize_t)(parse_ptr->size - parse_ptr->readed);
        if ((rsize = read(parse_ptr->fd, parse_ptr->str + parse_ptr->readed, size)) != size)
            parse_ptr->read_size = 0; /* finish readding file */
        parse_ptr->readed += rsize < 0 ? 0 : rsize;
        parse_ptr->str[parse_ptr->readed] = '\0';

        *sstr = parse_ptr->str + read_offset;
        size = (ssize_t)(parse_ptr->readed - read_offset);
    }

    return (int)size;
}

static inline int _get_str_parse_ptr(json_parse_t *parse_ptr, int read_offset, size_t read_size UNUSED_ATTR, char **sstr)
{
    size_t offset = parse_ptr->offset + read_offset;
    *sstr = parse_ptr->str + offset;
    return (int)(parse_ptr->size - offset);
}

static inline int _get_parse_ptr(json_parse_t *parse_ptr, int read_offset, size_t read_size, char **sstr)
{
    if (parse_ptr->fd >= 0)
        return _get_file_parse_ptr(parse_ptr, read_offset, read_size, sstr);
    return _get_str_parse_ptr(parse_ptr, read_offset, read_size, sstr);
}
#define _UPDATE_PARSE_OFFSET(add_offset)    parse_ptr->offset += add_offset

static inline json_type_t _json_parse_number(const char **sstr, json_number_t *vnum)
{
    const char *s = *sstr;

#if !JSON_PARSE_HEX_NUM
    if (unlikely(*s == '0' && (*(s+1) == 'x' || *(s+1) == 'X'))) {
        JsonErr("HEX can't be parsed in standard json!\n");
        return JSON_NULL;
    }
#endif

    json_type_t type;
    *sstr += jnum_parse_num(s, (jnum_type_t *)&type, (jnum_value_t *)(vnum));
    return type;
}

static inline uint32_t _parse_hex4(const unsigned char *str, uint32_t err_code)
{
    int i = 0;
    uint32_t val = 0;

    for (i = 0; i < 4; ++i) {
        switch (str[i]) {
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            val = (val << 4) + (str[i] - '0');
            break;
        case 'a': case 'b': case 'c': case 'd': case 'e': case 'f':
            val = (val << 4) + 10 + (str[i] - 'a');
            break;
        case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
            val = (val << 4) + 10 + (str[i] - 'A');
            break;
        default:
            return err_code;
        }
    }

    return val;
}

static int utf16_literal_to_utf8(const unsigned char *start_str, const unsigned char *finish_str, unsigned char **pptr)
{ /* copy from cJSON */
    const unsigned char *str = start_str;
    unsigned char *ptr = *pptr;

    int seq_len = 0;
    int i = 0;
    unsigned long uc = 0;
    unsigned int  uc1 = 0, uc2 = 0;
    unsigned char len = 0;
    unsigned char first_byte_mark = 0;

    /* converts a UTF-16 literal to UTF-8, A literal can be one or two sequences of the form \uXXXX */
    if ((finish_str - str) < 6)                             /* input ends unexpectedly */
        goto fail;
    str += 2;
    uc1 = _parse_hex4(str, 0xDFFF);                         /* get the first utf16 sequence */
    if (((uc1 >= 0xDC00) && (uc1 <= 0xDFFF)))               /* check first_code is valid */
        goto fail;
    if ((uc1 >= 0xD800) && (uc1 <= 0xDBFF)) {               /* UTF16 surrogate pair */
        str += 4;
        seq_len = 12;                                       /* \uXXXX\uXXXX */
        if ((finish_str - str) < 6)                         /* input ends unexpectedly */
            goto fail;
        if ((str[0] != '\\') || (str[1] != 'u'))            /* missing second half of the surrogate pair */
            goto fail;
        str += 2;
        uc2 = _parse_hex4(str, 0xE000);                     /* get the second utf16 sequence */
        if ((uc2 < 0xDC00) || (uc2 > 0xDFFF))               /* check second_code is valid */
            goto fail;
        uc = 0x10000 + (((uc1 & 0x3FF) << 10) | (uc2 & 0x3FF)); /* calculate the unicode uc from the surrogate pair */
    } else {
        seq_len = 6;                                        /* \uXXXX */
        uc = uc1;
    }

    /* encode as UTF-8 takes at maximum 4 bytes to encode: 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx */
    if (uc < 0x80) {                                        /* normal ascii, encoding 0xxxxxxx */
        len = 1;
    } else if (uc < 0x800) {                                /* two bytes, encoding 110xxxxx 10xxxxxx */
        len = 2;
        first_byte_mark = 0xC0;                             /* 11000000 */
    } else if (uc < 0x10000) {                              /* three bytes, encoding 1110xxxx 10xxxxxx 10xxxxxx */
        len = 3;
        first_byte_mark = 0xE0;                             /* 11100000 */
    } else if (uc <= 0x10FFFF) {                            /* four bytes, encoding 1110xxxx 10xxxxxx 10xxxxxx 10xxxxxx */
        len = 4;
        first_byte_mark = 0xF0;                             /* 11110000 */
    }  else {                                               /* invalid unicode */
        goto fail;
    }
    for (i = len - 1; i > 0; --i) {                         /* encode as utf8 */
        ptr[i] = (unsigned char)((uc | 0x80) & 0xBF);       /* 10xxxxxx */
        uc >>= 6;
    }
    if (len > 1) {                                          /* encode first byte */
        ptr[0] = (unsigned char)((uc | first_byte_mark) & 0xFF);
    } else {
        ptr[0] = (unsigned char)(uc & 0x7F);
    }

    *pptr += len;
    return seq_len;

fail:
    return 0;
}

#if JSON_PARSE_SKIP_COMMENT
static bool _skip_comment(json_parse_t *parse_ptr, int *pcnt)
{
    char *str = NULL;
    int cnt = 0;

    if (_get_parse_ptr(parse_ptr, *pcnt, 64, &str) == 1)
        goto end;

    switch (*(str + 1)) {
    case '/':
        str += 2;
        *pcnt += 2;
        while (1) {
            switch (*str) {
            case '\n':
                ++str;
                ++*pcnt;
                goto next;
            case '\0':
                if (_get_parse_ptr(parse_ptr, *pcnt, 64, &str) == 0 || *str == '\0')
                    goto end;
                break;
            default:
                ++str;
                ++*pcnt;
                break;
            }
        }
        break;
    case '*':
        cnt = 2;
        str += 2;
        while (1) {
            switch (*str) {
            case '*':
                switch (*(str + 1)) {
                case '/':
                    str += 2;
                    cnt += 2;
                    *pcnt += cnt;
                    goto next;
                case '\0':
                    if (_get_parse_ptr(parse_ptr, *pcnt + cnt, 64, (char **)&str) == 1 || *(str + 1) == '\0')
                        goto end;

                    if (*(str + 1) == '/') {
                        str += 2;
                        cnt += 2;
                        *pcnt += cnt;
                        goto next;
                    } else {
                        ++str;
                        ++cnt;
                    }
                    break;
                default:
                    ++str;
                    ++cnt;
                    break;
                }
                break;
            case '\0':
                if (_get_parse_ptr(parse_ptr, *pcnt + cnt, 64, (char **)&str) == 0 || *str == '\0')
                    goto end;
                break;
            default:
                ++str;
                ++cnt;
                break;
            }
        }
        break;
    default:
        goto end;
    }

next:
    return false;
end:
    return true;
}
#endif

static inline void _skip_blank(json_parse_t *parse_ptr)
{
    unsigned char *str = NULL;
    int cnt = 0;

    while (_get_parse_ptr(parse_ptr, cnt, 64, (char **)&str) && *str) {
        while (IS_BLANK(*str)) {
            ++str;
            ++cnt;
        }
        if (likely(*str)) {
#if JSON_PARSE_SKIP_COMMENT
            if (unlikely(*str == '/')) {
                if (!_skip_comment(parse_ptr, &cnt))
                    continue;
            }
#endif
            break;
        }
    }
    _UPDATE_PARSE_OFFSET(cnt);
}

static int _parse_strcpy(char *ptr, const char *str, int nsize)
{
    const char *bak = ptr, *last = str, *end = str + nsize;
    int size = 0, seq_len = 0;

    while (str < end) {
        if (unlikely(*str++ == '\\')) {
            size = (int)(str - last - 1);
            memcpy(ptr, last, size);
            ptr += size;

            switch ((*str++)) {
            case 'b' : *ptr++ = '\b'; break;
            case 'f' : *ptr++ = '\f'; break;
            case 'n' : *ptr++ = '\n'; break;
            case 'r' : *ptr++ = '\r'; break;
            case 't' : *ptr++ = '\t'; break;
            case 'v' : *ptr++ = '\v'; break;
            case '\"': *ptr++ = '\"'; break;
            case '\'': *ptr++ = '\''; break;
            case '\\': *ptr++ = '\\'; break;
            case '/' : *ptr++ = '/' ; break;
#if JSON_PARSE_SPECIAL_CHAR
            case '\r': if (*str == '\n') ++str; break;
            case '\n': break;
#endif
            case 'u' :
                str -= 2;
                if (unlikely((seq_len = utf16_literal_to_utf8((unsigned char*)str,
                    (unsigned char*)end, (unsigned char**)&ptr)) == 0)) {
                    JsonErr("invalid utf16 code(\\u%c)!\n", str[2]);
                    return -1;
                }
                str += seq_len;
                break;
            default :
                JsonErr("invalid escape character(\\%c)!\n", *(str - 1));
                return -1;
            }

            last = str;
        }
    }

    size = (int)(str - last);
    memcpy(ptr, last, size);
    ptr += size;
    *ptr = '\0';
    return (int)(ptr - bak);
}

static int _parse_strlen(json_parse_t *parse_ptr, char end_ch UNUSED_END_CH, int *escaped)
{
#define PARSE_READ_SIZE    128
    char *str = NULL, *bak = NULL;
    int total = 0, rsize = 0;
    char c = '\0';

    rsize = _get_parse_ptr(parse_ptr, 0, PARSE_READ_SIZE, &str);
    bak = str;

    while (1) {
        switch ((c = *str++)) {
        case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
        case '\'':
        case ':':
            if (c == end_ch)
#endif
            {
                total += (int)(str - bak - 1);
                return total;
            }
#if JSON_PARSE_SPECIAL_QUOTES
            if (c == '\"' && !*escaped)
                *escaped = -1;
            break;
#endif
        case '\\':
            if (likely(rsize != (str - bak))) {
                ++str;
                *escaped = 1;
            } else {
                --str;
                total += (int)(str - bak);
                if (unlikely((rsize = _get_parse_ptr(parse_ptr, total, PARSE_READ_SIZE, &str)) < 2)) {
                    JsonErr("last char is slash!\n");
                    goto err;
                }
                bak = str;
            }
            break;
        case '\0':
            --str;
            total += (int)(str - bak);
            if (unlikely((rsize = _get_parse_ptr(parse_ptr, total, PARSE_READ_SIZE, &str)) < 1)) {
                JsonErr("No more string!\n");
                goto err;
            }
            bak = str;
            break;
#if !JSON_PARSE_SPECIAL_CHAR
        case '\b': case '\f': case '\n': case '\r': case '\t': case '\v':
            JsonErr("tab and linebreak can't be existed in string in standard json!\n");
            goto err;
#endif
        default:
            break;
        }
    }

err:
    JsonPareseErr("str format err!");
    return -1;
}

static int _json_parse_string(json_parse_t *parse_ptr,
    int poffset UNUSED_ATTR, char end_ch UNUSED_END_CH, char **ppstr,
    json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *ptr = NULL, *str = NULL;
    int escaped = 0;
    int len = 0, total = 0;

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));
    if (unlikely((total = _parse_strlen(parse_ptr, end_ch, &escaped)) < 0)) {
        return -1;
    }
    len = total;
    _get_parse_ptr(parse_ptr, 0, total, &str);

    if (unlikely((ptr = (char *)_parse_alloc(parse_ptr, len + 1, mgr)) == NULL)) {
        JsonErr("malloc failed!\n");
        return -1;
    }

    if (likely(escaped != 1)) {
        memcpy(ptr, str, len);
        ptr[len] = '\0';
    } else {
        if (unlikely((len = _parse_strcpy(ptr, str, len)) < 0)) {
            JsonErr("_parse_strcpy failed!\n");
            if (parse_ptr->mem == &s_invalid_json_mem)
                json_free(ptr);
            goto err;
        }
    }
    _UPDATE_PARSE_OFFSET(total);

    pinfo->escaped = escaped != 0;
    pinfo->len = len;
    *ppstr = ptr;
    return len;

err:
    JsonPareseErr("parse string failed!");
    return -1;
}

static int _json_parse_key(json_parse_t *parse_ptr, json_string_t *jkey)
{
    char *str = NULL;
    char end_ch = '\0';

    parse_ptr->skip_blank(parse_ptr);
    _get_parse_ptr(parse_ptr, 0, 2, &str);

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        if (unlikely(str[1] == str[0])) {
#if !JSON_PARSE_EMPTY_KEY
            JsonPareseErr("key is empty!");
            goto err;
#else
            _UPDATE_PARSE_OFFSET(2);
#endif
        } else {
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            if (unlikely(parse_ptr->parse_string(parse_ptr, 0, end_ch,
                &jkey->str, &jkey->info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
        }
        parse_ptr->skip_blank(parse_ptr);
        _get_parse_ptr(parse_ptr, 0, 1, &str);
        if (unlikely(*str != ':')) {
            JsonPareseErr("key is not before ':'");
            goto err;
        }
        _UPDATE_PARSE_OFFSET(1);
        break;

    default:
#if JSON_PARSE_SPECIAL_QUOTES
        if (unlikely(*str == ':')) {
#if !JSON_PARSE_EMPTY_KEY
            JsonPareseErr("key is empty!");
            goto err;
#else
            _UPDATE_PARSE_OFFSET(1);
#endif
        } else {
            end_ch = ':';
            if (unlikely(parse_ptr->parse_string(parse_ptr, 0, end_ch,
                &jkey->str, &jkey->info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);

            while (IS_BLANK((unsigned char)jkey->str[jkey->info.len - 1]))
                --jkey->info.len;
            jkey->str[jkey->info.len] = '\0';
        }
        break;
#else
        JsonPareseErr("key is not started with quotes!");
        goto err;
#endif
    }
    return 0;
err:
    return -1;
}

static inline const char *_parse_8_digits(const char *str, int32_t *value)
{
#define MAX_BIN_LEN     (1 << 26)
    const char *s = str;
    int32_t m = *value;

#if JSON_MANUAL_LOOP_UNFOLD
    do {
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');

        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
        if (!IS_DIGIT(*s)) break;
        m = X10_DIGIT(m) + (*s++ - '0');
    } while (0);

#else

    int i = 0;
    for (i = 0; IS_DIGIT(*s) && (i < 8); ++i) {
        m = X10_DIGIT(m) + (*s++ - '0');
    }
#endif

    if (m >= MAX_BIN_LEN || *s != ':')
        return NULL;
    *value = m;
    return s;
}

static int _json_parse_binary(json_parse_t *parse_ptr, void **ppbin, json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *ptr = NULL, *str = NULL, *tmp = NULL;
    int32_t len = 0;

    *ppbin = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    _get_parse_ptr(parse_ptr, 0, 32, &str);
    if (unlikely(!(tmp = (char *)_parse_8_digits(str + 1, &len))))
        goto err;
    _UPDATE_PARSE_OFFSET((int)(tmp - str + 1));

    if (_get_parse_ptr(parse_ptr, 0, len + 1, &str) < len + 1) {
        JsonErr("data is not complete!\n");
        goto err;
    }
    if (str[len] != '>') {
        JsonErr("data is not end with '>'!\n");
        goto err;
    }

    if (len) {
        if (mgr) {
            if (unlikely((ptr = (char *)_parse_alloc(parse_ptr, len + 1, mgr)) == NULL)) {
                JsonErr("malloc failed!\n");
                goto err;
            }
            memcpy(ptr, str, len);
        } else {
            ptr = str;
        }
#if JSON_SAX_APIS_SUPPORT
        if (!parse_ptr->cb)
            ptr[len] = '\0';
#else
        ptr[len] = '\0';
#endif
    }
    _UPDATE_PARSE_OFFSET(len + 1);

    pinfo->len = len;
    *ppbin = ptr;
    return len;

err:
    return -1;
}

static int _json_parse_single_value(json_parse_t *parse_ptr, char *str, json_strinfo_t *kinfo,
    json_number_t *pnum, char **ppstr, json_strinfo_t *pinfo)
{
    char end_ch = '\0';
    char *bak = NULL;

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        kinfo->type = JSON_STRING;
        if (unlikely(str[1] == str[0])) {
            *ppstr = NULL;
            memset(pinfo, 0, sizeof(*pinfo));
            _UPDATE_PARSE_OFFSET(2);
        } else {
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            if (unlikely(parse_ptr->parse_string(parse_ptr, 0, end_ch,
                ppstr, pinfo, &parse_ptr->mem->str_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
        }
        break;

     case '<':
        kinfo->type = JSON_BINARY;
        if (unlikely(_json_parse_binary(parse_ptr, (void **)ppstr, pinfo, parse_ptr->bin_mgr) < 0)) {
            goto err;
        }
        break;

#if JSON_PARSE_SPECIAL_NUM
    case '+':
#endif
    case '-':
#if JSON_PARSE_SPECIAL_DOUBLE
        if (strncmp("inf", str + 1, 3) == 0) {
            kinfo->type = JSON_DOUBLE;
            pnum->vlhex = (*str == '-' ? 0xFFF0000000000000 : 0x7FF0000000000000);
            _UPDATE_PARSE_OFFSET(4);
            break;
        }
        FALLTHROUGH_ATTR;
#endif
#if JSON_PARSE_SPECIAL_NUM
    case '.':
#endif
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
        bak = str;
        if (unlikely((kinfo->type = _json_parse_number((const char **)&str, pnum)) == JSON_NULL)) {
            JsonPareseErr("Not number!");
            goto err;
        }
        _UPDATE_PARSE_OFFSET(str - bak);
        break;

    case 'f':
        if (likely(parse_ptr->size - parse_ptr->offset >= 5 && memcmp("false", str, 5) == 0)) {
            kinfo->type = JSON_BOOL;
            pnum->vbool = false;
            _UPDATE_PARSE_OFFSET(5);
        } else {
            JsonPareseErr("invalid next ptr!");
            goto err;
        }
        break;
    case 't':
        if (likely(parse_ptr->size - parse_ptr->offset >= 4 && memcmp("true", str, 4) == 0)) {
            kinfo->type = JSON_BOOL;
            pnum->vbool = true;
            _UPDATE_PARSE_OFFSET(4);
        } else {
            JsonPareseErr("invalid next ptr!");
            goto err;
        }
        break;

    case 'n':
        if (likely(parse_ptr->size - parse_ptr->offset >= 4 && memcmp("null", str, 4) == 0)) {
            kinfo->type = JSON_NULL;
            _UPDATE_PARSE_OFFSET(4);
            break;
        }
#if JSON_PARSE_SPECIAL_DOUBLE
        if (likely(parse_ptr->size - parse_ptr->offset >= 3 && memcmp("nan", str, 3) == 0)) {
            kinfo->type = JSON_DOUBLE;
            pnum->vlhex = 0x7FF0000000000001;
            _UPDATE_PARSE_OFFSET(3);
            break;
        }
#endif
        JsonPareseErr("invalid next ptr!");
        goto err;

#if JSON_PARSE_SPECIAL_DOUBLE
    case 'i':
        if (likely(parse_ptr->size - parse_ptr->offset >= 3 && memcmp("inf", str, 3) == 0)) {
            kinfo->type = JSON_DOUBLE;
            pnum->vlhex = 0x7FF0000000000000;
            _UPDATE_PARSE_OFFSET(3);
        } else {
            JsonPareseErr("invalid next ptr!");
            goto err;
        }
        break;
#endif
    default:
        JsonPareseErr("invalid next ptr!");
        goto err;
    }

    return 0;
err:
    return -1;
}

static int _json_parse_value(json_parse_t *parse_ptr, json_object **root)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *item = NULL, *parent = NULL;
    json_string_t jkey = {0};
    char *str = NULL;
    char end_ch = '\0';
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    stack_array[0] = NULL;
    goto next3;

next1:
    if (unlikely(item_depth >= item_total - 1)) {
        item_total += JSON_ITEM_NUM_PLUS_DEF;
        item_array = _item_array_realloc(item_array, stack_array, item_total);
        if (unlikely(!item_array)) {
            if (*root)
                item = NULL;
            goto err;
        }
    }
    item_array[++item_depth] = item;
    parent = item;
    item = NULL;
    *root = *item_array;

next2:
    if (parent->ikey.type == JSON_ARRAY)
        goto next3;
    if (unlikely(_json_parse_key(parse_ptr, &jkey) < 0)) {
        goto err;
    }

next3:
    if (unlikely((item = (json_object *)_parse_alloc(parse_ptr, sizeof(json_object), &parse_ptr->mem->obj_mgr)) == NULL)) {
        JsonErr("malloc failed!\n");
        goto err;
    }
    item->key = jkey.str;
    item->ikey = jkey.info;
    memset(&jkey, 0, sizeof(json_string_t));

    parse_ptr->skip_blank(parse_ptr);
    _get_parse_ptr(parse_ptr, 0, 128, &str);

    if ((*str == '{') || (*str == '[')) {
        item->ikey.type = (*str == '[') ? JSON_ARRAY : JSON_OBJECT;
        end_ch = (*str == '[') ? ']' : '}';
        INIT_JSON_LIST_HEAD(&item->value.head);
        _UPDATE_PARSE_OFFSET(1);

        parse_ptr->skip_blank(parse_ptr);
        _get_parse_ptr(parse_ptr, 0, 1, &str);
        if (likely(*str != end_ch)) {
            if (parent)
                json_list_add_tail(&item->list, &parent->value.head);
            goto next1;
        } else {
            _UPDATE_PARSE_OFFSET(1);
        }
    } else {
        if (_json_parse_single_value(parse_ptr, str, &item->ikey, &item->value.vnum,
            &item->value.vstr, &item->istr) < 0)
            goto err;
    }

    if (parent) {
        json_list_add_tail(&item->list, &parent->value.head);
        item = NULL;
    }

next4:
    if (likely(item_depth >= 0)) {
        end_ch = (parent->ikey.type == JSON_ARRAY) ? ']' : '}';
        parse_ptr->skip_blank(parse_ptr);
        _get_parse_ptr(parse_ptr, 0, 1, &str);

        if (likely(*str == ',')) {
            _UPDATE_PARSE_OFFSET(1);
#if !JSON_PARSE_LAST_COMMA
            goto next2;
#else
            parse_ptr->skip_blank(parse_ptr);
            _get_parse_ptr(parse_ptr, 0, 1, &str);
            if (*str != end_ch)
                goto next2;
#endif
        }
        if (likely(*str == end_ch)) {
            _UPDATE_PARSE_OFFSET(1);
            if (likely(item_depth > 0)) {
                parent = item_array[--item_depth];
                goto next4;
            }
        } else {
            JsonPareseErr("invalid object or array!");
            goto err;
        }
    }

    if (item_array && item_array[0]) {
        *root = *item_array;
        if (item_array != stack_array)
            json_free(item_array);
    } else {
        *root = item;
    }

    return 0;

err:
    if (item_array && item_array[0]) {
        *root = *item_array;
        if (item_array != stack_array)
            json_free(item_array);
    } else {
        if (!(*root)) {
            *root = item;
            item = NULL;
        }
    }

    if (parse_ptr->mem == &s_invalid_json_mem) {
        if (item) {
            if (item->key)
                json_free(item->key);
            json_free(item);
        }
        if (jkey.str)
            json_free(jkey.str);
    }
    return -1;
}

#if JSON_PARSE_SKIP_COMMENT
static bool _skip_comment_rapid(json_parse_t *parse_ptr, int *pcnt)
{
    char *str = parse_ptr->str + parse_ptr->offset + *pcnt;
    int cnt = 0;

    switch (*(str + 1)) {
    case '/':
        str += 2;
        *pcnt += 2;
        while (1) {
            switch (*str) {
            case '\n':
                ++str;
                ++*pcnt;
                goto next;
            case '\0':
                goto end;
            default:
                ++str;
                ++*pcnt;
                break;
            }
        }
        break;
    case '*':
        cnt = 2;
        str += 2;
        while (1) {
            switch (*str) {
            case '*':
                if (*(str + 1) == '/') {
                    str += 2;
                    cnt += 2;
                    *pcnt += cnt;
                    goto next;
                } else {
                    ++str;
                    ++cnt;
                }
                break;
            case '\0':
                goto end;
            default:
                ++str;
                ++cnt;
                break;
            }
        }
        break;
    default:
        goto end;
    }
next:
    return false;
end:
    return true;

}
#endif

static inline void _skip_blank_rapid(json_parse_t *parse_ptr)
{
    unsigned char *str, *bak;

#if JSON_PARSE_SKIP_COMMENT
next:
#endif
    str = (unsigned char *)(parse_ptr->str + parse_ptr->offset);
    bak = str;
    while (1) {
        if (IS_BLANK(*str)) ++str; else break;
#if JSON_MANUAL_LOOP_UNFOLD
        if (IS_BLANK(*str)) ++str; else break;
        if (IS_BLANK(*str)) ++str; else break;
        if (IS_BLANK(*str)) ++str; else break;
        if (IS_BLANK(*str)) ++str; else break;
        if (IS_BLANK(*str)) ++str; else break;
        if (IS_BLANK(*str)) ++str; else break;
        if (IS_BLANK(*str)) ++str; else break;
#endif
    }

    _UPDATE_PARSE_OFFSET(str - bak);

#if JSON_PARSE_SKIP_COMMENT
    if (unlikely(*str == '/')) {
        int cnt = 0;
        if (!_skip_comment_rapid(parse_ptr, &cnt)) {
            _UPDATE_PARSE_OFFSET(cnt);
            goto next;
        }
        _UPDATE_PARSE_OFFSET(cnt);
    }
#endif
}

static int _json_parse_string_rapid(json_parse_t *parse_ptr,
    int poffset, char end_ch UNUSED_END_CH, char **ppstr,
    json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *str = NULL, *bak = NULL, *ptr= NULL;
    char c = '\0';
    int len = 0, total = 0;
    int escaped = 0;

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    str = parse_ptr->str + parse_ptr->offset;
    bak = str;
    str += poffset;

    while (1) {
        switch ((c = *str++)) {
        case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
        case '\'':
        case ':':
            if (c == end_ch)
#endif
            {
                goto next;
            }
#if JSON_PARSE_SPECIAL_QUOTES
            if (c == '\"' && !escaped)
                escaped = -1;
            break;
#endif

        case '\0':
            goto err;
        case '\\':
            if (unlikely(parse_ptr->size == (size_t)(str - parse_ptr->str))) {
                JsonErr("last char is slash!\n");
                goto err;
            }
            ++str;
            escaped = 1;
            break;
#if !JSON_PARSE_SPECIAL_CHAR
        case '\b': case '\f': case '\n': case '\r': case '\t': case '\v':
            JsonErr("tab and linebreak can't be existed in string in standard json!\n");
            goto err;
#endif
        default:
            break;
        }
    }

next:
    total = (int)(str - bak - 1);
    len = total;
    if (unlikely((ptr = (char *)_parse_alloc(parse_ptr, len + 1, mgr)) == NULL)) {
        JsonErr("malloc failed!\n");
        goto err;
    }

    if (likely(escaped != 1)) {
        memcpy(ptr, bak, len);
        ptr[len] = '\0';
    } else {
        if (unlikely((len = _parse_strcpy(ptr, bak, len)) < 0)) {
            JsonErr("_parse_strcpy failed!\n");
            if (parse_ptr->mem == &s_invalid_json_mem)
                json_free(ptr);
            goto err;
        }
    }
    _UPDATE_PARSE_OFFSET(total);

    pinfo->escaped = escaped != 0;
    pinfo->len = len;
    *ppstr = ptr;
    return len;
err:
    JsonPareseErr("parse string failed!");
    return -1;
}

static int _json_parse_string_reuse(json_parse_t *parse_ptr,
    int poffset, char end_ch UNUSED_END_CH, char **ppstr,
    json_strinfo_t *pinfo, json_mem_mgr_t *mgr UNUSED_ATTR)
{
    char *str = NULL, *end = NULL, *last = NULL, *bak = NULL, *ptr= NULL;
    int len = 0, seq_len = 0, size = 0;
    char c = '\0';
    int escaped = 0;

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    end = parse_ptr->str + parse_ptr->size;
    str = parse_ptr->str + parse_ptr->offset;
    bak = str;
    ptr = str;
    *ppstr = str;
    str += poffset;

    while (1) {
        while (1) {
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
#if JSON_MANUAL_LOOP_UNFOLD
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
#endif
        }

        switch (c) {
        case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
        case '\'':
        case ':':
            if (c == end_ch)
#endif
            {
                if (last) {
                    size = (int)(str - last - 1);
                    memmove(ptr, last, size);
                } else {
                    size = (int)(str - bak - 1);
                }
                ptr += size;
                *ptr = '\0';
                len = (int)(str - bak - 1);
                _UPDATE_PARSE_OFFSET(len);
                pinfo->escaped = escaped != 0;
                pinfo->len = (uint32_t)(ptr - bak);
                return pinfo->len;
            }
#if JSON_PARSE_SPECIAL_QUOTES
            if (c == '\"' && !escaped)
                escaped = -1;
#endif
            break;

        case '\0':
            goto err;
        case '\\':
            if (last) {
                size = (int)(str - last - 1);
                memmove(ptr, last, size);
            } else {
                size = (int)(str - bak - 1);
            }
            ptr += size;
            escaped = 1;

            switch ((*str++)) {
            case 'b' : *ptr++ = '\b'; break;
            case 'f' : *ptr++ = '\f'; break;
            case 'n' : *ptr++ = '\n'; break;
            case 'r' : *ptr++ = '\r'; break;
            case 't' : *ptr++ = '\t'; break;
            case 'v' : *ptr++ = '\v'; break;
            case '\"': *ptr++ = '\"'; break;
            case '\'': *ptr++ = '\''; break;
            case '\\': *ptr++ = '\\'; break;
            case '/' : *ptr++ = '/' ; break;
#if JSON_PARSE_SPECIAL_CHAR
            case '\r': if (*str == '\n') ++str; break;
            case '\n': break;
#endif
            case 'u' :
                str -= 2;
                if (unlikely((seq_len = utf16_literal_to_utf8((unsigned char*)str,
                                (unsigned char*)end, (unsigned char**)&ptr)) == 0)) {
                    JsonErr("invalid utf16 code(\\u%c)!\n", str[2]);
                    goto err;
                }
                str += seq_len;
                break;

            default :
                JsonErr("invalid escape character(\\%c)!\n", *(str - 1));
                goto err;
            }

            last = str;
            break;
        default:
#if !JSON_PARSE_SPECIAL_CHAR
            /* case '\b': case '\f': case '\n': case '\r': case '\t': case '\v': */
            JsonErr("tab and linebreak can't be existed in string in standard json!\n");
            goto err;
#else
            break;
#endif
        }
    }

err:
    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));
    JsonPareseErr("parse string failed!");
    return -1;
}

INLINE_ATTR
static inline int _json_parse_string_quick_stage(json_parse_t *parse_ptr,
    char end_ch UNUSED_END_CH, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *str = NULL, *bak = NULL, *ptr= NULL;
    char c = '\0';

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    str = parse_ptr->str + parse_ptr->offset;
    bak = str;

    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
#if JSON_MANUAL_LOOP_UNFOLD
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
#endif
    }

    int len = (int)(str - bak - 1);
    switch (c) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
    case ':':
        if (c == end_ch)
#endif
        {
            if (parse_ptr->reuse_flag) {
                ptr = bak;
            } else {
                if (unlikely((ptr = (char *)_parse_alloc(parse_ptr, len + 1, mgr)) == NULL)) {
                    JsonErr("malloc failed!\n");
                    return 0; // fail
                }
                memcpy(ptr, bak, len);
            }

            ptr[len] = '\0';
            *ppstr = ptr;
            pinfo->escaped = 0;
            pinfo->len = len;
            _UPDATE_PARSE_OFFSET(len);
        }
        break;
    default:
        break;
    }

    return len;
}

static int _json_parse_value_rapid(json_parse_t *parse_ptr, json_object **root)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *item = NULL, *parent = NULL;
    json_string_t jkey = {0};
    char *str = NULL, *bak = NULL;
    char end_ch = '\0';
    int poffset = 0, item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    item_array[0] = NULL;
    goto next3;

next1:
    if (unlikely(item_depth >= item_total - 1)) {
        item_total += JSON_ITEM_NUM_PLUS_DEF;
        item_array = _item_array_realloc(item_array, stack_array, item_total);
        if (unlikely(!item_array)) {
            if (*root)
                item = NULL;
            goto err;
        }
    }
    item_array[++item_depth] = item;
    parent = item;
    item = NULL;
    *root = *item_array;

next2:
    if (parent->ikey.type == JSON_ARRAY)
        goto next3;
    _skip_blank_rapid(parse_ptr);
    str = parse_ptr->str + parse_ptr->offset;

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        if (unlikely(str[1] == str[0])) {
#if !JSON_PARSE_EMPTY_KEY
            JsonPareseErr("key is empty!");
            goto err;
#else
            _UPDATE_PARSE_OFFSET(2);
#endif
        } else {
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            poffset = _json_parse_string_quick_stage(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr);
            if (unlikely(!jkey.str && parse_ptr->parse_string(parse_ptr, poffset,
                end_ch, &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
        }
        _skip_blank_rapid(parse_ptr);
        str = parse_ptr->str + parse_ptr->offset;
        if (unlikely(*str != ':')) {
            JsonPareseErr("key is not before ':'");
            goto err;
        }
        _UPDATE_PARSE_OFFSET(1);
        break;

    default:
#if JSON_PARSE_SPECIAL_QUOTES
        if (unlikely(*str == ':')) {
#if !JSON_PARSE_EMPTY_KEY
            JsonPareseErr("key is empty!");
            goto err;
#else
            _UPDATE_PARSE_OFFSET(1);
#endif
        } else {
            end_ch = ':';
            poffset = _json_parse_string_quick_stage(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr);
            if (unlikely(!jkey.str && parse_ptr->parse_string(parse_ptr, poffset,
                end_ch, &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);

            while (IS_BLANK((unsigned char)jkey.str[jkey.info.len - 1]))
                --jkey.info.len;
            jkey.str[jkey.info.len] = '\0';
        }
        break;
#else
        JsonPareseErr("key is not started with quotes!");
        goto err;
#endif
    }

next3:
    if (unlikely((item = (json_object *)_parse_alloc(parse_ptr, sizeof(json_object), &parse_ptr->mem->obj_mgr)) == NULL)) {
        JsonErr("malloc failed!\n");
        goto err;
    }

    item->key = jkey.str;
    item->ikey = jkey.info;
    memset(&jkey, 0, sizeof(json_string_t));

    _skip_blank_rapid(parse_ptr);
    str = parse_ptr->str + parse_ptr->offset;

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        item->ikey.type = JSON_STRING;
        if (unlikely(str[1] == str[0])) {
            item->value.vstr = NULL;
            memset(&item->istr, 0, sizeof(item->istr));
            _UPDATE_PARSE_OFFSET(2);
        } else {
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            poffset = _json_parse_string_quick_stage(parse_ptr, end_ch,
                &item->value.vstr, &item->istr, &parse_ptr->mem->str_mgr);
            if (unlikely(!item->value.vstr && parse_ptr->parse_string(parse_ptr, poffset,
                end_ch, &item->value.vstr, &item->istr, &parse_ptr->mem->str_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
        }
        break;

     case '<':
        item->ikey.type = JSON_BINARY;
        if (unlikely(_json_parse_binary(parse_ptr, &item->value.vbin, &item->istr, parse_ptr->bin_mgr) < 0)) {
            goto err;
        }
        break;

#if JSON_PARSE_SPECIAL_NUM
    case '+':
#endif
    case '-':
#if JSON_PARSE_SPECIAL_DOUBLE
        if (strncmp("inf", str + 1, 3) == 0) {
            item->ikey.type = JSON_DOUBLE;
            item->value.vnum.vlhex = (*str == '-' ? 0xFFF0000000000000 : 0x7FF0000000000000);
            _UPDATE_PARSE_OFFSET(4);
            break;
        }
        FALLTHROUGH_ATTR;
#endif
#if JSON_PARSE_SPECIAL_NUM
    case '.':
#endif
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
        bak = str;
        if (unlikely((item->ikey.type = _json_parse_number((const char **)&str, &item->value.vnum)) == JSON_NULL)) {
            JsonPareseErr("Not number!");
            goto err;
        }
        _UPDATE_PARSE_OFFSET(str - bak);
        break;

    case '[': case '{':
        item->ikey.type = (*str == '[') ? JSON_ARRAY : JSON_OBJECT;
        end_ch = (*str == '[') ? ']' : '}';
        INIT_JSON_LIST_HEAD(&item->value.head);
        _UPDATE_PARSE_OFFSET(1);

        _skip_blank_rapid(parse_ptr);
        str = parse_ptr->str + parse_ptr->offset;
        if (likely(*str != end_ch)) {
            if (parent)
                json_list_add_tail(&item->list, &parent->value.head);
            goto next1;
        } else {
            _UPDATE_PARSE_OFFSET(1);
        }
        break;

    case 'f':
        if (likely(parse_ptr->size - parse_ptr->offset >= 5 && memcmp("false", str, 5) == 0)) {
            item->ikey.type = JSON_BOOL;
            item->value.vnum.vbool = false;
            _UPDATE_PARSE_OFFSET(5);
        } else {
            JsonPareseErr("invalid next ptr!");
            goto err;
        }
        break;
    case 't':
        if (likely(parse_ptr->size - parse_ptr->offset >= 4 && memcmp("true", str, 4) == 0)) {
            item->ikey.type = JSON_BOOL;
            item->value.vnum.vbool = true;
            _UPDATE_PARSE_OFFSET(4);
        } else {
            JsonPareseErr("invalid next ptr!");
            goto err;
        }
        break;

    case 'n':
        if (likely(parse_ptr->size - parse_ptr->offset >= 4 && memcmp("null", str, 4) == 0)) {
            item->ikey.type = JSON_NULL;
            _UPDATE_PARSE_OFFSET(4);
            break;
        }
#if JSON_PARSE_SPECIAL_DOUBLE
        if (likely(parse_ptr->size - parse_ptr->offset >= 3 && memcmp("nan", str, 3) == 0)) {
            item->ikey.type = JSON_DOUBLE;
            item->value.vnum.vlhex = 0x7FF0000000000001;
            _UPDATE_PARSE_OFFSET(3);
            break;
        }
#endif
        JsonPareseErr("invalid next ptr!");
        goto err;

#if JSON_PARSE_SPECIAL_DOUBLE
    case 'i':
        if (likely(parse_ptr->size - parse_ptr->offset >= 3 && memcmp("inf", str, 3) == 0)) {
            item->ikey.type = JSON_DOUBLE;
            item->value.vnum.vlhex = 0x7FF0000000000000;
            _UPDATE_PARSE_OFFSET(3);
        } else {
            JsonPareseErr("invalid next ptr!");
            goto err;
        }
        break;
#endif
    default:
        JsonPareseErr("invalid next ptr!");
        goto err;
    }

    if (parent) {
        json_list_add_tail(&item->list, &parent->value.head);
        item = NULL;
    }

next4:
    if (likely(item_depth >= 0)) {
        end_ch = (parent->ikey.type == JSON_ARRAY) ? ']' : '}';
        _skip_blank_rapid(parse_ptr);
        str = parse_ptr->str + parse_ptr->offset;

        if (likely(*str == ',')) {
            _UPDATE_PARSE_OFFSET(1);
#if !JSON_PARSE_LAST_COMMA
            goto next2;
#else
            _skip_blank_rapid(parse_ptr);
            str = parse_ptr->str + parse_ptr->offset;
            if (*str != end_ch)
                goto next2;
#endif
        }
        if (likely(*str == end_ch)) {
            _UPDATE_PARSE_OFFSET(1);
            if (likely(item_depth > 0)) {
                parent = item_array[--item_depth];
                goto next4;
            }
        } else {
            JsonPareseErr("invalid object or array!");
            goto err;
        }
    }

    if (item_array && item_array[0]) {
        *root = *item_array;
        if (item_array != stack_array)
            json_free(item_array);
    } else {
        *root = item;
    }

    return 0;

err:
    if (item_array && item_array[0]) {
        *root = *item_array;
        if (item_array != stack_array)
            json_free(item_array);
    } else {
        if (!(*root)) {
            *root = item;
            item = NULL;
        }
    }

    if (parse_ptr->mem == &s_invalid_json_mem) {
        if (item) {
            if (item->key)
                json_free(item->key);
            json_free(item);
        }
        if (jkey.str)
            json_free(jkey.str);
    }
    return -1;
}

json_object *json_parse_common(json_parse_choice_t *choice)
{
    json_object *json = NULL;
    json_parse_t parse_val = {0};
    size_t mem_size = 0, total_size = 0;

    parse_val.read_size = choice->read_size ? choice->read_size : JSON_PARSE_READ_SIZE_DEF;
    parse_val.mem = choice->mem ? choice->mem : &s_invalid_json_mem;
    parse_val.fd = -1;
    if (choice->path) {
        if ((parse_val.fd = open(choice->path, O_RDONLY|O_BINARY)) < 0) {
            JsonErr("open(%s) failed!\n", choice->path);
            return NULL;
        }
        if (choice->str_len) {
            total_size = choice->str_len;
        } else {
            total_size = lseek(parse_val.fd, 0, SEEK_END);
            lseek(parse_val.fd, 0, SEEK_SET);
        }
        parse_val.skip_blank = _skip_blank;
        parse_val.parse_string = _json_parse_string;
        parse_val.parse_value = _json_parse_value;
    } else {
        parse_val.str = choice->str;
        total_size = choice->str_len ? choice->str_len : strlen(choice->str);
        parse_val.size = total_size;
        if (choice->mem) {
            parse_val.reuse_flag = choice->reuse_flag;
        }
        parse_val.skip_blank = _skip_blank_rapid;
        if (parse_val.reuse_flag) {
            parse_val.parse_string = _json_parse_string_reuse;
        } else {
            parse_val.parse_string = _json_parse_string_rapid;
        }
        parse_val.parse_value = _json_parse_value_rapid;
    }
    parse_val.bin_mgr = parse_val.reuse_flag ? NULL : &parse_val.mem->str_mgr;

    if (choice->mem && !choice->mem->valid) {
        pjson_memory_init(choice->mem);
        mem_size = total_size / JSON_PARSE_NUM_DIV_DEF;
        if (mem_size < choice->mem_size)
            mem_size = choice->mem_size;
        choice->mem->obj_mgr.mem_size = mem_size;
        choice->mem->key_mgr.mem_size = mem_size;
        choice->mem->str_mgr.mem_size = mem_size;
    }

#if !JSON_PARSE_SINGLE_VALUE
    parse_val.skip_blank(&parse_val);
    if (parse_val.str[parse_val.offset] != '{' && parse_val.str[parse_val.offset] != '[') {
        JsonErr("The first object isn't object or array\n");
        goto end;
    }
#endif

    if (parse_val.parse_value(&parse_val, &json) < 0) {
        if (choice->mem) {
            pjson_memory_free(choice->mem);
        } else {
            json_del_object(json);
        }
        json = NULL;
        goto end;
    }

#if !JSON_PARSE_FINISHED_CHAR
    parse_val.skip_blank(&parse_val);
    if (parse_val.str[parse_val.offset]) {
        JsonErr("Extra trailing characters!\n%s\n", parse_val.str + parse_val.offset);
        if (choice->mem) {
            pjson_memory_free(choice->mem);
        } else {
            json_del_object(json);
        }
        json = NULL;
        goto end;
    }
#endif

end:
    if (choice->path) {
        if (parse_val.str)
            json_free(parse_val.str);
        if (parse_val.fd >= 0)
            close(parse_val.fd);
    }
    return json;
}

#if JSON_SAX_APIS_SUPPORT
static inline int _json_sax_parse_string(json_parse_t *parse_ptr,
    int poffset UNUSED_ATTR, char end_ch UNUSED_END_CH, char **ppstr,
    json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *ptr = NULL, *str = NULL;
    int len = 0, total = 0;
    int escaped = 0;

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    if (unlikely((total = _parse_strlen(parse_ptr, end_ch, &escaped)) < 0)) {
        return -1;
    }
    len = total;
    _get_parse_ptr(parse_ptr, 0, total, &str);

    if (likely(escaped != 1)) {
        if (!(parse_ptr->fd >= 0 && mgr == &parse_ptr->mem->key_mgr)) {
            pinfo->escaped = escaped != 0;
            pinfo->alloced = 0;
            pinfo->len = len;
            *ppstr = str;
        } else {
            if (unlikely((ptr = (char *)json_malloc(len+1)) == NULL)) {
                JsonErr("malloc failed!\n");
                return -1;
            }
            memcpy(ptr, str, len);
            ptr[len] = '\0';

            pinfo->escaped = escaped != 0;
            pinfo->alloced = 1;
            pinfo->len = len;
            *ppstr = ptr;
        }
    } else {
        if (unlikely((ptr = (char *)json_malloc(len+1)) == NULL)) {
            JsonErr("malloc failed!\n");
            return -1;
        }
        if (unlikely((len = _parse_strcpy(ptr, str, len)) < 0)) {
            JsonErr("_parse_strcpy failed!\n");
            json_free(ptr);
            goto err;
        }

        pinfo->escaped = 1;
        pinfo->alloced = 1;
        pinfo->len = len;
        *ppstr = ptr;
    }
    _UPDATE_PARSE_OFFSET(total);

    return len;
err:
    JsonPareseErr("parse string failed!");
    return -1;
}

static int _json_sax_parse_value(json_parse_t *parse_ptr)
{
    char *str = NULL;
    json_string_t *jkey = NULL, *parent = NULL;
    json_sax_value_t *value = &parse_ptr->parser.value;
    json_string_t *tarray = NULL;
    char end_ch = '\0';
    int i = 0;

    memset(value, 0, sizeof(*value));
    parse_ptr->parser.total += JSON_ITEM_NUM_PLUS_DEF;
    if (unlikely((parse_ptr->parser.array = (json_string_t *)json_malloc(sizeof(json_string_t) * parse_ptr->parser.total)) == NULL)) {
        JsonErr("malloc failed!\n");
        return -1;
    }
    memset(parse_ptr->parser.array, 0, sizeof(json_string_t));
    goto next3;

next1:
    if (unlikely(parse_ptr->parser.index >= parse_ptr->parser.total - 1)) {
        parse_ptr->parser.total += JSON_ITEM_NUM_PLUS_DEF;
        if (unlikely((tarray = (json_string_t *)json_malloc(sizeof(json_string_t) * parse_ptr->parser.total)) == NULL)) {
            JsonErr("malloc failed!\n");
            goto err;
        }

        memcpy(tarray, parse_ptr->parser.array, sizeof(json_string_t) * (parse_ptr->parser.index + 1));
        json_free(parse_ptr->parser.array);
        parse_ptr->parser.array = tarray;
    }

    parent = parse_ptr->parser.array + parse_ptr->parser.index;
    ++parse_ptr->parser.index;
    memset(parse_ptr->parser.array + parse_ptr->parser.index, 0, sizeof(json_string_t));

next2:
    if (parent->info.type == JSON_ARRAY)
        goto next3;
    jkey = parse_ptr->parser.array + parse_ptr->parser.index;
    if (unlikely(_json_parse_key(parse_ptr, jkey) < 0)) {
        goto err;
    }

next3:
    jkey = parse_ptr->parser.array + parse_ptr->parser.index;
    parse_ptr->skip_blank(parse_ptr);
    _get_parse_ptr(parse_ptr, 0, 128, &str);

    if ((*str == '{') || (*str == '[')) {
        jkey->info.type = (*str == '[') ? JSON_ARRAY : JSON_OBJECT;
        end_ch = (*str == '[') ? ']' : '}';
        value->vcmd = JSON_SAX_START;
        _UPDATE_PARSE_OFFSET(1);
        parse_ptr->ret = parse_ptr->cb(&parse_ptr->parser);
        if (unlikely(parse_ptr->ret == JSON_SAX_PARSE_STOP)) {
            goto end;
        }

        parse_ptr->skip_blank(parse_ptr);
        _get_parse_ptr(parse_ptr, 0, 1, &str);
        if (likely(*str != end_ch)) {
            goto next1;
        } else {
            value->vcmd = JSON_SAX_FINISH;
            _UPDATE_PARSE_OFFSET(1);
        }
    } else {
        if (_json_parse_single_value(parse_ptr, str, &jkey->info, &value->vnum,
            &value->vstr.str, &value->vstr.info) < 0)
            goto err;
    }

    parse_ptr->ret = parse_ptr->cb(&parse_ptr->parser);
    if (jkey->info.type == JSON_STRING && value->vstr.info.alloced) {
        json_free(value->vstr.str);
    }
    memset(value, 0, sizeof(*value));
    if (jkey->info.alloced) {
        json_free(jkey->str);
    }
    memset(jkey, 0, sizeof(*jkey));
    if (unlikely(parse_ptr->ret == JSON_SAX_PARSE_STOP)) {
        --parse_ptr->parser.index;
        goto end;
    }

next4:
    if (likely(parse_ptr->parser.index > 0)) {
        /* parse_ptr->parser.index > 0, parent is definitely not NULL. */
        end_ch = (parent->info.type == JSON_ARRAY) ? ']' : '}';
        parse_ptr->skip_blank(parse_ptr);
        _get_parse_ptr(parse_ptr, 0, 1, &str);

        if (likely(*str == ',')) {
            _UPDATE_PARSE_OFFSET(1);
#if !JSON_PARSE_LAST_COMMA
            goto next2;
#else
            parse_ptr->skip_blank(parse_ptr);
            _get_parse_ptr(parse_ptr, 0, 1, &str);
            if (*str != end_ch)
                goto next2;
#endif
        }
        if (likely(*str == end_ch)) {
            _UPDATE_PARSE_OFFSET(1);
            --parse_ptr->parser.index;
            jkey = parse_ptr->parser.array + parse_ptr->parser.index;
            value->vcmd = JSON_SAX_FINISH;
            parse_ptr->ret = parse_ptr->cb(&parse_ptr->parser);
            memset(value, 0, sizeof(*value));
            if (jkey->info.alloced) {
                json_free(jkey->str);
            }
            memset(jkey, 0, sizeof(*jkey));
            if (unlikely(parse_ptr->ret == JSON_SAX_PARSE_STOP)) {
                --parse_ptr->parser.index;
                goto end;
            }

            if (likely(parse_ptr->parser.index > 0)) {
                parent = parse_ptr->parser.array + parse_ptr->parser.index - 1;
                goto next4;
            }
        } else {
            JsonPareseErr("invalid object or array!");
            goto err;
        }
    }

    parse_ptr->parser.index = -1;
end:
    value->vcmd = JSON_SAX_FINISH;
    for (i =parse_ptr->parser.index; i >= 0; --i) {
        parse_ptr->ret = parse_ptr->cb(&parse_ptr->parser);
        if (parse_ptr->parser.array[i].info.alloced) {
            json_free(parse_ptr->parser.array[i].str);
        }
    }
    json_free(parse_ptr->parser.array);
    memset(&parse_ptr->parser, 0, sizeof(parse_ptr->parser));

    return 0;
err:
    if (parse_ptr->parser.array) {
        for (i = 0; i <= parse_ptr->parser.index; ++i) {
            if (parse_ptr->parser.array[i].info.alloced) {
                json_free(parse_ptr->parser.array[i].str);
            }
        }
        json_free(parse_ptr->parser.array);
    }
    memset(&parse_ptr->parser, 0, sizeof(parse_ptr->parser));
    return -1;
}

int json_sax_parse_common(json_sax_parse_choice_t *choice)
{
    int ret = -1;
    json_parse_t parse_val = {0};

    parse_val.read_size = choice->read_size ? choice->read_size : JSON_PARSE_READ_SIZE_DEF;
    parse_val.mem = &s_invalid_json_mem;
    parse_val.fd = -1;
    if (choice->path) {
        if ((parse_val.fd = open(choice->path, O_RDONLY|O_BINARY)) < 0) {
            JsonErr("open(%s) failed!\n", choice->path);
            return -1;
        }
        parse_val.skip_blank = _skip_blank;
    } else {
        parse_val.str = choice->str;
        parse_val.size = choice->str_len ? choice->str_len : strlen(choice->str);
        parse_val.skip_blank = _skip_blank_rapid;
    }
    parse_val.parse_string = _json_sax_parse_string;
    parse_val.cb = choice->cb;
    parse_val.bin_mgr = NULL;

#if !JSON_PARSE_SINGLE_VALUE
    parse_val.skip_blank(&parse_val);
    if (parse_val.str[parse_val.offset] != '{' && parse_val.str[parse_val.offset] != '[') {
        JsonErr("The first object isn't object or array!\n");
        goto end;
    }
#endif

    ret = _json_sax_parse_value(&parse_val);
#if !JSON_PARSE_FINISHED_CHAR
    if (ret == 0) {
        parse_val.skip_blank(&parse_val);
        if (parse_val.str[parse_val.offset]) {
            JsonErr("Extra trailing characters!\n%s\n", parse_val.str + parse_val.offset);
            ret = -1;
        }
    }
#endif

#if !JSON_PARSE_SINGLE_VALUE
end:
#endif
    if (choice->path) {
        if (parse_val.str)
            json_free(parse_val.str);
        if (parse_val.fd >= 0)
            close(parse_val.fd);
    }

    return ret;
}
#endif
