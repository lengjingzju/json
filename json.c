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
/* Enabling it improves performance on both gcc and MSVC */
#define JSON_MANUAL_LOOP_UNFOLD         1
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

/* Syntax/literal boundary: whether the parser accepts the '\\0' escape
 * that json_str_to_escaped() emits for an embedded NUL byte.
 * Keep it in sync with the print side so parse-print-parse round-trips work;
 * set it to 0 to restore the old strict behavior (reject '\\0'). */
#ifndef JSON_PARSE_NUL_ESCAPE
#define JSON_PARSE_NUL_ESCAPE           1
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

/* Whether to allow printing special char to UTF16 */
#ifndef JSON_PRINT_UTF16_SUPPORT
#define JSON_PRINT_UTF16_SUPPORT        0
#endif

/**************** debug ****************/

/* error print */
#ifndef JSON_ERROR_PRINT_ENABLE
#define JSON_ERROR_PRINT_ENABLE         0
#endif

#if JSON_ERROR_PRINT_ENABLE
#define JsonErr(fmt, ...)       do {                                \
    printf("[JsonErr][%s:%d] ", __func__, __LINE__);                \
    printf(fmt, ##__VA_ARGS__);                                     \
} while(0)

#define JsonParseErr(p, o, s)   do {                                \
    if ((p)->str) {                                                 \
        char ptmp[32] = {0};                                        \
        strncpy(ptmp, (p)->str + (o), 31);                          \
        JsonErr("====%s====\n%s\n", s, ptmp);                       \
    } else {                                                        \
        JsonErr("%s\n", s);                                         \
    }                                                               \
} while(0)

#else
#define JsonErr(fmt, ...)       do {} while(0)
#define JsonParseErr(p, o, s)   do {} while(0)
#endif

/**************** gcc builtin ****************/

#if defined(__GNUC__) || defined(__clang__)
#define UNUSED_ATTR                     __attribute__((unused))
#define FALLTHROUGH_ATTR                __attribute__((fallthrough))
#define INLINE_ATTR                     __attribute__((always_inline))
#define NOINLINE_ATTR                   __attribute__((noinline))
#define likely(cond)                    __builtin_expect(!!(cond), 1)
#define unlikely(cond)                  __builtin_expect(!!(cond), 0)
#else
#define UNUSED_ATTR
#define FALLTHROUGH_ATTR
#define INLINE_ATTR
#define NOINLINE_ATTR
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
            case '\0': ch = escape_utf16 ? 1 : '0' ; break;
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
        48 , 0  , 0  , 0  , 0  , 0  , 0  , 0  , 98 , 116, 110, 118, 102, 114, 0  , 0  ,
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

