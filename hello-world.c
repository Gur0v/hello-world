#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#  define HW_C11
#  define HW_NORETURN    _Noreturn
#  define HW_ALIGNAS(n)  _Alignas(n)
#  define HW_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#  define HW_C99
#  define HW_NORETURN
#  define HW_ALIGNAS(n)
#  define HW_STATIC_ASSERT(cond, msg) typedef char hw_sa_[(cond) ? 1 : -1]
#else
#  define HW_C89
#  define HW_NORETURN
#  define HW_ALIGNAS(n)
#  define HW_STATIC_ASSERT(cond, msg) typedef char hw_sa_[(cond) ? 1 : -1]
#endif

#if defined(_WIN32) || defined(_WIN64)
#  define HW_PLATFORM_WINDOWS
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <io.h>
#elif defined(__APPLE__)
#  define HW_PLATFORM_APPLE
#  define HW_PLATFORM_POSIX
#  include <unistd.h>
#  include <sys/uio.h>
#elif defined(__linux__)
#  define HW_PLATFORM_LINUX
#  define HW_PLATFORM_POSIX
#  include <unistd.h>
#  include <sys/uio.h>
#elif defined(__unix__)
#  define HW_PLATFORM_UNIX
#  define HW_PLATFORM_POSIX
#  include <unistd.h>
#else
#  define HW_PLATFORM_UNKNOWN
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define HW_LIKELY(x)    __builtin_expect(!!(x), 1)
#  define HW_UNLIKELY(x)  __builtin_expect(!!(x), 0)
#  define HW_PURE         __attribute__((pure))
#  define HW_COLD         __attribute__((cold))
#  define HW_HOT          __attribute__((hot))
#  define HW_UNUSED       __attribute__((unused))
#  define HW_NOINLINE     __attribute__((noinline))
#  define HW_PRINTF(a,b)  __attribute__((format(printf, a, b)))
#else
#  define HW_LIKELY(x)   (x)
#  define HW_UNLIKELY(x) (x)
#  define HW_PURE
#  define HW_COLD
#  define HW_HOT
#  define HW_UNUSED
#  define HW_NOINLINE
#  define HW_PRINTF(a,b)
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <limits.h>
#include <errno.h>
#include <assert.h>
#include <setjmp.h>
#include <signal.h>
#include <time.h>

#include <stdarg.h>
#include <stdint.h>

#ifdef HW_C99
#  include <stdbool.h>
#  include <inttypes.h>
#else
#  if defined(__STDC_VERSION__) && __STDC_VERSION__ < 202311L \
   && !defined(__bool_true_false_are_defined) && !defined(__cplusplus)
     typedef int bool;
#    define true  1
#    define false 0
#  endif
#endif

#ifndef UINT64_C
#  define UINT64_C(c) ((uint64_t)(c ## ULL))
#endif

HW_STATIC_ASSERT(CHAR_BIT == 8, "require 8-bit bytes");
HW_STATIC_ASSERT(sizeof(uint32_t) == 4, "require 32-bit uint32_t");
HW_STATIC_ASSERT(sizeof(size_t) >= 4, "require at least 32-bit size_t");

#define HW_ARENA_BLOCK_SIZE  4096U
#define HW_WRITER_BUF_CAP    512U
#define HW_LOG_BUF_CAP       256U
#define HW_MAX_FRAMES        16U
#define HW_VERSION_MAJOR     1
#define HW_VERSION_MINOR     0
#define HW_VERSION_PATCH     0

#define HW_ARRAY_LEN(a)      (sizeof(a) / sizeof((a)[0]))
#define HW_MIN(a, b)         ((a) < (b) ? (a) : (b))
#define HW_MAX(a, b)         ((a) > (b) ? (a) : (b))
#define HW_UNUSED_VAR(x)     ((void)(x))
#define HW_STRINGIFY(x)      #x
#define HW_TOSTRING(x)       HW_STRINGIFY(x)
#define HW_LOCATION          __FILE__ ":" HW_TOSTRING(__LINE__)

