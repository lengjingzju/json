#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "yyjson.h"

#if !defined(_MSC_VER)
#include <unistd.h>
#else
#include <windows.h>
#include <io.h>
#define access                          _access
#define unlink                          _unlink
#define F_OK                            0
#pragma warning(disable: 4996)
#endif

#define _fmalloc       malloc
#define _ffree         free
#define _fclose_fp(fp) do {if (fp) fclose(fp); fp = NULL; } while(0)
#define _free_ptr(ptr) do {if (ptr) _ffree(ptr); ptr = NULL; } while(0)

#define YYJSON_TEST_MODE_NUM  4
#define YYJSON_REPEAT_MODE   0       /* default: the default read configuration */

// gcc -O2 -Isrc -o yyjson yyjson_test.c src/yyjson.c

static char s_dst_json_path[256] = {0};
static char *s_print_str = NULL;
static size_t s_print_size = 0;

/* Keep the results alive so that the compiler cannot eliminate the work. */
static volatile unsigned long long s_sink = 0;

/* Parse modes, one per yyjson read configuration. */
static const char *s_mode_names[YYJSON_TEST_MODE_NUM] = {
    "default", "insitu", "pool", "insitu_pool"
};
static const yyjson_read_flag s_read_flags[YYJSON_TEST_MODE_NUM] = {
    0, YYJSON_READ_INSITU, 0, YYJSON_READ_INSITU
};
static const int s_use_pool[YYJSON_TEST_MODE_NUM] = {0, 0, 1, 1};
static const int s_insitu[YYJSON_TEST_MODE_NUM]   = {0, 1, 0, 1};

static unsigned int _system_ms_get(void)
{
#if !defined(_MSC_VER)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
#else
    static LARGE_INTEGER freq = {0};
    static int freq_initialized = 0;
    if (!freq_initialized) {
        QueryPerformanceFrequency(&freq);
        freq_initialized = 1;
    }

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (unsigned int)((counter.QuadPart * 1000) / freq.QuadPart);
#endif
}

static unsigned long long _system_ns_get(void)
{
#if !defined(_MSC_VER)
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000000 + ts.tv_nsec;
#else
    static LARGE_INTEGER freq = {0};
    static int freq_initialized = 0;
    if (!freq_initialized) {
        QueryPerformanceFrequency(&freq);
        freq_initialized = 1;
    }

    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return (unsigned long long)((counter.QuadPart * 1000000000ULL) / freq.QuadPart);
#endif
}

int copy_data_to_file(char *data, size_t size, const char *dst)
{
    int ret = -1;
    FILE *wfp = NULL;

    if (!data || !dst)
        return -1;
    if ((wfp = fopen(dst, "wb+")) == NULL)
        return -1;
    if (size == fwrite(data, 1, size, wfp))
        ret = 0;
    _fclose_fp(wfp);
    if (ret < 0 && access(dst, F_OK) == 0)
        unlink(dst);

    return ret;
}

/* The buffer is padded by YYJSON_PADDING_SIZE bytes for YYJSON_READ_INSITU,
 * and `*size` is the real file length without the padding. */
int read_file_to_data(const char *src, char **data, size_t *size)
{
    FILE *rfp = NULL;
    size_t total = 0;

    if (!src || !data)
        return -1;

    if (!size)
        size = &total;
    *data = NULL, *size = 0;

    if ((rfp = fopen(src, "rb")) == NULL)
        return -1;
    fseek(rfp, 0, SEEK_END);
    *size = ftell(rfp);
    fseek(rfp, 0, SEEK_SET);
    if (*size == 0)
        goto err;

    if ((*data = (char *)_fmalloc(*size + YYJSON_PADDING_SIZE + 1)) == NULL)
        goto err;
    if (*size != fread(*data, 1, *size, rfp))
        goto err;

    memset(*data + *size, 0, YYJSON_PADDING_SIZE + 1);
    _fclose_fp(rfp);
    return 0;
err:
    _fclose_fp(rfp);
    _free_ptr(*data);
    *size = 0;
    return -1;
}