int json_str_to_escaped(char *dst, const char *src, uint32_t len)
{
    char *cur = dst;
    const unsigned char *str = (const unsigned char *)src;
    const unsigned char *bak = str;
    const unsigned char *end = str + len;
    unsigned char c = '\0', ch = '\0';
    size_t size = 0;

loop:
#if JSON_MANUAL_LOOP_UNFOLD
    for ( ; end - str >= 8; str += 8) {
        if (unlikely(_is_escape_char(str[0]))) {           goto next; }
        if (unlikely(_is_escape_char(str[1]))) { str += 1; goto next; }
        if (unlikely(_is_escape_char(str[2]))) { str += 2; goto next; }
        if (unlikely(_is_escape_char(str[3]))) { str += 3; goto next; }
        if (unlikely(_is_escape_char(str[4]))) { str += 4; goto next; }
        if (unlikely(_is_escape_char(str[5]))) { str += 5; goto next; }
        if (unlikely(_is_escape_char(str[6]))) { str += 6; goto next; }
        if (unlikely(_is_escape_char(str[7]))) { str += 7; goto next; }
    }
#endif
    for ( ; str < end; ++str) {
        if (unlikely(_is_escape_char(*str))) goto next;
    }

    size = str - bak;
    memcpy(cur, bak, size);
    cur += size;
    *cur = '\0';
    return (int)(cur - dst);

next:
    c = *str;
    ch = _is_escape_char(c);

    size = str - bak;
    memcpy(cur, bak, size);
    cur += size;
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
    ++str;
    bak = str;
    goto loop;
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

int json_escaped_to_str(char *dst, const char *str, uint32_t len)
{
    char *cur = dst;
    const char *last = str, *end = str + len;
    int size = 0, seq_len = 0;

    while (str < end) {
        if (unlikely(*str++ == '\\')) {
            size = (int)(str - last - 1);
            memcpy(cur, last, size);
            cur += size;

            switch ((*str++)) {
            case 'b' : *cur++ = '\b'; break;
            case 'f' : *cur++ = '\f'; break;
            case 'n' : *cur++ = '\n'; break;
            case 'r' : *cur++ = '\r'; break;
            case 't' : *cur++ = '\t'; break;
            case 'v' : *cur++ = '\v'; break;
            case '\"': *cur++ = '\"'; break;
            case '\'': *cur++ = '\''; break;
            case '\\': *cur++ = '\\'; break;
            case '/' : *cur++ = '/' ; break;
#if JSON_PARSE_NUL_ESCAPE
            case '0' : *cur++ = '\0'; break;
#endif
#if JSON_PARSE_SPECIAL_CHAR
            case '\r': if (*str == '\n') ++str; break;
            case '\n': break;
#endif
            case 'u' :
                str -= 2;
                if (unlikely((seq_len = utf16_literal_to_utf8((unsigned char*)str,
                    (unsigned char*)end, (unsigned char**)&cur)) == 0)) {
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
    memcpy(cur, last, size);
    cur += size;
    *cur = '\0';
    return (int)(cur - dst);
}

int json_escaped_mv_str(char *str, uint32_t len)
{
    char *cur = str;
    const char *bak = str, *last = str, *end = str + len;
    int size = 0, seq_len = 0;

    while (str < end) {
        if (unlikely(*str++ == '\\')) {
            size = (int)(str - last - 1);
            memmove(cur, last, size);
            cur += size;

            switch ((*str++)) {
            case 'b' : *cur++ = '\b'; break;
            case 'f' : *cur++ = '\f'; break;
            case 'n' : *cur++ = '\n'; break;
            case 'r' : *cur++ = '\r'; break;
            case 't' : *cur++ = '\t'; break;
            case 'v' : *cur++ = '\v'; break;
            case '\"': *cur++ = '\"'; break;
            case '\'': *cur++ = '\''; break;
            case '\\': *cur++ = '\\'; break;
            case '/' : *cur++ = '/' ; break;
#if JSON_PARSE_NUL_ESCAPE
            case '0' : *cur++ = '\0'; break;
#endif
#if JSON_PARSE_SPECIAL_CHAR
            case '\r': if (*str == '\n') ++str; break;
            case '\n': break;
#endif
            case 'u' :
                str -= 2;
                if (unlikely((seq_len = utf16_literal_to_utf8((unsigned char*)str,
                    (unsigned char*)end, (unsigned char**)&cur)) == 0)) {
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
    memmove(cur, last, size);
    cur += size;
    *cur = '\0';
    return (int)(cur - bak);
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

static inline void _get_number_value(json_type_t jtype, json_number_t *num,
    json_type_t type, void *value)
{
#define _get_number(jtype, vnum, etype, val) do {                           \
    switch (jtype) {                                                        \
    case JSON_BOOL:   *(etype *)val = (etype)vnum->vbool;   break;          \
    case JSON_INT:    *(etype *)val = (etype)vnum->vint;    break;          \
    case JSON_HEX:    *(etype *)val = (etype)vnum->vhex;    break;          \
    case JSON_LINT:   *(etype *)val = (etype)vnum->vlint;   break;          \
    case JSON_LHEX:   *(etype *)val = (etype)vnum->vlhex;   break;          \
    case JSON_DOUBLE: *(etype *)val = (etype)vnum->vdbl;    break;          \
    default: *(etype *)val = (etype)0; JsonErr("wrong type!\n"); break;     \
    }                                                                       \
} while(0)

    switch (type) {
    case JSON_BOOL:   _get_number(jtype, num, bool, value);       break;
    case JSON_INT:    _get_number(jtype, num, int32_t, value);    break;
    case JSON_HEX:    _get_number(jtype, num, uint32_t, value);   break;
    case JSON_LINT:   _get_number(jtype, num, int64_t, value);    break;
    case JSON_LHEX:   _get_number(jtype, num, uint64_t, value);   break;
    case JSON_DOUBLE: _get_number(jtype, num, double, value);     break;
    default:          JsonErr("wrong type!\n");                   break;
    }
}

int json_get_number_value(json_object *json, json_type_t type, void *value)
{
    _get_number_value((json_type_t)json->ikey.type, &json->value.vnum, type, value);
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
            json_object_items_sort(items);
        }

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
            size += (uint32_t)item->size;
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

/**************** json RAW editor APIs / RAW 模式半可编辑接口 ****************/

#if JSON_RAW_APIS_SUPPORT

#define RJSON_SET4(obj, t, p, e, v) ((obj)->keyval = (uint32_t)(t) | ((uint32_t)(p) << 4) | ((uint32_t)(e) << 5) | ((uint32_t)(v) << 6))
#define RJSON_SET3(obj, t,    e, v) ((obj)->keyval = (uint32_t)(t) | ((uint32_t)(e) << 5) | ((uint32_t)(v) << 6))
#define RJSON_SET2(obj, t,       v) ((obj)->keyval = (uint32_t)(t) | ((uint32_t)(v) << 6))

void rjson_dom_free(rjson_dom_t *dom)
{
    if (!dom)
        return;
    if (dom->ptr) {
        json_free(dom->ptr);
        dom->ptr = NULL;
    }
    dom->offset = 0;

    rjson_mem_t *extra = &dom->mems[1];
    if (extra->str) {
        json_free(extra->str);
        extra->str = NULL;
    }
    extra->offset = 0;
}

static char *_rjson_extra_reserve(rjson_dom_t *dom, uint32_t need)
{
    rjson_mem_t *extra = &dom->mems[1];
    uint32_t size = extra->size + (extra->size >> 1);

    if (unlikely(size < extra->offset + need)) {
        size = extra->offset + need + JSON_POOL_MEM_SIZE_DEF;
    }

    char *new_str = (char *)json_realloc(extra->str, size);
    if (unlikely(!new_str)) {
        JsonErr("malloc failed!\n");
        return NULL;
    }
    extra->str = new_str;
    extra->size = size;
    return extra->str + extra->offset;
}

/* Budget for bytes that an edited value can emit WITHOUT being a content
 * slice: the worst cases are an equal literal ("false" + ',' = 6, i.e. +4
 * over the 2-byte baseline "0,") and a regenerated BINARY header
 * ('<' + 8 digits + ':' + '>' + ',' = 12, i.e. +10 over the baseline).
 * Reserve 6 extra bytes per edit in mems[1].offset (instead of only the
 * trailing NUL), so that
 * the one-shot bound L0 + E + 4N + 128 stays strict: the 4N term covers
 * the worst equal-literal edit ("0" -> "false", net +4), while these 6 bytes
 * cover the remaining excess of a regenerated BINARY header.
 */
#define RJSON_BINARY_EDIT_BUDGET    5

static int _rjson_extra_strdup(rjson_dom_t *dom, rjson_object *json,
    const char *buf, uint32_t len, uint32_t extra_len)
{
    rjson_mem_t *extra = &dom->mems[1];
    char *dst = NULL;

    if (unlikely(!extra->str || extra->offset + len + extra_len + 1 > extra->size)) {
        dst = _rjson_extra_reserve(dom, len + extra_len + 1);
        if (!dst) {
            JsonErr("malloc failed!\n");
            return -1;
        }
    } else {
        dst = extra->str + extra->offset;
    }

    memcpy(dst, buf, len);
    dst[len] = '\0';

    RJSON_PROVIDED_SET(json, 1);
    RJSON_VALUE_SET(json, len);
    json->offset = extra->offset;
    extra->offset += len + extra_len + 1;
    return 0;
}

int rjson_string_info_get(const char *str, json_strinfo_t *pinfo)
{
    json_strinfo_t info;
    uint32_t i = 0, escaped = 0;
    int ret = 0;

    memset(&info, 0, sizeof(info));

    if (str) {
        for (i = 0; str[i]; ++i) {
            switch (str[i]) {
            case '\\':
                escaped = 1;
                if (!str[i + 1])
                    ret = -1;
                else
                    ++i;
                break;
            case '\"':
                escaped = 1;
                ret = -1;
                break;
            default:
#if JSON_PRINT_UTF16_SUPPORT
                if ((unsigned char)str[i] < ' ') {
                    escaped = 1;
                    ret = -1;
                }
#endif
                break;
            }
        }
        info.escaped = escaped;
        info.len = i;
    }

    pinfo->escaped = info.escaped;
    pinfo->len = info.len;

    return ret;
}

uint32_t rjson_string_hash_code(json_string_t *jstr)
{
    if (!jstr->info.len)
        rjson_string_info_get(jstr->str, &jstr->info);
    return _string_hash_code(jstr->str, jstr->info.len);
}

int rjson_set_tape_string(rjson_dom_t *dom, rjson_object *json, const char *str)
{
    json_type_t type = (json_type_t)RJSON_TYPE_GET(json);
    if (type != JSON_STRING && type != JSON_KEY) {
        return -1;
    }
    json_strinfo_t info = {0};
    info = json_string_info_get(str, &info);

    uint32_t len = info.len;
    uint32_t alloced = len;
    if (info.escaped) {
#if JSON_PRINT_UTF16_SUPPORT
        alloced = (len << 2) + (len << 1) + 1;
#else
        alloced = (len << 1) + 1;
#endif
    }

    rjson_mem_t *extra = &dom->mems[1];
    char *dst = NULL;

    if (unlikely(!extra->str || extra->offset + alloced + 1 > extra->size)) {
        dst = _rjson_extra_reserve(dom, alloced + 1);
        if (!dst) {
            JsonErr("malloc failed!\n");
            return -1;
        }
    } else {
        dst = extra->str + extra->offset;
    }

    if (info.escaped) {
        len = (uint32_t)json_str_to_escaped(dst, str, len);
    } else {
        memcpy(dst, str, len);
    }
    dst[len] = '\0';

    RJSON_SET4(json, type, 1, info.escaped, len);
    json->offset = extra->offset;
    extra->offset += len + 1;
    return 0;
}

int rjson_set_key(rjson_dom_t *dom, rjson_object *json, json_string_t *jkey)
{
    if (json == dom->ptr) {
        return -1;
    }
    --json;
    if (RJSON_TYPE_GET(json) != JSON_KEY) {
        return -1;
    }
    if (!jkey->info.len) {
        if (rjson_string_info_get(jkey->str, &jkey->info) < 0)
            return -1;
    }

    uint32_t len = jkey->info.len;
    if (len) {
        if (_rjson_extra_strdup(dom, json, jkey->str, len, 0) < 0)
            return -1;
        RJSON_ESCAPED_SET(json, jkey->info.escaped);
    } else {
        RJSON_VALUE_SET(json, 0);
        RJSON_ESCAPED_SET(json, 0);
        json->offset = 0;
    }

    return 0;
}

int rjson_set_string_value(rjson_dom_t *dom, rjson_object *json, json_string_t *jstr)
{
    if (RJSON_TYPE_GET(json) != JSON_STRING) {
        return -1;
    }
    if (!jstr->info.len) {
        if (rjson_string_info_get(jstr->str, &jstr->info) < 0)
            return -1;
    }

    uint32_t len = jstr->info.len;
    if (len) {
        if (_rjson_extra_strdup(dom, json, jstr->str, len, 0) < 0)
            return -1;
        RJSON_ESCAPED_SET(json, jstr->info.escaped);
    } else {
        RJSON_VALUE_SET(json, 0);
        RJSON_ESCAPED_SET(json, 0);
        json->offset = 0;
    }

    return 0;
}

int rjson_set_binary_value(rjson_dom_t *dom, rjson_object *json, json_binary_t *jbin)
{
    if (RJSON_TYPE_GET(json) != JSON_BINARY) {
        return -1;
    }

    uint32_t len = jbin->info.len;
    if (len) {
        if (_rjson_extra_strdup(dom, json, (char *)jbin->bin, len, RJSON_BINARY_EDIT_BUDGET) < 0)
            return -1;
    } else {
        RJSON_VALUE_SET(json, 0);
        json->offset = 0;
    }

    return 0;
}

int rjson_get_number_value(rjson_dom_t *dom, rjson_object *json, json_type_t type, void *value)
{
    json_type_t val_type = (json_type_t)RJSON_TYPE_GET(json);
    uint32_t val_escaped = RJSON_ESCAPED_GET(json);
    uint32_t val_value = RJSON_VALUE_GET(json);
    const char *val_str = dom->mems[RJSON_PROVIDED_GET(json)].str + json->offset;
    json_number_t vnum;

    switch (val_type) {
    case JSON_RNUM:
        if (likely(!val_escaped)) {
            jnum_parse_num(val_str, (jnum_type_t *)&val_type, (jnum_value_t *)&vnum);
            if (unlikely(val_type == JSON_NULL)) {
                JsonErr("Not number!\n");
                break;
            }
        } else {
            val_type = JSON_DOUBLE;
            switch (val_value) {
            case JNUM_NAN: vnum.vlhex = 0x7FF0000000000001; break;
            case JNUM_INF: vnum.vlhex = 0x7FF0000000000000; break;
            case JNUM_NINF: vnum.vlhex = 0xFFF0000000000000; break;
            default: break;
            }
        }
        break;

    case JSON_BOOL:
        vnum.vbool = val_value != 0;
        break;
    default:
        break;
    }
    _get_number_value(val_type, &vnum, type, value);
    return val_type == type ? 0 : val_type;
}

int rjson_set_number_value(rjson_dom_t *dom, rjson_object *json, json_type_t type, void *value)
{
    json_type_t val_type = (json_type_t)RJSON_TYPE_GET(json);
    if (val_type != JSON_RNUM && val_type != JSON_BOOL) {
        JsonErr("wrong type!\n");
        return -1;
    }

    double d;
    uint64_t bits = 0;
    uint32_t len = 0;
    char buf[64];

    switch (type) {
    case JSON_BOOL:
        RJSON_SET2(json, JSON_BOOL, *(bool *)value != 0);
        break;
    case JSON_INT:
        len = (uint32_t)jnum_itoa(*(int32_t *)value, buf);
        break;
    case JSON_HEX:
        len = (uint32_t)jnum_htoa(*(uint32_t *)value, buf);
        break;
    case JSON_LINT:
        len = (uint32_t)jnum_ltoa(*(int64_t *)value, buf);
        break;
    case JSON_LHEX:
        len = (uint32_t)jnum_lhtoa(*(uint64_t *)value, buf);
        break;
    case JSON_DOUBLE:
        d = *(double *)value;
        memcpy(&bits, &d, sizeof(bits));
        if ((bits & 0x7ff0000000000000ull) == 0x7ff0000000000000ull) {
            uint32_t flag = (bits & 0x000fffffffffffffull) ? JNUM_NAN : ((bits >> 63) ? JNUM_NINF : JNUM_INF);
            RJSON_SET3(json, JSON_RNUM, 1, flag);
        } else {
            len = (uint32_t)json_dtoa(d, buf);
        }
        break;
    default:
        return -1;
    }

    if (len) {
        if (_rjson_extra_strdup(dom, json, buf, len, 0) < 0)
            return -1;
        RJSON_TYPE_SET(json, JSON_RNUM);
        RJSON_ESCAPED_SET(json, 0);
    }

    return 0;
}

rjson_object *rjson_get_array_item(rjson_dom_t *dom, rjson_object *json, int seq, rjson_object **prev)
{
    if (RJSON_TYPE_GET(json) != JSON_ARRAY) {
        return NULL;
    }

    if (!!prev && !!(*prev)) {
        rjson_object *item = *prev;
        uint32_t type = RJSON_TYPE_GET(item);
        rjson_object *next = (type == JSON_ARRAY || type == JSON_OBJECT) ? (dom->ptr + item->offset) : (item + 1);
        return ((uint32_t)(next - dom->ptr) < json->offset) ? next : NULL;
    }

    if (seq < 0 || (int)RJSON_VALUE_GET(json) <= seq) {
        return NULL;
    }

    rjson_object *item = json + 1, *pitem = NULL;
    int count = 0;
    do {
        if (count++ == seq) {
            if (prev)
                *prev = pitem;
            return item;
        }
        uint32_t type = RJSON_TYPE_GET(item);
        pitem = item;
        item = (type == JSON_ARRAY || type == JSON_OBJECT) ? (dom->ptr + item->offset) : (item + 1);
    } while (1);
}

rjson_object *rjson_get_object_item(rjson_dom_t *dom, rjson_object *json,
    const char *key, rjson_object **prev)
{
    if (RJSON_TYPE_GET(json) != JSON_OBJECT) {
        return NULL;
    }

    uint32_t klen = (key && key[0]) ? (uint32_t)strlen(key) : 0;
    uint32_t end = json->offset;

    if (!!prev && !!(*prev)) {
        rjson_object *item = *prev;
        uint32_t type = RJSON_TYPE_GET(item);
        uint32_t idx = (type == JSON_ARRAY || type == JSON_OBJECT) ? (item->offset) : (uint32_t)(item - dom->ptr + 1);
        if (idx < end) {
            item = dom->ptr + idx;
            const char *str = dom->mems[RJSON_PROVIDED_GET(item)].str + item->offset;
            if (RJSON_VALUE_GET(item) == klen) {
                if (klen == 0 || memcmp(key, str, klen) == 0) {
                    return item + 1;
                }
            }
        }
    }

    rjson_object *item = json + 1, *pitem = NULL;
    uint32_t idx = (uint32_t)(item - dom->ptr);
    while (idx < end) {
        const char *str = dom->mems[RJSON_PROVIDED_GET(item)].str + item->offset;
        if (RJSON_VALUE_GET(item) == klen) {
            if (klen == 0 || memcmp(key, str, klen) == 0) {
                if (prev)
                    *prev = pitem;
                return item + 1;
            }
        }
        ++item;
        uint32_t type = RJSON_TYPE_GET(item);
        pitem = item;
        item = (type == JSON_ARRAY || type == JSON_OBJECT) ? (dom->ptr + item->offset) : (item + 1);
        idx = (uint32_t)(item - dom->ptr);
    }

    return NULL;
}

rjson_object *rjson_search_object_item(rjson_dom_t *dom, rjson_items_t *items,
    json_string_t *jkey, uint32_t hash)
{
    int left = 0, right = 0, middle = 0, i = 0, count = 0;
    rjson_object *json = NULL;
    const char *str = NULL;
    if (!hash)
        hash = rjson_string_hash_code(jkey);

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
                    json = items->items[i].json - 1;
                    str = dom->mems[RJSON_PROVIDED_GET(json)].str + json->offset;
                    if (jkey->info.len == RJSON_VALUE_GET(json) && memcmp(jkey->str, str, jkey->info.len) == 0)
                        return json + 1;
                }
                for (i = middle - 1; i >= 0; --i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json - 1;
                    str = dom->mems[RJSON_PROVIDED_GET(json)].str + json->offset;
                    if (jkey->info.len == RJSON_VALUE_GET(json) && memcmp(jkey->str, str, jkey->info.len) == 0)
                        return json + 1;
                }
            } else {
                for (i = middle; i < count; ++i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json - 1;
                    if (!RJSON_VALUE_GET(json))
                        return json + 1;
                }
                for (i = middle - 1; i >= 0; --i) {
                    if (hash != items->items[i].hash)
                        break;
                    json = items->items[i].json - 1;
                    if (!RJSON_VALUE_GET(json))
                        return json + 1;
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

static int _rjson_hash_cmp(const void *a, const void *b)
{
    uint32_t ha = ((const rjson_item_t *)a)->hash;
    uint32_t hb = ((const rjson_item_t *)b)->hash;
    return (ha > hb) - (ha < hb);
}

static inline void rjson_object_items_sort(rjson_items_t *items)
{
    items->conflicted = 0;
    if (items->count > 1) {
        uint32_t i = 0;
        qsort(items->items, items->count, sizeof(rjson_item_t), _rjson_hash_cmp);
        for (i = 1; i < items->count; ++i) {
            if (items->items[i-1].hash == items->items[i].hash) {
                items->conflicted = 1;
                break;
            }
        }
    }
}

void rjson_free_items(rjson_items_t *items)
{
    if (items->items)
        json_free(items->items);
    items->items = NULL;
    items->conflicted = 0;
    items->total = 0;
    items->count = 0;
}

int rjson_get_items(rjson_dom_t *dom, rjson_object *json, rjson_items_t *items)
{
    uint32_t type = RJSON_TYPE_GET(json);
    items->count = 0;
    items->conflicted = 0;

    if (type == JSON_ARRAY) {
        uint32_t end = json->offset;
        rjson_object *item = json + 1;
        uint32_t idx = (uint32_t)(item - dom->ptr);

        /* Walk the tape: a container item stores the index right after its
         * closing bracket in `offset`, so it can be skipped in O(1). */
        while (idx < end) {
            if (items->count == items->total) {
                items->total += JSON_ITEM_NUM_PLUS_DEF;
                rjson_item_t *new_items = (rjson_item_t *)json_realloc(items->items, items->total * sizeof(rjson_item_t));
                if (new_items) {
                    items->items = new_items;
                } else {
                    JsonErr("malloc failed!\n");
                    json_free(items->items);
                    items->items = NULL;
                    goto err;
                }
            }
            items->items[items->count].hash = 0;
            items->items[items->count++].json = item;

            uint32_t t = RJSON_TYPE_GET(item);
            item = (t == JSON_ARRAY || t == JSON_OBJECT) ? (dom->ptr + item->offset) : (item + 1);
            idx = (uint32_t)(item - dom->ptr);
        }
        return 0;
    }

    if (type == JSON_OBJECT) {
        uint32_t end = json->offset;
        rjson_object *item = json + 1;
        uint32_t idx = (uint32_t)(item - dom->ptr);

        while (idx < end) {
            if (items->count == items->total) {
                items->total += JSON_ITEM_NUM_PLUS_DEF;
                rjson_item_t *new_items = (rjson_item_t *)json_realloc(items->items, items->total * sizeof(rjson_item_t));
                if (new_items) {
                    items->items = new_items;
                } else {
                    JsonErr("malloc failed!\n");
                    json_free(items->items);
                    items->items = NULL;
                    goto err;
                }
            }
            const char *str = dom->mems[RJSON_PROVIDED_GET(item)].str + item->offset;
            uint32_t len = RJSON_VALUE_GET(item);
            items->items[items->count].hash = _string_hash_code(str, len);
            items->items[items->count++].json = item + 1;

            ++item; /* JSON_KEY item -> its value item */
            uint32_t t = RJSON_TYPE_GET(item);
            item = (t == JSON_ARRAY || t == JSON_OBJECT) ? (dom->ptr + item->offset) : (item + 1);
            idx = (uint32_t)(item - dom->ptr);
        }
        rjson_object_items_sort(items);
        return 0;
    }

    return -1;
err:
    rjson_free_items(items);
    return -1;
}
#endif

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
    char *cur = NULL;
    int ret = 0;
    size_t len = info->len;

    size_t alloced = 0;
#if JSON_PRINT_UTF16_SUPPORT
    alloced = (len << 2) + (len << 1) + 3 + addi_size;
#else
    alloced = (len << 1) + 3 + addi_size;
#endif
    _PRINT_PTR_REALLOC(alloced);
    cur = print_ptr->cur;

    *cur++ = '\"';
    ret = json_str_to_escaped(cur, val, (uint32_t)len);
    if (ret < 0) {
        goto err;
    }
    cur += ret;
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
    cur += jnum_itoa((int32_t)len, cur);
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

NOINLINE_ATTR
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

NOINLINE_ATTR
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

#if JSON_RAW_APIS_SUPPORT

static uint32_t *_rjson_item_array_realloc(uint32_t *item_array, uint32_t *stack_array, int item_total)
{
    if (item_array == stack_array) {
        item_array = (uint32_t *)json_malloc(sizeof(uint32_t) * item_total);
        if (likely(item_array)) {
            memcpy(item_array, stack_array, sizeof(uint32_t) * JSON_ITEM_NUM_PLUS_DEF);
        } else {
            JsonErr("malloc failed!\n");
        }
    } else {
        uint32_t *new_array = (uint32_t *)json_realloc(item_array, sizeof(uint32_t) * item_total);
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

NOINLINE_ATTR
static int _rjson_print_format(json_print_t *print_ptr, const rjson_dom_t *dom)
{
    uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF];
    uint32_t *item_array = stack_array;
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    rjson_object *dom_ptr = dom->ptr;
    uint32_t dom_cnt = 0;
    size_t need_size = 0, extra_size = 128;
    char *cur = print_ptr->cur;
    char *end = print_ptr->ptr + print_ptr->size;

    rjson_object *key_item = NULL, *val_item = NULL, *parent_item = NULL;
    const char *key_str = NULL, *val_str = NULL;
    uint32_t key_type = 0, key_value = 0;
    uint32_t val_type = 0, val_escaped = 0, val_value = 0, val_offset = 0;
    uint32_t parent_type = 0, parent = 0, parent_end = 0;
    uint32_t last_type = 0;
    bool is_first = false;

    while (1) {
        key_item = dom_ptr + dom_cnt++;
        key_type = RJSON_TYPE_GET(key_item);

        if (key_type == JSON_KEY) {
            key_value = RJSON_VALUE_GET(key_item);
            key_str = dom->mems[RJSON_PROVIDED_GET(key_item)].str + key_item->offset;
            val_item = dom_ptr + dom_cnt++;
            val_type = RJSON_TYPE_GET(val_item);
        } else {
            key_value = 0;
            key_str = NULL;
            val_item = key_item;
            val_type = key_type;
        }
        val_escaped = RJSON_ESCAPED_GET(val_item);
        val_value = RJSON_VALUE_GET(val_item);
        val_offset = val_item->offset;
        val_str = dom->mems[RJSON_PROVIDED_GET(val_item)].str + val_offset;

        /* need_size = key_value + val_value + 128 + (item_depth + 2) * (item_depth + 2); */
        need_size = key_value + val_value + extra_size;
        if (unlikely((uint32_t)(end - cur) < need_size)) {
            print_ptr->size = print_ptr->size * 3 / 2;
            size_t used = cur - print_ptr->ptr;
            if (print_ptr->size < used + need_size)
                print_ptr->size = used + need_size + print_ptr->plus_size;
            char *new_ptr = (char *)json_realloc(print_ptr->ptr, print_ptr->size);
            if (unlikely(!new_ptr))
                goto err;
            print_ptr->ptr = new_ptr;
            print_ptr->cur = new_ptr + used;
            cur = print_ptr->cur;
            end = new_ptr + print_ptr->size;
        }

        if (item_depth >= 0) {
            uint32_t depth = (uint32_t)(item_depth + 1);

            if (parent_type == JSON_OBJECT) {
                *cur++ = '\n';
                memset(cur, '\t', depth);
                cur += depth;
            } else if (!is_first) {
                if (val_type == JSON_ARRAY) {
                    *cur++ = '\n';
                    memset(cur, '\t', depth);
                    cur += depth;
                } else {
                    *cur++ = ' ';
                }
            } else if (val_type == JSON_OBJECT || val_type == JSON_ARRAY) {
                *cur++ = '\n';
                memset(cur, '\t', depth);
                cur += depth;
            }
        }
        is_first = false;

        if (key_type == JSON_KEY) {
            if (key_value) {
                *cur++ = '"';
                memcpy(cur, key_str, key_value);
                cur += key_value;
                memcpy(cur, "\":\t", 3);
                cur += 3;
            } else {
                memcpy(cur, "\"\":\t", 4);
                cur += 4;
            }
        }

        switch (val_type) {
        case JSON_ARRAY:
        case JSON_OBJECT:
            if (val_offset == dom_cnt) {
                memcpy(cur, (val_type == JSON_ARRAY) ? "[]" : "{}", 2);
                cur += 2;
                break;
            }

            *cur++ = (val_type == JSON_ARRAY) ? '[' : '{';
            if (unlikely(item_depth >= item_total - 1)) {
                item_total += JSON_ITEM_NUM_PLUS_DEF;
                item_array = _rjson_item_array_realloc(item_array, stack_array, item_total);
                if (!item_array) {
                    goto err;
                }
            }

            parent = dom_cnt - 1;
            parent_type = val_type;
            parent_end = val_offset;
            item_array[++item_depth] = parent;
            /* (item_depth + 2)^^2 - (item_depth - 1 + 2)^^2 */
            extra_size += (item_depth << 1) + 3;
            is_first = true;
            continue;

        case JSON_STRING:
            if (val_value) {
                *cur++ = '"';
                memcpy(cur, val_str, val_value);
                cur += val_value;
                *cur++ = '"';
            } else {
                memcpy(cur, "\"\"", 2);
                cur += 2;
            }
            break;

        case JSON_BINARY:
            if (val_value) {
                *cur++ = '<';
                cur += jnum_itoa(val_value, cur);
                *cur++ = ':';
                memcpy(cur, val_str, val_value);
                cur += val_value;
                *cur++ = '>';
            } else {
                memcpy(cur, "<0:>", 4);
                cur += 4;
            }
            break;

        case JSON_RNUM:
            if (likely(!val_escaped)) {
                memcpy(cur, val_str, val_value);
                cur += val_value;
            } else {
                switch (val_value) {
                case JNUM_NAN:  memcpy(cur, "nan", 4);  cur += 3; break;
                case JNUM_INF:  memcpy(cur, "inf", 4);  cur += 3; break;
                case JNUM_NINF: memcpy(cur, "-inf", 4); cur += 4; break;
                default: goto err;
                }
            }
            break;

        case JSON_BOOL:
            if (val_value) {
                memcpy(cur, "true", 4);
                cur += 4;
            } else {
                memcpy(cur, "false", 5);
                cur += 5;
            }
            break;

        case JSON_NULL:
            memcpy(cur, "null", 4);
            cur += 4;
            break;

        default:
            goto err;
        }

        last_type = val_type;
        if (item_depth >= 0) {
next:
            if (dom_cnt == parent_end) {
                if ((parent_type == JSON_OBJECT ||
                    last_type == JSON_OBJECT || last_type == JSON_ARRAY)) {
                    *cur++ = '\n';
                    memset(cur, '\t', (size_t)item_depth);
                    cur += item_depth;
                }
                *cur++ = (parent_type == JSON_ARRAY) ? ']' : '}';
                last_type = parent_type;
                if (item_depth > 0) {
                    parent = item_array[--item_depth];
                    parent_item = dom_ptr + parent;
                    parent_type = RJSON_TYPE_GET(parent_item);
                    parent_end = parent_item->offset;
                    /* (item_depth + 2 + 1)^^2 - (item_depth + 2)^^2 */
                    extra_size -= (item_depth << 1) + 5;
                    goto next;
                } else {
                    goto end;
                }
            } else {
                *cur++ = ',';
            }
        } else {
            goto end;
        }
    }

end:
    print_ptr->cur = cur;
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return 0;
err:
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return -1;
}

NOINLINE_ATTR
static int _rjson_print_unformat(json_print_t *print_ptr, const rjson_dom_t *dom)
{
    uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF];
    uint32_t *item_array = stack_array;
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    rjson_object *dom_ptr = dom->ptr;
    uint32_t dom_cnt = 0;
    char *cur = print_ptr->cur;

    rjson_object *key_item = NULL, *val_item = NULL, *parent_item = NULL;
    const char *key_str = NULL, *val_str = NULL;
    uint32_t key_type = 0, key_value = 0;
    uint32_t val_type = 0, val_escaped = 0, val_value = 0, val_offset = 0;
    uint32_t parent_type = 0, parent = 0, parent_end = 0;

    while (1) {
        key_item = dom_ptr + dom_cnt++;
        key_type = RJSON_TYPE_GET(key_item);

        if (key_type == JSON_KEY) {
            key_value = RJSON_VALUE_GET(key_item);
            key_str = dom->mems[RJSON_PROVIDED_GET(key_item)].str + key_item->offset;
            val_item = dom_ptr + dom_cnt++;
            val_type = RJSON_TYPE_GET(val_item);
        } else {
            key_value = 0;
            key_str = NULL;
            val_item = key_item;
            val_type = key_type;
        }
        val_escaped = RJSON_ESCAPED_GET(val_item);
        val_value = RJSON_VALUE_GET(val_item);
        val_offset = val_item->offset;
        val_str = dom->mems[RJSON_PROVIDED_GET(val_item)].str + val_offset;

        /* need_size = key_value + val_value + 128 + (item_depth + 2); */

        if (key_type == JSON_KEY) {
            if (key_value) {
                *cur++ = '"';
                memcpy(cur, key_str, key_value);
                cur += key_value;
                memcpy(cur, "\":", 2);
                cur += 2;
            } else {
                memcpy(cur, "\"\":", 3);
                cur += 3;
            }
        }

        switch (val_type) {
        case JSON_ARRAY:
        case JSON_OBJECT:
            if (val_offset == dom_cnt) {
                memcpy(cur, (val_type == JSON_ARRAY) ? "[]" : "{}", 2);
                cur += 2;
                break;
            }

            *cur++ = (val_type == JSON_ARRAY) ? '[' : '{';
            if (unlikely(item_depth >= item_total - 1)) {
                item_total += JSON_ITEM_NUM_PLUS_DEF;
                item_array = _rjson_item_array_realloc(item_array, stack_array, item_total);
                if (!item_array) {
                    goto err;
                }
            }

            parent = dom_cnt - 1;
            parent_type = val_type;
            parent_end = val_offset;
            item_array[++item_depth] = parent;
            continue;

        case JSON_STRING:
            if (val_value) {
                *cur++ = '"';
                memcpy(cur, val_str, val_value);
                cur += val_value;
                *cur++ = '"';
            } else {
                memcpy(cur, "\"\"", 2);
                cur += 2;
            }
            break;

        case JSON_BINARY:
            if (val_value) {
                *cur++ = '<';
                cur += jnum_itoa(val_value, cur);
                *cur++ = ':';
                memcpy(cur, val_str, val_value);
                cur += val_value;
                *cur++ = '>';
            } else {
                memcpy(cur, "<0:>", 4);
                cur += 4;
            }
            break;

        case JSON_RNUM:
            if (likely(!val_escaped)) {
                memcpy(cur, val_str, val_value);
                cur += val_value;
            } else {
                switch (val_value) {
                case JNUM_NAN:  memcpy(cur, "nan", 4);  cur += 3; break;
                case JNUM_INF:  memcpy(cur, "inf", 4);  cur += 3; break;
                case JNUM_NINF: memcpy(cur, "-inf", 4); cur += 4; break;
                default: goto err;
                }
            }
            break;

        case JSON_BOOL:
            if (val_value) {
                memcpy(cur, "true", 4);
                cur += 4;
            } else {
                memcpy(cur, "false", 5);
                cur += 5;
            }
            break;

        case JSON_NULL:
            memcpy(cur, "null", 4);
            cur += 4;
            break;

        default:
            goto err;
        }

        if (item_depth >= 0) {
next:
            if (dom_cnt == parent_end) {
                *cur++ = (parent_type == JSON_ARRAY) ? ']' : '}';
                if (item_depth > 0) {
                    parent = item_array[--item_depth];
                    parent_item = dom_ptr + parent;
                    parent_type = RJSON_TYPE_GET(parent_item);
                    parent_end = parent_item->offset;
                    goto next;
                } else {
                    goto end;
                }
            } else {
                *cur++ = ',';
            }
        } else {
            goto end;
        }
    }

end:
    print_ptr->cur = cur;
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return 0;
err:
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return -1;
}

char *rjson_print_common(rjson_dom_t *dom, json_print_choice_t *choice)
{
    json_print_t print_val;
    json_print_t *print_ptr = &print_val;

    if (!dom || !choice || choice->path || !dom->ptr || !dom->offset) {
        JsonErr("rjson print only supports printing to string!\n");
        return NULL;
    }
    size_t total_size = dom->mems[0].size + dom->mems[1].offset + 128
        + (size_t)dom->offset * (choice->format_flag ? JSON_PRINT_DEPTH_DEF : 4);

    memset(print_ptr, 0, sizeof(*print_ptr));
    print_ptr->fd = -1;
    print_ptr->format_flag = choice->format_flag;
    print_ptr->plus_size = choice->plus_size ? choice->plus_size : JSON_PRINT_SIZE_PLUS_DEF;
    print_ptr->item_total = (int)dom->offset;

    if (choice->ptr) {
        if (choice->ptr->p) {
            print_ptr->ptr = choice->ptr->p;
            choice->ptr->p = NULL;
        }
        print_ptr->size = choice->ptr->size;
        if (total_size < choice->ptr->size)
            total_size = choice->ptr->size;
    }

    if (!print_ptr->ptr || print_ptr->size < total_size) {
        char *new_ptr = (char *)json_realloc(print_ptr->ptr, total_size);
        if (unlikely(!new_ptr)) {
            JsonErr("malloc failed!\n");
            goto err;
        }
        print_ptr->size = total_size;
        print_ptr->ptr = new_ptr;
    }
    print_ptr->cur = print_ptr->ptr;

    if (choice->format_flag) {
        if (_rjson_print_format(print_ptr, dom) < 0)
            goto err;
    } else {
        if (_rjson_print_unformat(print_ptr, dom) < 0)
            goto err;
    }

    if (_print_val_release(print_ptr, false, &choice->str_len, choice->ptr) < 0)
        goto err;
    return print_ptr->ptr;

err:
    _print_val_release(print_ptr, true, NULL, NULL);
    return NULL;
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
    JsonParseErr(parse_ptr, parse_ptr->offset, "str format err!");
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
        if (unlikely((len = json_escaped_to_str(ptr, str, len)) < 0)) {
            JsonErr("json_escaped_to_str failed!\n");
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
    JsonParseErr(parse_ptr, parse_ptr->offset, "parse string failed!");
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "key is empty!");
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "key is not before ':'");
            goto err;
        }
        _UPDATE_PARSE_OFFSET(1);
        break;

    default:
#if JSON_PARSE_SPECIAL_QUOTES
        if (unlikely(*str == ':')) {
#if !JSON_PARSE_EMPTY_KEY
            JsonParseErr(parse_ptr, parse_ptr->offset, "key is empty!");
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
        JsonParseErr(parse_ptr, parse_ptr->offset, "key is not started with quotes!");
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "Not number!");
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
            goto err;
        }
        break;
    case 't':
        if (likely(parse_ptr->size - parse_ptr->offset >= 4 && memcmp("true", str, 4) == 0)) {
            kinfo->type = JSON_BOOL;
            pnum->vbool = true;
            _UPDATE_PARSE_OFFSET(4);
        } else {
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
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
        JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
        goto err;

#if JSON_PARSE_SPECIAL_DOUBLE
    case 'i':
        if (likely(parse_ptr->size - parse_ptr->offset >= 3 && memcmp("inf", str, 3) == 0)) {
            kinfo->type = JSON_DOUBLE;
            pnum->vlhex = 0x7FF0000000000000;
            _UPDATE_PARSE_OFFSET(3);
        } else {
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
            goto err;
        }
        break;
#endif
    default:
        JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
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
    char end_ch = '\0', parent_ch = '\0';
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;
    bool retry = true;

    stack_array[0] = NULL;
    _get_parse_ptr(parse_ptr, 0, 128, &str);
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
    item = NULL;
    *root = *item_array;

next2:
    if (parent->ikey.type == JSON_ARRAY)
        goto next3;
    if (unlikely(_json_parse_key(parse_ptr, &jkey) < 0)) {
        goto err;
    }
    parse_ptr->skip_blank(parse_ptr);
    _get_parse_ptr(parse_ptr, 0, 128, &str);

next3:
    retry = true;
    if (unlikely((item = (json_object *)_parse_alloc(parse_ptr, sizeof(json_object), &parse_ptr->mem->obj_mgr)) == NULL)) {
        JsonErr("malloc failed!\n");
        goto err;
    }
    item->key = jkey.str;
    item->ikey = jkey.info;
    memset(&jkey, 0, sizeof(json_string_t));

    if ((*str == '{') || (*str == '[')) {
        item->ikey.type = (*str == '[') ? JSON_ARRAY : JSON_OBJECT;
        end_ch = (*str == '[') ? ']' : '}';
        INIT_JSON_LIST_HEAD(&item->value.head);
        _UPDATE_PARSE_OFFSET(1);

        parse_ptr->skip_blank(parse_ptr);
        _get_parse_ptr(parse_ptr, 0, 128, &str);
        if (likely(*str != end_ch)) {
            if (parent)
                json_list_add_tail(&item->list, &parent->value.head);
            parent = item;
            parent_ch = end_ch;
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

    if (likely(item_depth >= 0)) {
next4:
        _get_parse_ptr(parse_ptr, 0, 128, &str);

        switch (*str) {
        case ',':
            _UPDATE_PARSE_OFFSET(1);
            parse_ptr->skip_blank(parse_ptr);
            _get_parse_ptr(parse_ptr, 0, 128, &str);
#if !JSON_PARSE_LAST_COMMA
            goto next2;
#else
            if (*str != parent_ch)
                goto next2;
            FALLTHROUGH_ATTR;
#endif
        case ']': case '}':
            if (likely(*str == parent_ch)) {
                _UPDATE_PARSE_OFFSET(1);
                if (likely(item_depth > 0)) {
                    parent = item_array[--item_depth];
                    parent_ch = (parent->ikey.type == JSON_ARRAY) ? ']' : '}';
                    retry = true;
                    goto next4;
                } else {
                    break;
                }
            }
            FALLTHROUGH_ATTR;
        default:
            if (likely(retry)) {
                parse_ptr->skip_blank(parse_ptr);
                retry = false;
                goto next4;
            }
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid object or array!");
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
static bool _skip_comment_rapid(const unsigned char *str, uint32_t *cnt)
{
    const unsigned char *bak = str;

    switch (*(str + 1)) {
    case '/':
        str += 2;
        while (1) {
            switch (*str) {
            case '\n':
                ++str;
                *cnt = (uint32_t)(str - bak);
                return false;
            case '\0':
                *cnt = (uint32_t)(str - bak);
                return true;
            default:
                ++str;
                break;
            }
        }
        break;
    case '*':
        str += 2;
        while (1) {
            switch (*str) {
            case '*':
                if (*(str + 1) == '/') {
                    str += 2;
                    *cnt = (uint32_t)(str - bak);
                    return false;
                } else {
                    ++str;
                }
                break;
            case '\0':
                return true;
            default:
                ++str;
                break;
            }
        }
        break;
    default:
        return true;
    }
}
#endif

static inline uint32_t _skip_blank_rapid(const unsigned char *str)
{
    const unsigned char *bak = str;
    uint32_t cnt = 0;

#if JSON_PARSE_SKIP_COMMENT
    while (1)
#endif
    {
#if JSON_MANUAL_LOOP_UNFOLD
        while (1) {
            if (!IS_BLANK(str[0])) { str += 0; break; }
            if (!IS_BLANK(str[1])) { str += 1; break; }
            if (!IS_BLANK(str[2])) { str += 2; break; }
            if (!IS_BLANK(str[3])) { str += 3; break; }
            if (!IS_BLANK(str[4])) { str += 4; break; }
            if (!IS_BLANK(str[5])) { str += 5; break; }
            if (!IS_BLANK(str[6])) { str += 6; break; }
            if (!IS_BLANK(str[7])) { str += 7; break; }
            str += 8;
        }
#else
        while (IS_BLANK(str[0]) && IS_BLANK(str[1]))
            str += 2;
        if (IS_BLANK(*str)) ++str;
#endif
        cnt = (uint32_t)(str - bak);

#if JSON_PARSE_SKIP_COMMENT
        if (unlikely(*str == '/')) {
            uint32_t count = 0;
            if (!_skip_comment_rapid(str, &count)) {
                str += count;
                continue;
            }
            cnt += count;
        }
        break;
#endif
    }
    return cnt;
}

static inline void _skip_str_blank(json_parse_t *parse_ptr)
{
    const unsigned char *str = (const unsigned char *)(parse_ptr->str + parse_ptr->offset);
    _UPDATE_PARSE_OFFSET(_skip_blank_rapid(str));
}

#if JSON_PARSE_SKIP_COMMENT
#define _skip_small_blank_rapid _skip_blank_rapid
#define _skip_str_small_blank   _skip_str_blank
#else
static inline uint32_t _skip_small_blank_rapid(const unsigned char *str)
{
    if (!IS_BLANK(str[0]))
        return 0;
    else if (!IS_BLANK(str[1]))
        return 1;
    else
        return _skip_blank_rapid(str + 1) + 1;
}

static inline void _skip_str_small_blank(json_parse_t *parse_ptr)
{
    const unsigned char *str = (const unsigned char *)(parse_ptr->str + parse_ptr->offset);
    if (!IS_BLANK(str[0]))
        ;
    else if (!IS_BLANK(str[1]))
        _UPDATE_PARSE_OFFSET(1);
    else
        _UPDATE_PARSE_OFFSET(_skip_blank_rapid(str + 1) + 1);
}
#endif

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
        if (unlikely((len = json_escaped_to_str(ptr, bak, len)) < 0)) {
            JsonErr("json_escaped_to_str failed!\n");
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
    JsonParseErr(parse_ptr, parse_ptr->offset, "parse string failed!");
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
#if JSON_MANUAL_LOOP_UNFOLD
        const unsigned char *s = (const unsigned char *)str;
        while (1) {
            if (unlikely(_is_special_char(s[0]))) {         break; }
            if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
            if (unlikely(_is_special_char(s[2]))) { s += 2; break; }
            if (unlikely(_is_special_char(s[3]))) { s += 3; break; }
            if (unlikely(_is_special_char(s[4]))) { s += 4; break; }
            if (unlikely(_is_special_char(s[5]))) { s += 5; break; }
            if (unlikely(_is_special_char(s[6]))) { s += 6; break; }
            if (unlikely(_is_special_char(s[7]))) { s += 7; break; }
            s += 8;
        }
        str = (char *)s;
        c = *str++;
#else
        while (1) {
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        }
#endif

        switch (c) {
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
#if JSON_PARSE_NUL_ESCAPE
            case '0' : *ptr++ = '\0'; break;
#endif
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
    JsonParseErr(parse_ptr, parse_ptr->offset, "parse string failed!");
    return -1;
}

INLINE_ATTR
static inline int _json_parse_string_quick(json_parse_t *parse_ptr,
    char end_ch, char **ppstr, json_strinfo_t *pinfo, json_mem_mgr_t *mgr)
{
    char *str = NULL, *bak = NULL, *ptr= NULL;
    char c = '\0';

    *ppstr = NULL;
    memset(pinfo, 0, sizeof(*pinfo));

    str = parse_ptr->str + parse_ptr->offset;
    bak = str;

#if JSON_MANUAL_LOOP_UNFOLD
    const unsigned char *s = (const unsigned char *)str;
    while (1) {
        if (unlikely(_is_special_char(s[0]))) {         break; }
        if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
        if (unlikely(_is_special_char(s[2]))) { s += 2; break; }
        if (unlikely(_is_special_char(s[3]))) { s += 3; break; }
        if (unlikely(_is_special_char(s[4]))) { s += 4; break; }
        if (unlikely(_is_special_char(s[5]))) { s += 5; break; }
        if (unlikely(_is_special_char(s[6]))) { s += 6; break; }
        if (unlikely(_is_special_char(s[7]))) { s += 7; break; }
        s += 8;
    }
    str = (char *)s;
    c = *str++;
#else
    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
    }
#endif

    int len = (int)(str - bak - 1);
    if (likely(c == end_ch))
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
        return len;
    }

    return parse_ptr->parse_string(parse_ptr, len, end_ch, ppstr, pinfo, mgr);
}

static int _json_parse_value_rapid(json_parse_t *parse_ptr, json_object **root)
{
    json_object *stack_array[JSON_ITEM_NUM_PLUS_DEF];
    json_object **item_array = stack_array;
    json_object *item = NULL, *parent = NULL;
    json_string_t jkey = {0};
    char *str = NULL, *bak = NULL;
    char end_ch = '\0', parent_ch = '\0';
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;
    bool retry = true;

    item_array[0] = NULL;
    str = parse_ptr->str + parse_ptr->offset;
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
    item = NULL;
    *root = *item_array;

next2:
    if (parent->ikey.type == JSON_ARRAY)
        goto next3;

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        if (unlikely(str[1] == str[0])) {
#if !JSON_PARSE_EMPTY_KEY
            JsonParseErr(parse_ptr, parse_ptr->offset, "key is empty!");
            goto err;
#else
            _UPDATE_PARSE_OFFSET(2);
#endif
        } else {
            end_ch = *str;
            _UPDATE_PARSE_OFFSET(1);
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);
        }

        str = parse_ptr->str + parse_ptr->offset;
        if (unlikely(*str != ':')) {
            _skip_str_small_blank(parse_ptr);
            str = parse_ptr->str + parse_ptr->offset;
            if (unlikely(*str != ':')) {
                JsonParseErr(parse_ptr, parse_ptr->offset, "key is not before ':'");
                goto err;
            }
        }
        _UPDATE_PARSE_OFFSET(1);
        _skip_str_small_blank(parse_ptr);
        str = parse_ptr->str + parse_ptr->offset;
        break;

    default:
#if JSON_PARSE_SPECIAL_QUOTES
        if (unlikely(*str == ':')) {
#if !JSON_PARSE_EMPTY_KEY
            JsonParseErr(parse_ptr, parse_ptr->offset, "key is empty!");
            goto err;
#else
            _UPDATE_PARSE_OFFSET(1);
#endif
        } else {
            end_ch = ':';
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &jkey.str, &jkey.info, &parse_ptr->mem->key_mgr) < 0)) {
                goto err;
            }
            _UPDATE_PARSE_OFFSET(1);

            while (IS_BLANK((unsigned char)jkey.str[jkey.info.len - 1]))
                --jkey.info.len;
            jkey.str[jkey.info.len] = '\0';
        }
        _skip_str_small_blank(parse_ptr);
        str = parse_ptr->str + parse_ptr->offset;
        break;
#else
        JsonParseErr(parse_ptr, parse_ptr->offset, "key is not started with quotes!");
        goto err;
#endif
    }

next3:
    retry = true;
    if (unlikely((item = (json_object *)_parse_alloc(parse_ptr, sizeof(json_object), &parse_ptr->mem->obj_mgr)) == NULL)) {
        JsonErr("malloc failed!\n");
        goto err;
    }

    item->key = jkey.str;
    item->ikey = jkey.info;
    memset(&jkey, 0, sizeof(json_string_t));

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
            if (unlikely(_json_parse_string_quick(parse_ptr, end_ch,
                &item->value.vstr, &item->istr, &parse_ptr->mem->str_mgr) < 0)) {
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "Not number!");
            goto err;
        }
        _UPDATE_PARSE_OFFSET(str - bak);
        break;

    case '[': case '{':
        item->ikey.type = (*str == '[') ? JSON_ARRAY : JSON_OBJECT;
        end_ch = (*str == '[') ? ']' : '}';
        INIT_JSON_LIST_HEAD(&item->value.head);
        _UPDATE_PARSE_OFFSET(1);

        _skip_str_blank(parse_ptr);
        str = parse_ptr->str + parse_ptr->offset;
        if (likely(*str != end_ch)) {
            if (parent)
                json_list_add_tail(&item->list, &parent->value.head);
            parent = item;
            parent_ch = end_ch;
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
            goto err;
        }
        break;
    case 't':
        if (likely(parse_ptr->size - parse_ptr->offset >= 4 && memcmp("true", str, 4) == 0)) {
            item->ikey.type = JSON_BOOL;
            item->value.vnum.vbool = true;
            _UPDATE_PARSE_OFFSET(4);
        } else {
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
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
        JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
        goto err;

#if JSON_PARSE_SPECIAL_DOUBLE
    case 'i':
        if (likely(parse_ptr->size - parse_ptr->offset >= 3 && memcmp("inf", str, 3) == 0)) {
            item->ikey.type = JSON_DOUBLE;
            item->value.vnum.vlhex = 0x7FF0000000000000;
            _UPDATE_PARSE_OFFSET(3);
        } else {
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
            goto err;
        }
        break;
#endif
    default:
        JsonParseErr(parse_ptr, parse_ptr->offset, "invalid next ptr!");
        goto err;
    }

    if (parent) {
        json_list_add_tail(&item->list, &parent->value.head);
        item = NULL;
    }

    if (likely(item_depth >= 0)) {
next4:
        str = parse_ptr->str + parse_ptr->offset;
        switch (*str) {
        case ',':
            _UPDATE_PARSE_OFFSET(1);
            _skip_str_blank(parse_ptr);
            str = parse_ptr->str + parse_ptr->offset;
#if !JSON_PARSE_LAST_COMMA
            goto next2;
#else
            if (*str != parent_ch)
                goto next2;
            FALLTHROUGH_ATTR;
#endif
        case ']': case '}':
            if (likely(*str == parent_ch)) {
                _UPDATE_PARSE_OFFSET(1);
                if (likely(item_depth > 0)) {
                    parent = item_array[--item_depth];
                    parent_ch = (parent->ikey.type == JSON_ARRAY) ? ']' : '}';
                    retry = true;
                    goto next4;
                } else {
                    break;
                }
            }
            FALLTHROUGH_ATTR;
        default:
            if (likely(retry)) {
                _skip_str_blank(parse_ptr);
                retry = false;
                goto next4;
            }
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid object or array!");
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
        parse_val.skip_blank = _skip_str_blank;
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

    parse_val.skip_blank(&parse_val);
#if !JSON_PARSE_SINGLE_VALUE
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
        if (unlikely((len = json_escaped_to_str(ptr, str, len)) < 0)) {
            JsonErr("json_escaped_to_str failed!\n");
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
    JsonParseErr(parse_ptr, parse_ptr->offset, "parse string failed!");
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
            JsonParseErr(parse_ptr, parse_ptr->offset, "invalid object or array!");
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
        parse_val.skip_blank = _skip_str_blank;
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

#if JSON_RAW_APIS_SUPPORT

static rjson_object *_rjson_object_block_realloc(rjson_dom_t *dom,
    rjson_object **dom_ptr, uint32_t *dom_size)
{
#define RJSON_EXTRA_ALLOC_NUM   2
    dom->size = dom->size * 3 / 2 + RJSON_EXTRA_ALLOC_NUM;

    rjson_object *new_ptr = (rjson_object *)json_realloc(dom->ptr, dom->size * sizeof(rjson_object));
    if (likely(new_ptr)) {
        dom->ptr = new_ptr;
        *dom_ptr = new_ptr;
        *dom_size = dom->size;
        return dom->ptr;
    }

    JsonErr("malloc failed!\n");
    json_free(dom->ptr);
    dom->ptr = NULL;
    dom->offset = 0;
    return NULL;
}

static int _rjson_parse_binary(rjson_object *item, const char *str, const char *base, const char *end)
{
    const char *bak = str;
    int32_t len = 0;

    if (unlikely(!(str = (char *)_parse_8_digits(str + 1, &len))))
        goto err;
    ++str;

    RJSON_SET2(item, JSON_BINARY, len);
    item->offset = (uint32_t)(str - base);

    if (str + len + 1 > end) {
        JsonErr("data is not complete!\n");
        goto err;
    }
    str += len;

    if (*str != '>') {
        JsonErr("data is not end with '>'!\n");
        goto err;
    }
    ++str;
    return (int)(str - bak);
err:
    return -1;
}

#if JSON_PARSE_HEX_NUM
static int _rjson_parse_hex(rjson_object *item, const char *str, const char *base)
{
    const char *bak = str;
    uint32_t len = 0;

    str += 2;
    while (1) {
        switch (*str) {
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
        case 'a': case 'b': case 'c': case 'd': case 'e': case 'f':
        case 'A': case 'B': case 'C': case 'D': case 'E': case 'F':
            ++str;
            break;
        default:
            len = (uint32_t)(str - bak);
            if (len == 2) {
                JsonErr("no digits in hex str!\n");
                return -1;
            }
            RJSON_SET2(item, JSON_RNUM, len);
            item->offset = (uint32_t)(bak - base);
            return (int)len;
        }
    }
    return -1;
}
#endif

static int _rjson_parse_number(rjson_object *item, const char *str, const char *base)
{
    const char *bak = str;
    const char *s = str;
    uint32_t len = 0;

    switch (*s) {
    case '-': case '+':
        ++s;
        break;
    case '0':
        if (*(s + 1) == 'x' || *(s + 1) == 'X') {
#if JSON_PARSE_HEX_NUM
            return _rjson_parse_hex(item, str, base);
#else
            JsonErr("HEX can't be parsed in standard json!\n");
            return -1;
#endif
        }
        break;
    default:
        break;
    }

    /* ---------- Parse integer ---------- */
    switch (*s) {
    case '0':
#if !JSON_PARSE_SPECIAL_NUM
        if (*(s + 1) == '0') {
            JsonErr("multiple leading zeros can't be parsed in standard json!\n");
            return -1;
        }
#endif
        FALLTHROUGH_ATTR;
    case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
        ++s;
#if JSON_MANUAL_LOOP_UNFOLD
        while (1) {
            if (!IS_DIGIT(s[0])) {         break; }
            if (!IS_DIGIT(s[1])) { s += 1; break; }
            if (!IS_DIGIT(s[2])) { s += 2; break; }
            if (!IS_DIGIT(s[3])) { s += 3; break; }
            if (!IS_DIGIT(s[4])) { s += 4; break; }
            if (!IS_DIGIT(s[5])) { s += 5; break; }
            if (!IS_DIGIT(s[6])) { s += 6; break; }
            if (!IS_DIGIT(s[7])) { s += 7; break; }
            s += 8;
        }
#else
        while (IS_DIGIT(*s)) ++s;
#endif
        break;
#if !JSON_PARSE_SPECIAL_NUM
    case '.':
        JsonErr("multiple leading zeros can't be parsed in standard json!\n");
        return -1;
#endif
    default:
        JsonErr("not a number str!\n");
        return -1;
    }

    /* ---------- Parse decimal ---------- */
    switch (*s) {
    case '.':
        ++s;
#if !JSON_PARSE_SPECIAL_NUM
        if (unlikely(!IS_DIGIT(*s))) {
            JsonErr("no digit fraction can't be parsed in standard json!\n");
            return -1;
        }
#endif
#if JSON_MANUAL_LOOP_UNFOLD
        while (1) {
            if (!IS_DIGIT(s[0])) {         break; }
            if (!IS_DIGIT(s[1])) { s += 1; break; }
            if (!IS_DIGIT(s[2])) { s += 2; break; }
            if (!IS_DIGIT(s[3])) { s += 3; break; }
            if (!IS_DIGIT(s[4])) { s += 4; break; }
            if (!IS_DIGIT(s[5])) { s += 5; break; }
            if (!IS_DIGIT(s[6])) { s += 6; break; }
            if (!IS_DIGIT(s[7])) { s += 7; break; }
            s += 8;
        }
#else
        while (IS_DIGIT(*s)) ++s;
#endif
        break;
    case 'e': case 'E':
        break;
    default:
        goto end;
    }

    /* ---------- Parse exponent ---------- */
    if (*s == 'e' || *s == 'E') {
        ++s;
        if (*s == '-' || *s == '+')
            ++s;
        if (unlikely(!IS_DIGIT(*s))) {
            JsonErr("no exponent fraction can't be parsed in standard json!\n");
            return -1;
        }
#if JSON_MANUAL_LOOP_UNFOLD
        while (1) {
            if (!IS_DIGIT(s[0])) {         break; }
            if (!IS_DIGIT(s[1])) { s += 1; break; }
            if (!IS_DIGIT(s[2])) { s += 2; break; }
            if (!IS_DIGIT(s[3])) { s += 3; break; }
            s += 4;
        }
#else
        while (IS_DIGIT(*s)) ++s;
#endif
    }

end:
    len = (uint32_t)(s - bak);
    RJSON_SET2(item, JSON_RNUM, len);
    item->offset = (uint32_t)(bak - base);
    return (int)len;
}

static int _rjson_parse_string(rjson_dom_t *dom UNUSED_END_CH, char end_ch UNUSED_END_CH,
    rjson_object *item, json_type_t type,
    const char *str, const char *base, const char *end, int offset)
{
    const char *bak = str;
    char c = '\0';
    int escaped = 0;
    uint32_t len = 0;
#if JSON_PARSE_SPECIAL_QUOTES
    uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF];
    uint32_t *item_array = stack_array;
    int item_depth = 0, item_total = JSON_ITEM_NUM_PLUS_DEF;
#endif

    str += offset;
    while (1) {
#if JSON_MANUAL_LOOP_UNFOLD
        const unsigned char *s = (const unsigned char *)str;
        while (1) {
            if (unlikely(_is_special_char(s[0]))) {         break; }
            if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
            if (unlikely(_is_special_char(s[2]))) { s += 2; break; }
            if (unlikely(_is_special_char(s[3]))) { s += 3; break; }
            if (unlikely(_is_special_char(s[4]))) { s += 4; break; }
            if (unlikely(_is_special_char(s[5]))) { s += 5; break; }
            if (unlikely(_is_special_char(s[6]))) { s += 6; break; }
            if (unlikely(_is_special_char(s[7]))) { s += 7; break; }
            s += 8;
        }
        str = (const char *)s;
        c = *str++;
#else
        while (1) {
            c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
        }
#endif

        switch (c) {
        case '\\':
            escaped = 1;
            if (likely(str < end)) {
                ++str;
                escaped = 1;
            } else {
                JsonErr("last char is slash!\n");
                goto err;
            }
            break;

#if !JSON_PARSE_SPECIAL_QUOTES
        case '\"':
            len = (uint32_t)(str - bak - 1);
            RJSON_SET3(item, type, escaped, len);
            item->offset = (uint32_t)(bak - base);
            return (int)len;
#else
        case '\"':
        case '\'':
        case ':':
            if (c == end_ch) {
                len = (uint32_t)(str - bak - 1);
                if (likely(item_depth == 0)) {
                    RJSON_SET3(item, type, escaped, len);
                    item->offset = (uint32_t)(bak - base);
                    return (int)len;
                } else {
                    uint32_t total = len + item_depth;
                    uint32_t prev = 0, slen = 0;
                    int i = 0;

                    const char *s = bak;
                    rjson_mem_t *extra = &dom->mems[1];
                    char *d = extra->str + extra->offset;
                    if (unlikely(!extra->str || extra->offset + total + 1 > extra->size)) {
                        d = _rjson_extra_reserve(dom, total + 1);
                        if (!d) {
                            JsonErr("malloc failed!\n");
                            goto err;
                        }
                    }

                    for (i = 0; i < item_depth; ++i) {
                        slen = item_array[i] - prev;
                        prev = item_array[i] + 1;
                        memcpy(d, s, slen);
                        d += slen;
                        memcpy(d, "\\\"", 2);
                        d += 2;
                        s += slen + 1;
                    }
                    slen = len - prev;
                    memcpy(d, s, slen);
                    d += slen;
                    *d = '\0';

                    if (item_array && item_array != stack_array) {
                        json_free(item_array);
                    }

                    RJSON_SET4(item, type, 1, 1, total);
                    item->offset = extra->offset;
                    extra->offset += total + 1;
                    return (int)len;
                }
            }
            if (c == '\"') {
                if (unlikely(item_depth >= item_total)) {
                    item_total += JSON_ITEM_NUM_PLUS_DEF;
                    item_array = _rjson_item_array_realloc(item_array, stack_array, item_total);
                    if (!item_array) {
                        goto err;
                    }
                }
                item_array[item_depth++] = (uint32_t)(str - bak - 1);
            }
            break;
#endif

        case '\0':
            goto err;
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
#if JSON_PARSE_SPECIAL_QUOTES
    if (item_array && item_array != stack_array) {
        json_free(item_array);
    }
#endif
    return -1;
}

INLINE_ATTR
static inline int _rjson_parse_string_quick(rjson_dom_t *dom, char end_ch,
    rjson_object *item, json_type_t type,
    const char *str, const char *base, const char *end)
{
    const char *bak = str;
    char c = '\0';

#if JSON_MANUAL_LOOP_UNFOLD
    const unsigned char *s = (const unsigned char *)str;
    while (1) {
        if (unlikely(_is_special_char(s[0]))) {         break; }
        if (unlikely(_is_special_char(s[1]))) { s += 1; break; }
        if (unlikely(_is_special_char(s[2]))) { s += 2; break; }
        if (unlikely(_is_special_char(s[3]))) { s += 3; break; }
        if (unlikely(_is_special_char(s[4]))) { s += 4; break; }
        if (unlikely(_is_special_char(s[5]))) { s += 5; break; }
        if (unlikely(_is_special_char(s[6]))) { s += 6; break; }
        if (unlikely(_is_special_char(s[7]))) { s += 7; break; }
        s += 8;
    }
    str = (const char *)s;
    c = *str++;
#else
    while (1) {
        c = *str++; if (unlikely(_is_special_char((uint8_t)c))) break;
    }
#endif

    int len = (uint32_t)(str - bak - 1);
    if (likely(c == end_ch)) {
        RJSON_SET2(item, type, len);
        item->offset = (uint32_t)(bak - base);
        return len;
    }

    return _rjson_parse_string(dom, end_ch, item, type, bak, base, end, len);
}

static int _rjson_parse_value(rjson_dom_t *dom)
{
    rjson_object *dom_ptr = dom->ptr;
    uint32_t dom_size = dom->size;
    uint32_t dom_offset = 0;

    rjson_mem_t *orig = &dom->mems[0];
    const char *base = orig->str;
    const char *str = orig->str + orig->offset;
    const char *end = orig->str + orig->size;

    uint32_t stack_array[JSON_ITEM_NUM_PLUS_DEF];
    uint32_t *item_array = stack_array;
    rjson_object *item = NULL, *parent = NULL;
    uint32_t item_offset = 0, parent_offset = 0;
    char end_ch = '\0', parent_ch = '\0';
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;
    int len = 0, count = 0;
    json_type_t type = JSON_NULL, parent_type = JSON_NULL;
    bool retry = true;

    goto next3;
next1:
    if (unlikely(item_depth >= item_total - 1)) {
        item_total += JSON_ITEM_NUM_PLUS_DEF;
        item_array = _rjson_item_array_realloc(item_array, stack_array, item_total);
        if (!item_array) {
            goto err;
        }
    }

    item_array[++item_depth] = item_offset;

next2:
    if (unlikely(dom_offset + RJSON_EXTRA_ALLOC_NUM >= dom_size)) {
        if (_rjson_object_block_realloc(dom, &dom_ptr, &dom_size) == NULL) {
            goto err;
        }
        parent = dom_ptr + parent_offset;
    }
    if (parent_type == JSON_ARRAY)
        goto next3;

    item_offset = dom_offset++;
    item = dom_ptr + item_offset;

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        if (unlikely(str[1] == str[0])) {
#if !JSON_PARSE_EMPTY_KEY
            JsonParseErr(orig, str - base, "key is empty!");
            goto err;
#else
            RJSON_SET2(item, JSON_KEY, 0);
            item->offset = 0;
            str += 2;
#endif
        } else {
            end_ch = *str;
            str += 1;
            len = _rjson_parse_string_quick(dom, end_ch, item, JSON_KEY, str, base, end);
            if (unlikely(len < 0)) {
                JsonParseErr(orig, str - base, "parse string failed!");
                goto err;
            }
            str += len + 1;
        }
        if (unlikely(*str != ':')) {
            str += _skip_small_blank_rapid((const unsigned char *)str);
            if (unlikely(*str != ':')) {
                JsonParseErr(orig, str - base, "key is not before ':'");
                goto err;
            }
        }
        str += 1;
        str += _skip_small_blank_rapid((const unsigned char *)str);
        break;

    default:
#if JSON_PARSE_SPECIAL_QUOTES
        if (unlikely(*str == ':')) {
#if !JSON_PARSE_EMPTY_KEY
            JsonParseErr(orig, str - base, "key is empty!");
            goto err;
#else
            RJSON_SET2(item, JSON_KEY, 0);
            item->offset = 0;
            str += 1;
#endif
        } else {
            uint32_t ken_len = 0;
            const char *kstr = NULL;
            end_ch = ':';
            len = _rjson_parse_string_quick(dom, end_ch, item, JSON_KEY, str, base, end);
            if (unlikely(len < 0)) {
                JsonParseErr(orig, str - base, "parse string failed!");
                goto err;
            }
            str += len + 1;

            ken_len = RJSON_VALUE_GET(item);
            kstr = dom->mems[RJSON_PROVIDED_GET(item)].str;
            while (IS_BLANK((unsigned char)kstr[item->offset + ken_len - 1]))
                --ken_len;
            RJSON_VALUE_SET(item, ken_len);
        }
        str += _skip_small_blank_rapid((const unsigned char *)str);
        break;
#else
        JsonParseErr(orig, str - base, "key is not started with quotes!");
        goto err;
#endif
    }

next3:
    retry = true;
    ++count;
    item_offset = dom_offset++;
    item = dom_ptr + item_offset;

    switch (*str) {
    case '\"':
#if JSON_PARSE_SPECIAL_QUOTES
    case '\'':
#endif
        if (unlikely(str[1] == str[0])) {
            RJSON_SET2(item, JSON_STRING, 0);
            item->offset = 0;
            str += 2;
        } else {
            end_ch = *str;
            str += 1;
            len = _rjson_parse_string_quick(dom, end_ch, item, JSON_STRING, str, base, end);
            if (unlikely(len < 0)) {
                JsonParseErr(orig, str - base, "parse string failed!");
                goto err;
            }
            str += len + 1;
        }
        break;

     case '<':
        len = _rjson_parse_binary(item, str, base, end);
        if (unlikely(len < 0)) {
            goto err;
        }
        str += len;
        break;

#if JSON_PARSE_SPECIAL_NUM
    case '+':
#endif
    case '-':
#if JSON_PARSE_SPECIAL_DOUBLE
        if (strncmp("inf", str + 1, 3) == 0) {
            RJSON_SET3(item, JSON_RNUM, 1, *str == '-' ? JNUM_NINF : JNUM_INF);
            str += 4;
            break;
        }
        FALLTHROUGH_ATTR;
#endif
#if JSON_PARSE_SPECIAL_NUM
    case '.':
#endif
    case '0': case '1': case '2': case '3': case '4':
    case '5': case '6': case '7': case '8': case '9':
        len = _rjson_parse_number(item, str, base);
        if (unlikely(len < 0)) {
            goto err;
        }
        str += len;
        break;

    case '[': case '{':
        type = (*str == '[') ? JSON_ARRAY : JSON_OBJECT;
        RJSON_SET2(item, type, 0);

        str += 1;
        str += _skip_blank_rapid((const unsigned char *)str);
        end_ch = type == JSON_ARRAY ? ']' : '}';
        if (likely(*str != end_ch)) {
            if (item_depth >= 0) {
                RJSON_VALUE_SET(parent, count);
            }
            count = 0;
            parent_offset = item_offset;
            parent = item;
            parent_type = type;
            parent_ch = end_ch;
            goto next1;
        } else {
            str += 1;
            item->offset = dom_offset;
        }
        break;

    case 'f':
        if (likely(end - str >= 5 && memcmp("false", str, 5) == 0)) {
            RJSON_SET2(item, JSON_BOOL, false);
            str += 5;
        } else {
            JsonParseErr(orig, str - base, "invalid next ptr!");
            goto err;
        }
        break;
    case 't':
        if (likely(end - str >= 4 && memcmp("true", str, 4) == 0)) {
            RJSON_SET2(item, JSON_BOOL, true);
            str += 4;
        } else {
            JsonParseErr(orig, str - base, "invalid next ptr!");
            goto err;
        }
        break;

    case 'n':
        if (likely(end - str >= 4 && memcmp("null", str, 4) == 0)) {
            RJSON_SET2(item, JSON_NULL, 0);
            str += 4;
            break;
        }
#if JSON_PARSE_SPECIAL_DOUBLE
        if (likely(end - str >= 3 && memcmp("nan", str, 3) == 0)) {
            RJSON_SET3(item, JSON_RNUM, 1, JNUM_NAN);
            str += 3;
            break;
        }
#endif
        JsonParseErr(orig, str - base, "invalid next ptr!");
        goto err;

#if JSON_PARSE_SPECIAL_DOUBLE
    case 'i':
        if (likely(end - str >= 3 && memcmp("inf", str, 3) == 0)) {
            RJSON_SET3(item, JSON_RNUM, 1, JNUM_INF);
            str += 3;
        } else {
            JsonParseErr(orig, str - base, "invalid next ptr!");
            goto err;
        }
        break;
#endif
    default:
        JsonParseErr(orig, str - base, "invalid next ptr!");
        goto err;
    }

    if (likely(item_depth >= 0)) {
next4:
        switch (*str) {
        case ',' :
            str += 1;
            str += _skip_blank_rapid((const unsigned char *)str);
#if !JSON_PARSE_LAST_COMMA
            goto next2;
#else
            if (likely(*str != parent_ch))
                goto next2;
            FALLTHROUGH_ATTR;
#endif
        case ']': case '}':
            if (likely(*str == parent_ch)) {
                str += 1;
                RJSON_VALUE_SET(parent, count);
                parent->offset = dom_offset;

                if (likely(item_depth > 0)) {
                    parent_offset = item_array[--item_depth];
                    parent = dom_ptr + parent_offset;
                    parent_type = (json_type_t)RJSON_TYPE_GET(parent);
                    parent_ch = (parent_type == JSON_ARRAY) ? ']' : '}';
                    count = RJSON_VALUE_GET(parent);
                    retry = true;
                    goto next4;
                } else {
                    break;
                }
            }
            FALLTHROUGH_ATTR;
        default:
            if (likely(retry)) {
                str += _skip_blank_rapid((const unsigned char *)str);
                retry = false;
                goto next4;
            }
            JsonParseErr(orig, str - base, "invalid object or array!");
            goto err;
        }
    }

    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    orig->offset = (uint32_t)(str - base);
    dom->offset = dom_offset;
    return 0;

err:
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return -1;
}

rjson_object *rjson_parse_common(rjson_dom_t *dom)
{
    if (!dom || !dom->mems[0].str)
        return NULL;

    rjson_mem_t *orig = &dom->mems[0];
    if (!orig->size) {
        orig->size = (uint32_t)strlen(orig->str);
    }
    orig->offset = 0;

    if (!dom->size) {
        dom->size = orig->size / (JSON_PARSE_NUM_DIV_DEF * (sizeof(rjson_object) >> 1)) + RJSON_EXTRA_ALLOC_NUM;
    }
    dom->offset = 0;
    if (!dom->ptr) {
        if (unlikely((dom->ptr = (rjson_object *)json_malloc(dom->size * sizeof(rjson_object))) == NULL)) {
            JsonErr("malloc failed!\n");
            return NULL;
        }
    }

    rjson_mem_t *extra = &dom->mems[1];
    if (!extra->size) {
        extra->size = JSON_POOL_MEM_SIZE_DEF;
    }
    extra->offset = 0;
    orig->offset += _skip_blank_rapid((const unsigned char *)(orig->str + orig->offset));
#if !JSON_PARSE_SINGLE_VALUE
    if (orig->str[orig->offset] != '{' && orig->str[orig->offset] != '[') {
        JsonErr("The first object isn't object or array\n");
        goto err;
    }
#endif

    if (_rjson_parse_value(dom) < 0) {
        goto err;
    }

#if !JSON_PARSE_FINISHED_CHAR
    orig->offset += _skip_blank_rapid((const unsigned char *)(orig->str + orig->offset));
    if (orig->str[orig->offset]) {
        JsonErr("Extra trailing characters!\n%s\n", orig->str + orig->offset);
        goto err;
    }
#endif

    return dom->ptr;

err:
    return NULL;
}

/**************** rjson_to_mutdom / 坐标索引DOM转可编辑DOM ****************/
struct rjson_json_item {
    uint32_t rjson;
    json_object *json;
};

static struct rjson_json_item *_rjson_json_item_array_realloc(struct rjson_json_item *item_array, struct rjson_json_item *stack_array, int item_total)
{
    if (item_array == stack_array) {
        item_array = (struct rjson_json_item *)json_malloc(sizeof(struct rjson_json_item) * item_total);
        if (likely(item_array)) {
            memcpy(item_array, stack_array, sizeof(struct rjson_json_item) * JSON_ITEM_NUM_PLUS_DEF);
        } else {
            JsonErr("malloc failed!\n");
        }
    } else {
        struct rjson_json_item *new_array = (struct rjson_json_item *)json_realloc(item_array, sizeof(struct rjson_json_item) * item_total);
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

static inline void *_rjson_parse_alloc(size_t size, json_mem_mgr_t *mgr)
{
    if (!mgr)
        return json_malloc(size);
    return pjson_memory_alloc(size, mgr);
}

static int rjson_to_mutdom_copy(rjson_dom_t *dom, json_object **root, json_mem_t *mem)
{
    struct rjson_json_item stack_array[JSON_ITEM_NUM_PLUS_DEF];
    struct rjson_json_item *item_array = stack_array;
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    rjson_object *dom_ptr = dom->ptr;
    uint32_t dom_cnt = 0;
    int len = 0;

    json_object *item = NULL, *pitem = NULL;
    rjson_object *key_item = NULL, *val_item = NULL, *parent_item = NULL;
    char *key_str = NULL, *val_str = NULL,*ptr = NULL;
    uint32_t key_type = 0, key_escaped = 0, key_value = 0;
    uint32_t val_type = 0, val_escaped = 0, val_value = 0, val_offset = 0;
    uint32_t parent = 0, parent_end = 0;

    json_mem_mgr_t *obj_mgr = NULL, *key_mgr = NULL, *str_mgr = NULL;
    if (mem) {
        obj_mgr = &mem->obj_mgr;
        key_mgr = &mem->key_mgr;
        str_mgr = &mem->str_mgr;
    }

    while (1) {
        key_item = dom_ptr + dom_cnt++;
        key_type = RJSON_TYPE_GET(key_item);

        if (key_type == JSON_KEY) {
            key_value = RJSON_VALUE_GET(key_item);
            key_escaped = RJSON_ESCAPED_GET(key_item);
            key_str = dom->mems[RJSON_PROVIDED_GET(key_item)].str + key_item->offset;
            val_item = dom_ptr + dom_cnt++;
            val_type = RJSON_TYPE_GET(val_item);
        } else {
            key_value = 0;
            key_escaped = 0;
            key_str = NULL;
            val_item = key_item;
            val_type = key_type;
        }
        val_escaped = RJSON_ESCAPED_GET(val_item);
        val_value = RJSON_VALUE_GET(val_item);
        val_offset = val_item->offset;
        val_str = dom->mems[RJSON_PROVIDED_GET(val_item)].str + val_offset;

        if (unlikely((item = (json_object *)_rjson_parse_alloc(sizeof(json_object), obj_mgr)) == NULL)) {
            JsonErr("malloc failed!\n");
            goto err;
        }
        memset(item, 0, sizeof(json_object));
        item->ikey.type = val_type;

        if (key_type == JSON_KEY) {
            if (likely(key_value)) {
                if (unlikely((ptr = (char *)_rjson_parse_alloc(key_value + 1, key_mgr)) == NULL)) {
                    JsonErr("malloc failed!\n");
                    goto err;
                }

                if (likely(!key_escaped)) {
                    item->key = ptr;
                    item->ikey.len = key_value;
                    memcpy(ptr, key_str, key_value);
                    ptr[key_value] = '\0';
                } else {
                    item->key = ptr;
                    len = json_escaped_to_str(ptr, key_str, key_value);
                    if (unlikely(len < 0)) {
                        JsonErr("strcpy failed!\n");
                        goto err;
                    }
                    item->ikey.escaped = 1;
                    item->ikey.len = len;
                }
            }
        }

        switch (val_type) {
        case JSON_ARRAY:
        case JSON_OBJECT:
            INIT_JSON_LIST_HEAD(&item->value.head);
            if (unlikely(val_offset == dom_cnt)) {
                break;
            }

            if (unlikely(item_depth >= item_total - 1)) {
                item_total += JSON_ITEM_NUM_PLUS_DEF;
                item_array = _rjson_json_item_array_realloc(item_array, stack_array, item_total);
                if (!item_array) {
                    goto err;
                }
            }

            ++item_depth;
            item_array[item_depth].rjson = dom_cnt - 1;
            item_array[item_depth].json = item;

            if (pitem)
                json_list_add_tail(&item->list, &pitem->value.head);
            pitem = item;
            parent = dom_cnt - 1;
            parent_end = val_offset;
            if (!*root) {
                *root = item;
            }
            item = NULL;
            continue;

        case JSON_STRING:
            if (likely(val_value)) {
                if (unlikely((ptr = (char *)_rjson_parse_alloc(val_value + 1, str_mgr)) == NULL)) {
                    JsonErr("malloc failed!\n");
                    goto err;
                }
                if (likely(!val_escaped)) {
                    item->value.vstr = ptr;
                    item->istr.len = val_value;
                    memcpy(ptr, val_str, val_value);
                    ptr[val_value] = '\0';
                } else {
                    item->value.vstr = ptr;
                    len = json_escaped_to_str(ptr, val_str, val_value);
                    if (unlikely(len < 0)) {
                        JsonErr("strcpy failed!\n");
                        goto err;
                    }
                    item->istr.escaped = 1;
                    item->istr.len = len;
                }
            }
            break;

        case JSON_BINARY:
            if (likely(val_value)) {
                if (unlikely((ptr = (char *)_rjson_parse_alloc(val_value + 1, str_mgr)) == NULL)) {
                    JsonErr("malloc failed!\n");
                    goto err;
                }
                item->value.vbin = ptr;
                item->istr.len = val_value;
                memcpy(ptr, val_str, val_value);
                ptr[val_value] = '\0';
            }
            break;

        case JSON_RNUM:
            if (likely(!val_escaped)) {
                json_type_t type;
                jnum_parse_num(val_str, (jnum_type_t *)&type, (jnum_value_t *)&item->value.vnum);
                item->ikey.type = type;
                if (unlikely(type == JSON_NULL)) {
                    JsonErr("Not number!\n");
                    goto err;
                }
            } else {
                item->ikey.type = JSON_DOUBLE;
                switch (val_value) {
                case JNUM_NAN: item->value.vnum.vlhex = 0x7FF0000000000001; break;
                case JNUM_INF: item->value.vnum.vlhex = 0x7FF0000000000000; break;
                case JNUM_NINF: item->value.vnum.vlhex = 0xFFF0000000000000; break;
                default: goto err;
                }
            }
            break;

        case JSON_BOOL:
            item->value.vnum.vbool = val_value != 0;
            break;

        case JSON_NULL:
            break;

        default:
            goto err;
        }

        if (!*root) {
            *root = item;
        }
        if (pitem) {
            json_list_add_tail(&item->list, &pitem->value.head);
            item = NULL;
        }

        if (item_depth >= 0) {
next:
            if (dom_cnt == parent_end) {
                if (item_depth > 0) {
                    --item_depth;
                    parent = item_array[item_depth].rjson;
                    pitem = item_array[item_depth].json;
                    parent_item = dom_ptr + parent;
                    parent_end = parent_item->offset;
                    goto next;
                } else {
                    goto end;
                }
            }
        } else {
            goto end;
        }
    }

end:
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return 0;
err:
    if (!mem) {
        if (item) {
            if (item->key) {
                json_free(item->key);
            }
            if (item->ikey.type == JSON_STRING) {
                if (item->value.vstr) {
                    json_free(item->value.vstr);
                }
            }
            if (item->ikey.type == JSON_BINARY) {
                if (item->value.vbin) {
                    json_free(item->value.vbin);
                }
            }
            json_free(item);

        }
    }
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return -1;
}

static int rjson_to_mutdom_reuse(rjson_dom_t *dom, json_object **root, json_mem_t *mem)
{
    struct rjson_json_item stack_array[JSON_ITEM_NUM_PLUS_DEF];
    struct rjson_json_item *item_array = stack_array;
    int item_depth = -1, item_total = JSON_ITEM_NUM_PLUS_DEF;

    rjson_object *dom_ptr = dom->ptr;
    uint32_t dom_cnt = 0;
    int len = 0;

    json_object *item = NULL, *pitem = NULL;
    rjson_object *key_item = NULL, *val_item = NULL, *parent_item = NULL;
    char *key_str = NULL, *val_str = NULL;
    uint32_t key_type = 0, key_escaped = 0, key_value = 0;
    uint32_t val_type = 0, val_escaped = 0, val_value = 0, val_offset = 0;
    uint32_t parent = 0, parent_end = 0;

    while (1) {
        key_item = dom_ptr + dom_cnt++;
        key_type = RJSON_TYPE_GET(key_item);

        if (key_type == JSON_KEY) {
            key_value = RJSON_VALUE_GET(key_item);
            key_escaped = RJSON_ESCAPED_GET(key_item);
            key_str = dom->mems[RJSON_PROVIDED_GET(key_item)].str + key_item->offset;
            val_item = dom_ptr + dom_cnt++;
            val_type = RJSON_TYPE_GET(val_item);
        } else {
            key_value = 0;
            key_escaped = 0;
            key_str = NULL;
            val_item = key_item;
            val_type = key_type;
        }
        val_escaped = RJSON_ESCAPED_GET(val_item);
        val_value = RJSON_VALUE_GET(val_item);
        val_offset = val_item->offset;
        val_str = dom->mems[RJSON_PROVIDED_GET(val_item)].str + val_offset;

        if (unlikely((item = (json_object *)pjson_memory_alloc(sizeof(json_object), &mem->obj_mgr)) == NULL)) {
            JsonErr("malloc failed!\n");
            goto err;
        }
        memset(item, 0, sizeof(json_object));
        item->ikey.type = val_type;

        if (key_type == JSON_KEY) {
            if (likely(key_value)) {
                if (likely(!key_escaped)) {
                    item->key = key_str;
                    item->ikey.len = key_value;
                    key_str[key_value] = '\0';
                } else {
                    len = json_escaped_mv_str(key_str, key_value);
                    if (unlikely(len < 0)) {
                        JsonErr("strmove failed!\n");
                        goto err;
                    }
                    item->key = key_str;
                    item->ikey.escaped = 1;
                    item->ikey.len = len;
                }
            }
        }

        switch (val_type) {
        case JSON_ARRAY:
        case JSON_OBJECT:
            INIT_JSON_LIST_HEAD(&item->value.head);
            if (unlikely(val_offset == dom_cnt)) {
                break;
            }

            if (unlikely(item_depth >= item_total - 1)) {
                item_total += JSON_ITEM_NUM_PLUS_DEF;
                item_array = _rjson_json_item_array_realloc(item_array, stack_array, item_total);
                if (!item_array) {
                    goto err;
                }
            }

            ++item_depth;
            item_array[item_depth].rjson = dom_cnt - 1;
            item_array[item_depth].json = item;

            if (pitem)
                json_list_add_tail(&item->list, &pitem->value.head);
            pitem = item;
            parent = dom_cnt - 1;
            parent_end = val_offset;
            if (!*root) {
                *root = item;
            }
            item = NULL;
            continue;

        case JSON_STRING:
            if (likely(val_value)) {
                if (likely(!val_escaped)) {
                    item->value.vstr = val_str;
                    item->istr.len = val_value;
                    val_str[val_value] = '\0';
                } else {
                    len = json_escaped_mv_str(val_str, val_value);
                    if (unlikely(len < 0)) {
                        JsonErr("strmove failed!\n");
                        goto err;
                    }
                    item->value.vstr = val_str;
                    item->istr.escaped = 1;
                    item->istr.len = len;
                }
            }
            break;

        case JSON_BINARY:
            if (likely(val_value)) {
                item->value.vbin = (void *)val_str;
                item->istr.len = val_value;
            }
            break;

        case JSON_RNUM:
            if (likely(!val_escaped)) {
                json_type_t type;
                jnum_parse_num(val_str, (jnum_type_t *)&type, (jnum_value_t *)&item->value.vnum);
                item->ikey.type = type;
                if (unlikely(type == JSON_NULL)) {
                    JsonErr("Not number!\n");
                    goto err;
                }
            } else {
                item->ikey.type = JSON_DOUBLE;
                switch (val_value) {
                case JNUM_NAN: item->value.vnum.vlhex = 0x7FF0000000000001; break;
                case JNUM_INF: item->value.vnum.vlhex = 0x7FF0000000000000; break;
                case JNUM_NINF: item->value.vnum.vlhex = 0xFFF0000000000000; break;
                default: goto err;
                }
            }
            break;

        case JSON_BOOL:
            item->value.vnum.vbool = val_value != 0;
            break;

        case JSON_NULL:
            break;

        default:
            goto err;
        }

        if (!*root) {
            *root = item;
        }
        if (pitem) {
            json_list_add_tail(&item->list, &pitem->value.head);
            item = NULL;
        }

        if (item_depth >= 0) {
next:
            if (dom_cnt == parent_end) {
                if (item_depth > 0) {
                    --item_depth;
                    parent = item_array[item_depth].rjson;
                    pitem = item_array[item_depth].json;
                    parent_item = dom_ptr + parent;
                    parent_end = parent_item->offset;
                    goto next;
                } else {
                    goto end;
                }
            }
        } else {
            goto end;
        }
    }

end:
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return 0;
err:
    if (item_array && item_array != stack_array) {
       json_free(item_array);
    }
    return -1;
}

json_object *rjson_to_mutdom(rjson_dom_t *dom, json_mem_t *mem, bool reuse)
{
    int ret = 0;
    json_object *json = NULL;

    if (unlikely(!dom || !dom->ptr || !dom->offset))
        return NULL;
    if (!mem) {
        ret = rjson_to_mutdom_copy(dom, &json, NULL);
    } else {
        rjson_mem_t *orig = &dom->mems[0];
        if (!mem->valid) {
            size_t mem_size = 0;
            pjson_memory_init(mem);
            mem_size = dom->offset * sizeof(json_object) * 3 >> 2;
            if (mem_size < JSON_POOL_MEM_SIZE_DEF)
                mem_size = JSON_POOL_MEM_SIZE_DEF;
            mem->obj_mgr.mem_size = mem_size;

            mem_size = orig->size / JSON_PARSE_NUM_DIV_DEF;
            if (mem_size < JSON_POOL_MEM_SIZE_DEF)
                mem_size = JSON_POOL_MEM_SIZE_DEF;
            mem->key_mgr.mem_size = mem_size;
            mem->str_mgr.mem_size = mem_size;
        }
        if (!reuse)
            ret = rjson_to_mutdom_copy(dom, &json, mem);
        else
            ret = rjson_to_mutdom_reuse(dom, &json, mem);
    }

    if (ret < 0) {
        if (mem) {
            pjson_memory_free(mem);
        } else {
            json_del_object(json);
        }
        json = NULL;
    }

    return json;
}
#endif