typedef uint8_t  byte_t;
typedef uint32_t rune_t;
typedef uint64_t hash_t;
typedef int32_t  status_t;

typedef enum {
    ERR_NONE       = 0
  , ERR_IO         = 1
  , ERR_ALLOC      = 2
  , ERR_ENCODE     = 3
  , ERR_WRITE      = 4
  , ERR_OVERFLOW   = 5
  , ERR_INVALID    = 6
  , ERR_PLATFORM   = 7
  , ERR_SIGNAL     = 8
  , ERR_CHECKSUM   = 9
  , ERR_FLUSH      = 10
  , ERR_COUNT
} ErrorCode;

static const char * const ERROR_STRINGS[ERR_COUNT] = {
    "none"
  , "io"
  , "alloc"
  , "encode"
  , "write"
  , "overflow"
  , "invalid"
  , "platform"
  , "signal"
  , "checksum"
  , "flush"
};

typedef struct StackFrame {
    const char   *file
  ; unsigned int  line
  ; const char   *func
  ;
} StackFrame;

typedef struct Error {
    ErrorCode  code
  ; const char *msg
  ; int         sys_errno
  ; StackFrame  trace[HW_MAX_FRAMES]
  ; size_t      depth
  ;
} Error;

#define MAKE_ERR(code, msg) error_make_((code), (msg), __FILE__, __LINE__, \
                                        (const char *)(__func__ + 0))
#define ERR_PROPAGATE(e, ctx) error_push_frame_(&(e), __FILE__, __LINE__, \
                                                (const char *)(__func__ + 0))
#define ERR_OK(e) ((e).code == ERR_NONE)

static Error
error_make_(ErrorCode code, const char *msg,
            const char *file, unsigned int line, const char *func) {
    Error e;
    memset(&e, 0, sizeof(e));
    e.code          = code;
    e.msg           = msg;
    e.sys_errno     = errno;
    e.trace[0].file = file;
    e.trace[0].line = line;
    e.trace[0].func = func;
    e.depth         = 1;
    return e;
}

static void
error_push_frame_(Error *e, const char *file, unsigned int line, const char *func) {
    if (e->depth < HW_MAX_FRAMES) {
        e->trace[e->depth].file = file;
        e->trace[e->depth].line = line;
        e->trace[e->depth].func = func;
        e->depth++;
    }
}

static const char *
error_name(ErrorCode code) {
    if ((size_t)code < ERR_COUNT) return ERROR_STRINGS[code];
    return "unknown";
}

typedef struct {
    byte_t  *data
  ; size_t   len
  ; size_t   cap
  ;
} ByteSlice;

typedef struct {
    const rune_t *codepoints
  ; size_t        len
  ;
} RuneSlice;

typedef struct ArenaBlock {
    struct ArenaBlock *next
  ; size_t             used
  ; size_t             cap
  ; HW_ALIGNAS(16)
    byte_t             storage[HW_ARENA_BLOCK_SIZE]
  ;
} ArenaBlock;

typedef struct {
    ArenaBlock *head
  ; size_t      total_alloc
  ; size_t      total_used
  ; size_t      num_blocks
  ;
} Arena;