int read_file_data_free(char **data, size_t *size)
{
    if (data)
        _free_ptr(*data);
    if (size)
        *size = 0;
    return 0;
}

static void usage_print(const char *func)
{
#define ANY_JSON_NAME "x.json"
    printf("Usage:  %s <%s> <num> <diswr/print>\n", func, ANY_JSON_NAME);
    printf("\t%s %s  1 ==> test yyjson_read() [default]\n", func, ANY_JSON_NAME);
    printf("\t%s %s  2 ==> test yyjson_read_opts() [insitu]\n", func, ANY_JSON_NAME);
    printf("\t%s %s  3 ==> test yyjson_alc_pool_init() [pool]\n", func, ANY_JSON_NAME);
    printf("\t%s %s  4 ==> test yyjson_alc_pool_init() [insitu_pool]\n", func, ANY_JSON_NAME);
    printf("\t%s %s  <1-4>:mut ==> convert to mutable doc by yyjson_doc_mut_copy()\n", func, ANY_JSON_NAME);
    printf("\t%s %s  <1-4>[:mut] diswr ==> test without write data to file\n", func, ANY_JSON_NAME);

    printf("\t%s %s >4 ==> test yyjson parse() <num> times [default]\n", func, ANY_JSON_NAME);
    printf("\t%s %s >4 print ==> test yyjson format/unformat() <num> times\n", func, ANY_JSON_NAME);
    printf("\t%s %s >4:mode ==> test <default|insitu|pool|insitu_pool> <num> times\n", func, ANY_JSON_NAME);
    printf("\t%s %s >4:mode print ==> parse with mode, then repeat format/unformat\n", func, ANY_JSON_NAME);
    printf("\t%s %s >4:mut[:mode] [print] ==> repeat with mutable doc conversion\n", func, ANY_JSON_NAME);
    printf("Usage:  %s 0 ==> test yyjson_mut_write()\n", func);
}

/* Parse all colon-separated suffixes of <num>:..., so that `mut` and the
 * mode name can appear in any order (e.g. 1000:mut:insitu_pool). */
static int yyjson_suffix_parse(const char *arg, int *mut, int *mode)
{
    int i = 0, hit = 0;
    char seg[32] = {0};
    const char *p = strchr(arg, ':');

    *mut = 0;
    *mode = YYJSON_REPEAT_MODE;
    while (p) {
        size_t len = 0;
        const char *q = strchr(++p, ':');
        len = q ? (size_t)(q - p) : strlen(p);
        if (len == 0 || len >= sizeof(seg))
            return -1;
        memcpy(seg, p, len);
        seg[len] = 0;

        if (strcmp(seg, "mut") == 0) {
            *mut = 1;
        } else {
            hit = -1;
            for (i = 0; i < YYJSON_TEST_MODE_NUM; ++i) {
                if (strcmp(seg, s_mode_names[i]) == 0) {
                    *mode = i;
                    hit = 0;
                    break;
                }
            }
            if (hit < 0)
                return -1;
        }
        p = q;
    }
    return 0;
}

/* One parse with the selected read configuration. The pool allocator is
 * re-initialized on every call, just like pjson_memory_refresh(). */
static yyjson_doc *yyjson_parse_mode(char *data, size_t size, int mode,
    void *pool, size_t poolsz)
{
    if (s_use_pool[mode]) {
        yyjson_alc alc;
        yyjson_alc_pool_init(&alc, pool, poolsz);
        return yyjson_read_opts(data, size, s_read_flags[mode], &alc, NULL);
    }
    return yyjson_read(data, size, s_read_flags[mode]);
}

static char *yyjson_print_mode(yyjson_doc *doc, yyjson_mut_doc *mut_doc,
    yyjson_write_flag flag, size_t *len)
{
    if (mut_doc)
        return yyjson_mut_write(mut_doc, flag, len);
    return yyjson_write(doc, flag, len);
}