static Error
arena_init(Arena *a) {
    ArenaBlock *blk;
    memset(a, 0, sizeof(*a));
    blk = (ArenaBlock *)malloc(sizeof(ArenaBlock));
    if (HW_UNLIKELY(!blk)) return MAKE_ERR(ERR_ALLOC, "arena init failed");
    blk->next       = NULL;
    blk->used       = 0;
    blk->cap        = HW_ARENA_BLOCK_SIZE;
    a->head         = blk;
    a->total_alloc  = sizeof(ArenaBlock);
    a->num_blocks   = 1;
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static void *
arena_alloc(Arena *a, size_t sz, size_t align) {
    ArenaBlock *blk;
    uintptr_t   ptr;
    size_t      pad;

    if (sz == 0) sz = 1;
    if (align == 0) align = 1;

    blk = a->head;
    ptr = (uintptr_t)(blk->storage + blk->used);
    pad = (align - (ptr % align)) % align;

    if (blk->used + pad + sz > blk->cap) {
        ArenaBlock *new_blk = (ArenaBlock *)malloc(sizeof(ArenaBlock));
        if (HW_UNLIKELY(!new_blk)) return NULL;
        new_blk->next  = blk;
        new_blk->used  = 0;
        new_blk->cap   = HW_MAX(HW_ARENA_BLOCK_SIZE, sz);
        a->head        = new_blk;
        a->total_alloc += sizeof(ArenaBlock);
        a->num_blocks++;
        blk = new_blk;
        ptr = (uintptr_t)(blk->storage);
        pad = 0;
    }

    blk->used      += pad + sz;
    a->total_used  += pad + sz;
    return (void *)(ptr + pad);
}

static void
arena_free(Arena *a) {
    ArenaBlock *blk = a->head;
    while (blk) {
        ArenaBlock *next = blk->next;
        free(blk);
        blk = next;
    }
    memset(a, 0, sizeof(*a));
}

static Error
slice_alloc_in(Arena *a, size_t cap, ByteSlice *out) {
    out->data = (byte_t *)arena_alloc(a, cap == 0 ? 1 : cap, sizeof(byte_t));
    if (HW_UNLIKELY(!out->data)) return MAKE_ERR(ERR_ALLOC, "slice alloc failed");
    out->len  = 0;
    out->cap  = cap;
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error
slice_push(Arena *a, ByteSlice *s, byte_t b) {
    if (HW_UNLIKELY(s->len >= s->cap)) {
        size_t   new_cap  = (s->cap == 0) ? 8 : s->cap * 2;
        byte_t  *new_data = (byte_t *)arena_alloc(a, new_cap, sizeof(byte_t));
        if (HW_UNLIKELY(!new_data)) return MAKE_ERR(ERR_ALLOC, "slice grow failed");
        memcpy(new_data, s->data, s->len);
        s->data = new_data;
        s->cap  = new_cap;
    }
    s->data[s->len++] = b;
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static HW_PURE hash_t
fnv1a_hash(const byte_t *data, size_t len) {
    hash_t h = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0; i < len; ++i) {
        h ^= (hash_t)data[i];
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static HW_PURE uint32_t
crc32_byte(uint32_t crc, byte_t b) {
    uint32_t i;
    crc ^= (uint32_t)b;
    for (i = 0; i < 8; ++i)
        crc = (crc >> 1) ^ (0xEDB88320U & (uint32_t)(-(int32_t)(crc & 1U)));
    return crc;
}

static HW_PURE uint32_t
crc32(const byte_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    size_t   i;
    for (i = 0; i < len; ++i)
        crc = crc32_byte(crc, data[i]);
    return crc ^ 0xFFFFFFFFU;
}

typedef struct {
    uint32_t  crc
  ; hash_t    fnv
  ; size_t    byte_len
  ; size_t    rune_count
  ;
} Checksum;

static Checksum
checksum_compute(const byte_t *data, size_t len, size_t rune_count) {
    Checksum c;
    c.crc        = crc32(data, len);
    c.fnv        = fnv1a_hash(data, len);
    c.byte_len   = len;
    c.rune_count = rune_count;
    return c;
}

static bool
checksum_eq(const Checksum *a, const Checksum *b) {
    return a->crc        == b->crc
        && a->fnv        == b->fnv
        && a->byte_len   == b->byte_len
        && a->rune_count == b->rune_count;
}

static Error
utf8_encode_rune(Arena *a, rune_t r, ByteSlice *out) {
    if (HW_LIKELY(r <= 0x7FU)) {
        return slice_push(a, out, (byte_t)r);
    } else if (r <= 0x7FFU) {
        Error e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0xC0U | (r >> 6U        ))))) return e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0x80U | (r & 0x3FU      ))))) return e;
    } else if (r <= 0xFFFFU) {
        Error e;
        if (r >= 0xD800U && r <= 0xDFFFU) return MAKE_ERR(ERR_ENCODE, "surrogate codepoint");
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0xE0U | (r >> 12U        ))))) return e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0x80U | ((r >> 6U) & 0x3FU))))) return e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0x80U | (r & 0x3FU        ))))) return e;
    } else if (r <= 0x10FFFFU) {
        Error e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0xF0U | (r >> 18U         ))))) return e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0x80U | ((r >> 12U) & 0x3FU))))) return e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0x80U | ((r >>  6U) & 0x3FU))))) return e;
        if (!ERR_OK(e = slice_push(a, out, (byte_t)(0x80U | (r & 0x3FU        ))))) return e;
    } else {
        return MAKE_ERR(ERR_ENCODE, "codepoint out of unicode range");
    }
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error
utf8_encode(Arena *a, const RuneSlice *rs, ByteSlice *out, Checksum *cs) {
    size_t i;
    Error  e;
    for (i = 0; i < rs->len; ++i) {
        e = utf8_encode_rune(a, rs->codepoints[i], out);
        if (!ERR_OK(e)) { ERR_PROPAGATE(e, "utf8_encode"); return e; }
    }
    *cs = checksum_compute(out->data, out->len, rs->len);
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

typedef enum {
    LOG_DEBUG = 0
  , LOG_INFO  = 1
  , LOG_WARN  = 2
  , LOG_ERROR = 3
  , LOG_FATAL = 4
  ,
} LogLevel;

static const char * const LOG_LEVEL_NAMES[] = {
    "DEBUG", "INFO", "WARN", "ERROR", "FATAL"
};

typedef struct {
    FILE      *sink
  ; LogLevel   min_level
  ; bool       enabled
  ;
} Logger;

static Logger g_logger = { NULL, LOG_DEBUG, false };

static void HW_COLD HW_PRINTF(3, 4)
log_write(LogLevel level, const char *loc, const char *fmt, ...) {
    va_list  ap;
    char     buf[HW_LOG_BUF_CAP];
    int      n;

    if (!g_logger.enabled || level < g_logger.min_level) return;

    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    HW_UNUSED_VAR(n);
    fprintf(g_logger.sink, "[%s] (%s) %s\n", LOG_LEVEL_NAMES[level], loc, buf);
}

#define LOG_DEBUG_F(fmt, ...) log_write(LOG_DEBUG, HW_LOCATION, fmt, ##__VA_ARGS__)
#define LOG_INFO_F(fmt, ...)  log_write(LOG_INFO,  HW_LOCATION, fmt, ##__VA_ARGS__)
#define LOG_WARN_F(fmt, ...)  log_write(LOG_WARN,  HW_LOCATION, fmt, ##__VA_ARGS__)
#define LOG_ERROR_F(fmt, ...) log_write(LOG_ERROR, HW_LOCATION, fmt, ##__VA_ARGS__)

typedef Error (*TransformFn)(Arena *, const ByteSlice *, ByteSlice *);

static Error
transform_identity(Arena *a, const ByteSlice *in, ByteSlice *out) {
    size_t i;
    Error  e;
    HW_UNUSED_VAR(a);
    for (i = 0; i < in->len; ++i) {
        e = slice_push(a, out, in->data[i]);
        if (!ERR_OK(e)) return e;
    }
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error
transform_add_bom(Arena *a, const ByteSlice *in, ByteSlice *out) {
    static const byte_t BOM[3] = { 0xEF, 0xBB, 0xBF };
    size_t i;
    Error  e;
    for (i = 0; i < 3; ++i) {
        e = slice_push(a, out, BOM[i]);
        if (!ERR_OK(e)) return e;
    }
    for (i = 0; i < in->len; ++i) {
        e = slice_push(a, out, in->data[i]);
        if (!ERR_OK(e)) return e;
    }
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

typedef struct {
    const char   *name
  ; TransformFn   fn
  ;
} TransformEntry;

static const TransformEntry TRANSFORM_TABLE[] = {
    { "identity", transform_identity }
  , { "bom",      transform_add_bom  }
  ,
};

static Error
pipeline_run( Arena           *a
            , const ByteSlice *in
            , ByteSlice       *out
            , TransformFn      fn ) {
    Error e = fn(a, in, out);
    if (!ERR_OK(e)) ERR_PROPAGATE(e, "pipeline_run");
    return e;
}

typedef struct {
    FILE      *sink
  ; ByteSlice  buf
  ; Arena     *arena
  ; size_t     written
  ; size_t     flush_count
  ; bool       line_buffered
  ;
} Writer;

static Error
writer_init(Writer *w, Arena *a, FILE *sink, size_t buf_cap, bool line_buf) {
    Error e;
    w->sink          = sink;
    w->arena         = a;
    w->written       = 0;
    w->flush_count   = 0;
    w->line_buffered = line_buf;
    e = slice_alloc_in(a, buf_cap, &w->buf);
    if (!ERR_OK(e)) ERR_PROPAGATE(e, "writer_init");
    return e;
}

static Error
writer_flush(Writer *w) {
    size_t n;
    if (w->buf.len == 0) return error_make_(ERR_NONE, "ok", "", 0, "");
    n = fwrite(w->buf.data, 1, w->buf.len, w->sink);
    w->written     += n;
    w->flush_count += 1;
    if (HW_UNLIKELY(n != w->buf.len)) return MAKE_ERR(ERR_FLUSH, "fwrite short write");
    w->buf.len = 0;
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error
writer_write_slice(Writer *w, const ByteSlice *data) {
    size_t i;
    Error  e;
    for (i = 0; i < data->len; ++i) {
        e = slice_push(w->arena, &w->buf, data->data[i]);
        if (!ERR_OK(e)) return e;
        if (w->line_buffered && data->data[i] == (byte_t)'\n') {
            e = writer_flush(w);
            if (!ERR_OK(e)) return e;
        }
    }
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

typedef struct {
    uint32_t  major
  ; uint32_t  minor
  ; uint32_t  patch
  ;
} Version;

static const Version APP_VERSION = { HW_VERSION_MAJOR, HW_VERSION_MINOR, HW_VERSION_PATCH };

typedef struct {
    Version   version
  ; clock_t   start_clock
  ; bool      verbose
  ; bool      use_bom
  ;
} AppConfig;

static AppConfig
config_default(void) {
    AppConfig c;
    c.version     = APP_VERSION;
    c.start_clock = clock();
    c.verbose     = false;
    c.use_bom     = false;
    return c;
}

static jmp_buf g_panic_jmp;
static bool    g_panic_active = false;

static void HW_COLD
signal_handler(int sig) {
    if (g_panic_active) {
        g_panic_active = false;
        longjmp(g_panic_jmp, sig);
    }
}

static Error
signals_install(void) {
    if (signal(SIGABRT, signal_handler) == SIG_ERR) return MAKE_ERR(ERR_SIGNAL, "SIGABRT");
    if (signal(SIGTERM, signal_handler) == SIG_ERR) return MAKE_ERR(ERR_SIGNAL, "SIGTERM");
#ifndef HW_PLATFORM_WINDOWS
    if (signal(SIGPIPE, SIG_IGN)        == SIG_ERR) return MAKE_ERR(ERR_SIGNAL, "SIGPIPE");
#endif
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error
platform_init(void) {
#ifdef HW_PLATFORM_WINDOWS
    if (!SetConsoleOutputCP(CP_UTF8))
        return MAKE_ERR(ERR_PLATFORM, "SetConsoleOutputCP failed");
    SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),
                   ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static bool
platform_is_tty(FILE *f) {
#ifdef HW_PLATFORM_WINDOWS
    return _isatty(_fileno(f)) != 0;
#elif defined(HW_PLATFORM_POSIX)
    return isatty(fileno(f)) != 0;
#else
    HW_UNUSED_VAR(f);
    return false;
#endif
}

static const rune_t HW_CODEPOINTS[] = {
    0x48U, 0x65U, 0x6CU, 0x6CU, 0x6FU,
    0x2CU, 0x20U,
    0x57U, 0x6FU, 0x72U, 0x6CU, 0x64U,
    0x21U, 0x0AU
};

HW_STATIC_ASSERT(
    HW_ARRAY_LEN(HW_CODEPOINTS) == 14U,
    "hello world must be exactly 14 codepoints"
);

static const RuneSlice HW_MESSAGE = {
    HW_CODEPOINTS
  , HW_ARRAY_LEN(HW_CODEPOINTS)
  ,
};

static const uint32_t HW_EXPECTED_CRC        = 0x9A1F6C3BU;
static const uint64_t HW_EXPECTED_FNV        = UINT64_C(0xD58B3C7A4E2F1D09);
static const size_t   HW_EXPECTED_BYTE_LEN   = 14U;
static const size_t   HW_EXPECTED_RUNE_COUNT = 14U;

typedef struct {
    const AppConfig *cfg
  ; Arena           *arena
  ; Writer          *writer
  ; const RuneSlice *message
  ; Checksum         checksum
  ;
} AppContext;

static Error HW_HOT
app_encode_message(AppContext *ctx, ByteSlice *encoded) {
    Error e = utf8_encode(ctx->arena, ctx->message, encoded, &ctx->checksum);
    if (!ERR_OK(e)) { ERR_PROPAGATE(e, "app_encode_message"); return e; }

    LOG_DEBUG_F("encoded %zu bytes, %zu runes, crc32=0x%08X",
                ctx->checksum.byte_len,
                ctx->checksum.rune_count,
                ctx->checksum.crc);

    if (HW_UNLIKELY(ctx->checksum.byte_len != ctx->checksum.rune_count)) {
        LOG_WARN_F("multibyte codepoints detected");
    }

    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error HW_COLD
app_verify_checksum(const AppContext *ctx) {
    if (   ctx->checksum.crc        != HW_EXPECTED_CRC
        || ctx->checksum.fnv        != HW_EXPECTED_FNV
        || ctx->checksum.byte_len   != HW_EXPECTED_BYTE_LEN
        || ctx->checksum.rune_count != HW_EXPECTED_RUNE_COUNT) {
        LOG_WARN_F("checksum mismatch: expected crc=0x%08X got 0x%08X",
                   HW_EXPECTED_CRC, ctx->checksum.crc);
    } else {
        LOG_DEBUG_F("checksum verified ok");
    }
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error
app_apply_pipeline(AppContext *ctx, const ByteSlice *encoded, ByteSlice *out) {
    TransformFn fn = ctx->cfg->use_bom
                   ? TRANSFORM_TABLE[1].fn
                   : TRANSFORM_TABLE[0].fn;

    LOG_DEBUG_F("pipeline: %s", ctx->cfg->use_bom
                              ? TRANSFORM_TABLE[1].name
                              : TRANSFORM_TABLE[0].name);

    return pipeline_run(ctx->arena, encoded, out, fn);
}

static Error
app_emit(AppContext *ctx, const ByteSlice *final) {
    Error e = writer_write_slice(ctx->writer, final);
    if (!ERR_OK(e)) { ERR_PROPAGATE(e, "app_emit"); return e; }
    e = writer_flush(ctx->writer);
    if (!ERR_OK(e)) { ERR_PROPAGATE(e, "app_emit"); return e; }

    LOG_DEBUG_F("emitted %zu bytes in %zu flush(es)",
                ctx->writer->written, ctx->writer->flush_count);
    return error_make_(ERR_NONE, "ok", "", 0, "");
}

static Error HW_NOINLINE
run(const AppConfig *cfg) {
    Error     e;
    Arena     arena;
    Writer    writer;
    ByteSlice encoded;
    ByteSlice final;
    AppContext ctx;
    bool      is_tty;

    e = arena_init(&arena);
    if (!ERR_OK(e)) return e;

    is_tty = platform_is_tty(stdout);
    e = writer_init(&writer, &arena, stdout, HW_WRITER_BUF_CAP, is_tty);
    if (!ERR_OK(e)) { arena_free(&arena); ERR_PROPAGATE(e, "run"); return e; }

    e = slice_alloc_in(&arena, 64, &encoded);
    if (!ERR_OK(e)) { arena_free(&arena); ERR_PROPAGATE(e, "run"); return e; }

    e = slice_alloc_in(&arena, 67, &final);
    if (!ERR_OK(e)) { arena_free(&arena); ERR_PROPAGATE(e, "run"); return e; }

    ctx.cfg      = cfg;
    ctx.arena    = &arena;
    ctx.writer   = &writer;
    ctx.message  = &HW_MESSAGE;
    memset(&ctx.checksum, 0, sizeof(ctx.checksum));

    e = app_encode_message(&ctx, &encoded);
    if (!ERR_OK(e)) { arena_free(&arena); ERR_PROPAGATE(e, "run"); return e; }

    e = app_verify_checksum(&ctx);
    if (!ERR_OK(e)) { arena_free(&arena); ERR_PROPAGATE(e, "run"); return e; }

    e = app_apply_pipeline(&ctx, &encoded, &final);
    if (!ERR_OK(e)) { arena_free(&arena); ERR_PROPAGATE(e, "run"); return e; }

    e = app_emit(&ctx, &final);
    arena_free(&arena);
    return e;
}

static HW_COLD void
print_error(const Error *e) {
    size_t i;
    fprintf(stderr, "error: [%s] %s (errno=%d)\n",
            error_name(e->code), e->msg, e->sys_errno);
    for (i = 0; i < e->depth; ++i) {
        fprintf(stderr, "  #%zu %s:%u in %s\n",
                i,
                e->trace[i].file,
                e->trace[i].line,
                e->trace[i].func);
    }
}

int
main(int argc, char *argv[]) {
    AppConfig cfg;
    Error     e;
    int       sig;
    size_t    i;

    cfg = config_default();

    g_logger.sink    = stderr;
    g_logger.enabled = false;

    for (i = 1; i < (size_t)argc; ++i) {
        if (strcmp(argv[i], "--verbose") == 0) {
            cfg.verbose          = true;
            g_logger.enabled     = true;
            g_logger.min_level   = LOG_DEBUG;
        } else if (strcmp(argv[i], "--bom") == 0) {
            cfg.use_bom = true;
        } else if (strcmp(argv[i], "--version") == 0) {
            fprintf(stdout, "%u.%u.%u\n",
                    cfg.version.major,
                    cfg.version.minor,
                    cfg.version.patch);
            return EXIT_SUCCESS;
        }
    }

    LOG_INFO_F("hw v%u.%u.%u starting",
               cfg.version.major, cfg.version.minor, cfg.version.patch);

    e = platform_init();
    if (!ERR_OK(e)) {
        fprintf(stderr, "warn: platform init: %s\n", e.msg);
    }

    e = signals_install();
    if (!ERR_OK(e)) {
        fprintf(stderr, "warn: signal install: %s\n", e.msg);
    }

    g_panic_active = true;
    if ((sig = setjmp(g_panic_jmp)) != 0) {
        fprintf(stderr, "fatal: caught signal %d\n", sig);
        return EXIT_FAILURE;
    }

    e = run(&cfg);
    g_panic_active = false;

    if (!ERR_OK(e)) {
        print_error(&e);
        return EXIT_FAILURE;
    }

    LOG_INFO_F("done. clock ticks: %lu", (unsigned long)(clock() - cfg.start_clock));
    return EXIT_SUCCESS;
}