static unsigned long long yyjson_consume(yyjson_doc *doc, yyjson_mut_doc *mut_doc)
{
    if (mut_doc) {
        yyjson_mut_val *root = yyjson_mut_doc_get_root(mut_doc);
        if (!root)
            return 0;
        return (unsigned long long)yyjson_mut_get_type(root)
             + (unsigned long long)yyjson_mut_get_len(root)
             + (unsigned long long)yyjson_mut_get_subtype(root);
    }
    if (doc) {
        yyjson_val *root = yyjson_doc_get_root(doc);
        if (!root)
            return 0;
        return (unsigned long long)yyjson_get_type(root)
             + (unsigned long long)yyjson_get_len(root)
             + (unsigned long long)yyjson_get_subtype(root);
    }
    return 0;
}

int test_yyjson_mut_print(void)
{
    yyjson_mut_doc *doc = NULL;
    yyjson_mut_val *obj = NULL;

    doc = yyjson_mut_doc_new(NULL);
    if (!doc)
        return -1;
    obj = yyjson_mut_obj(doc);
    yyjson_mut_obj_add_str(doc, obj, "Name", "LengJing");
    yyjson_mut_obj_add_int(doc, obj, "Age", 30);
    yyjson_mut_obj_add_str(doc, obj, "Phone", "18368887550");
    yyjson_mut_doc_set_root(doc, obj);

    s_print_str = yyjson_mut_write(doc, YYJSON_WRITE_PRETTY, &s_print_size);
    printf("%s\n", s_print_str ? s_print_str : "");
    _ffree(s_print_str);
    s_print_str = NULL;
    yyjson_mut_doc_free(doc);

    return 0;
}

int test_yyjson_parse_print(const char *file, int choice, bool diswr, int mut)
{
    size_t size = 0, poolsz = 0;
    char *data = NULL;
    void *pool = NULL;
    yyjson_doc *doc = NULL;
    yyjson_mut_doc *mut_doc = NULL;
    unsigned int ms[8] = {0};
    int mode = choice - 1;

    ms[0] = _system_ms_get();
    if (read_file_to_data(file, &data, &size) < 0) {
        printf("read file %s failed!\n", file);
        return -1;
    }

    if (s_use_pool[mode]) {
        poolsz = yyjson_read_max_memory_usage(size, s_read_flags[mode]) + 1024;
        pool = _fmalloc(poolsz);
        if (!pool) {
            printf("malloc pool (%u) failed!\n", (unsigned int)poolsz);
            read_file_data_free(&data, &size);
            return -1;
        }
    }

    ms[1] = _system_ms_get();
    doc = yyjson_parse_mode(data, size, mode, pool, poolsz);
    if (!doc) {
        printf("parse json file %s failed!\n", file);
        _free_ptr(pool);
        read_file_data_free(&data, &size);
        return -1;
    }
    if (mut) {
        /* The conversion belongs to the parse stage: the printable tree is
         * the editable DOM, just like LJSON's json_object tree. */
        mut_doc = yyjson_doc_mut_copy(doc, NULL);
        if (!mut_doc) {
            printf("convert to mutable doc failed!\n");
            yyjson_doc_free(doc);
            _free_ptr(pool);
            read_file_data_free(&data, &size);
            return -1;
        }
    }
    s_sink += yyjson_consume(doc, mut_doc);

    ms[2] = _system_ms_get();
    snprintf(s_dst_json_path, sizeof(s_dst_json_path), "%s-%d.format.json", file, choice);
    s_print_size = 0;
    s_print_str = yyjson_print_mode(doc, mut_doc, YYJSON_WRITE_PRETTY, &s_print_size);

    ms[3] = _system_ms_get();
    if (s_print_str) {
        if (!diswr)
            copy_data_to_file(s_print_str, s_print_size, s_dst_json_path);
        _ffree(s_print_str);
        s_print_str = NULL;
    }

    ms[4] = _system_ms_get();
    ms[5] = ms[4];
    snprintf(s_dst_json_path, sizeof(s_dst_json_path), "%s-%d.unformat.json", file, choice);
    s_print_size = 0;
    s_print_str = yyjson_print_mode(doc, mut_doc, YYJSON_WRITE_NOFLAG, &s_print_size);

    ms[6] = _system_ms_get();
    if (s_print_str) {
        if (!diswr)
            copy_data_to_file(s_print_str, s_print_size, s_dst_json_path);
        _ffree(s_print_str);
        s_print_str = NULL;
    }
    ms[7] = _system_ms_get();

    if (!diswr) {
        printf("[%s] %d. read=%-5d parse=%-5d format=%-5d write=%-5d unformat=%-5d write=%-5d\n",
            mut ? "mut" : "unm", choice, ms[1]-ms[0], ms[2]-ms[1], ms[3]-ms[2], ms[4]-ms[3], ms[6]-ms[5], ms[7]-ms[6]);
    } else {
        printf("[%s] %d. read=%-5d parse=%-5d format=%-5d unformat=%-5d\n",
            mut ? "mut" : "unm", choice, ms[1]-ms[0], ms[2]-ms[1], ms[3]-ms[2], ms[6]-ms[5]);
    }

    if (mut_doc)
        yyjson_mut_doc_free(mut_doc);
    yyjson_doc_free(doc);
    _free_ptr(pool);
    read_file_data_free(&data, &size);
    return 0;
}

int test_yyjson_parse_repeat(const char *file, int times, int mode, int mut)
{
    int i = 0;
    size_t size = 0, poolsz = 0, cap = 0;
    char *data = NULL, *orig = NULL;
    void *pool = NULL;
    yyjson_doc *doc = NULL;
    yyjson_mut_doc *mut_doc = NULL;
    unsigned long long total_ns = 0, last_ns = 0;

    if (read_file_to_data(file, &data, &size) < 0) {
        printf("read file %s failed!\n", file);
        return -1;
    }
    cap = size + YYJSON_PADDING_SIZE + 1;

    if (s_use_pool[mode]) {
        poolsz = yyjson_read_max_memory_usage(size, s_read_flags[mode]) + 1024;
        pool = _fmalloc(poolsz);
        if (!pool) {
            printf("malloc pool (%u) failed!\n", (unsigned int)poolsz);
            read_file_data_free(&data, &size);
            return -1;
        }
    }
    if (s_insitu[mode]) {
        /* INSITU overwrites the input, so restore it before each round. */
        orig = (char *)_fmalloc(cap);
        if (!orig) {
            printf("malloc (%u) failed!\n", (unsigned int)cap);
            _free_ptr(pool);
            read_file_data_free(&data, &size);
            return -1;
        }
        memcpy(orig, data, cap);
    }

    for (i = 0; i < times; ++i) {
        if (s_insitu[mode])
            memcpy(data, orig, cap);
        last_ns = _system_ns_get();
        doc = yyjson_parse_mode(data, size, mode, pool, poolsz);
        (void)doc; // prevent warning
        if (mut && doc)
            mut_doc = yyjson_doc_mut_copy(doc, NULL);
        s_sink += yyjson_consume(doc, mut_doc);
        if (mut_doc) {
            yyjson_mut_doc_free(mut_doc);
            mut_doc = NULL;
        }
        if (doc)
            yyjson_doc_free(doc);
        total_ns += _system_ns_get() - last_ns;
    }

    double speed = (double)(size * times) / (1.024 * 1.024 * 1.024 * total_ns);
    printf("YYJSON [%s%s] parse: speed=%.4g GB/s cost=%llu ns | file=%u B\n",
        s_mode_names[mode], mut ? ":mut" : "", speed, total_ns, (unsigned int)size);
    _free_ptr(orig);
    _free_ptr(pool);
    read_file_data_free(&data, &size);

    return 0;
}

int test_yyjson_print_repeat(const char *file, int times, int mode, int mut)
{
    int i = 0;
    size_t size = 0, poolsz = 0, len1 = 0, len2 = 0;
    char *data = NULL;
    void *pool = NULL;
    yyjson_doc *doc = NULL;
    yyjson_mut_doc *mut_doc = NULL;

    unsigned long long format_ns = 0, unformat_ns = 0;
    unsigned long long ns1 = 0, ns2 = 0, ns3 = 0;

    if (read_file_to_data(file, &data, &size) < 0) {
        printf("read file %s failed!\n", file);
        return -1;
    }

    if (s_use_pool[mode]) {
        poolsz = yyjson_read_max_memory_usage(size, s_read_flags[mode]) + 1024;
        pool = _fmalloc(poolsz);
        if (!pool) {
            printf("malloc pool (%u) failed!\n", (unsigned int)poolsz);
            read_file_data_free(&data, &size);
            return -1;
        }
    }

    doc = yyjson_parse_mode(data, size, mode, pool, poolsz);
    if (!doc) {
        _free_ptr(pool);
        read_file_data_free(&data, &size);
        printf("parse json file %s failed!\n", file);
        return -1;
    }
    if (mut) {
        mut_doc = yyjson_doc_mut_copy(doc, NULL);
        if (!mut_doc) {
            printf("convert to mutable doc failed!\n");
            yyjson_doc_free(doc);
            _free_ptr(pool);
            read_file_data_free(&data, &size);
            return -1;
        }
    }

    for (i = 0; i < times; ++i) {
        ns1 = _system_ns_get();
        len1 = 0;
        s_print_str = yyjson_print_mode(doc, mut_doc, YYJSON_WRITE_PRETTY, &len1);

        ns2 = _system_ns_get();
        if (s_print_str) {
            s_sink += (unsigned long long)(unsigned char)s_print_str[0];
            _ffree(s_print_str);
            s_print_str = NULL;
        }
        len2 = 0;
        s_print_str = yyjson_print_mode(doc, mut_doc, YYJSON_WRITE_NOFLAG, &len2);

        ns3 = _system_ns_get();
        if (s_print_str) {
            s_sink += (unsigned long long)(unsigned char)s_print_str[0];
            _ffree(s_print_str);
            s_print_str = NULL;
        }
        format_ns += ns2 - ns1;
        unformat_ns += ns3 - ns2;
    }

    double speed = (double)(size * times) / (1.024 * 1.024 * 1.024 * format_ns);
    printf("YYJSON [%s%s] format: speed=%.4g GB/s cost=%llu ns size=%u B\n",
        s_mode_names[mode], mut ? ":mut" : "", speed, format_ns, (unsigned int)len1);
    speed = (double)(size * times) / (1.024 * 1.024 * 1.024 * unformat_ns);
    printf("            unformat: speed=%.4g GB/s cost=%llu ns size=%u B | file=%u B\n",
        speed, unformat_ns, (unsigned int)len2, (unsigned int)size);

    if (mut_doc)
        yyjson_mut_doc_free(mut_doc);
    yyjson_doc_free(doc);
    _free_ptr(pool);
    read_file_data_free(&data, &size);

    return 0;
}

int main(int argc, char *argv[])
{
    int choice = 0, mode = YYJSON_REPEAT_MODE, mut = 0;
    char *file = NULL;
    bool diswr = false;
    bool print = false;

    if (argc == 2) {
        choice = atoi(argv[1]);
        if (choice == 0) {
            test_yyjson_mut_print();
            return 0;
        } else {
            goto err;
        }
    }
    if (argc != 3 && argc != 4)
        goto err;

    file = argv[1];
    if (strlen(file) == 0 || access(file, F_OK) != 0) {
        printf("%s is not exist!\n", file);
        goto err;
    }
    choice = atoi(argv[2]);
    if (choice <= 0)
        goto err;
    if (yyjson_suffix_parse(argv[2], &mut, &mode) < 0)
        goto err;
    if (argc == 4) {
        if (strcmp(argv[3], "diswr") == 0) {
            diswr = true;
        } else if (strcmp(argv[3], "print") == 0) {
            print = true;
        }
    }

    if (choice > YYJSON_TEST_MODE_NUM) {
        if (!print)
            return test_yyjson_parse_repeat(file, choice, mode, mut);
        else
            return test_yyjson_print_repeat(file, choice, mode, mut);
    }

    return test_yyjson_parse_print(file, choice, diswr, mut);

err:
    usage_print(argv[0]);
    return -1;
}

