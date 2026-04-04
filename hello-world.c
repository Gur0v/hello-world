#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#  define HW_C11
#  define HW_NORETURN _Noreturn
#  define HW_ALIGNAS(n) _Alignas(n)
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
#  define HW_LIKELY(x) __builtin_expect(!!(x), 1)
#  define HW_UNLIKELY(x) __builtin_expect(!!(x), 0)
#  define HW_PURE __attribute__((pure))
#  define HW_COLD __attribute__((cold))
#  define HW_HOT __attribute__((hot))
#  define HW_UNUSED __attribute__((unused))
#  define HW_NOINLINE __attribute__((noinline))
#  define HW_PRINTF(a,b) __attribute__((format(printf, a, b)))
#else
#  define HW_LIKELY(x) (x)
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
#    define true 1
#    define false 0
#  endif
#endif
#ifndef UINT64_C
#  define UINT64_C(c) ((uint64_t)(c ## ULL))
#endif

HW_STATIC_ASSERT(CHAR_BIT == 8, "require 8-bit bytes");
HW_STATIC_ASSERT(sizeof(uint32_t) == 4, "require 32-bit uint32_t");
HW_STATIC_ASSERT(sizeof(size_t) >= 4, "require at least 32-bit size_t");

#define HW_ARENA_BLOCK_SIZE 8192U
#define HW_WRITER_BUF_CAP 512U
#define HW_LOG_BUF_CAP 256U
#define HW_MAX_FRAMES 16U
#define HW_ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#define HW_MIN(a, b) ((a) < (b) ? (a) : (b))
#define HW_MAX(a, b) ((a) > (b) ? (a) : (b))
#define HW_UNUSED_VAR(x) ((void)(x))
#define HW_STRINGIFY(x) #x
#define HW_TOSTRING(x) HW_STRINGIFY(x)
#define HW_LOCATION __FILE__ ":" HW_TOSTRING(__LINE__)

typedef uint8_t  byte_t ;
typedef uint32_t rune_t ;
typedef uint64_t hash_t ;
typedef int32_t  status_t ;

typedef enum
    { ERR_NONE       = 0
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
    , ERR_VM_HALT    = 11
    , ERR_VM_FAULT   = 12
    , ERR_DI_MISSING = 13
    , ERR_COMPILE    = 14
    , ERR_COUNT
    }
    ErrorCode
    ;

static const char * const ERROR_STRINGS[ERR_COUNT] =
    { "none"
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
    , "vm_halt"
    , "vm_fault"
    , "di_missing"
    , "compile"
    } ;

typedef struct StackFrame
    { const char   * file
    , * func
    ; unsigned int   line
    ;
    }
    StackFrame
    ;

typedef struct Error
    { ErrorCode      code
    ; const char   * msg
    ; int            sys_errno
    ; StackFrame     trace [ HW_MAX_FRAMES ]
    ; size_t         depth
    ;
    }
    Error
    ;

typedef enum ResultTag
    { RESULT_OK
    , RESULT_ERR
    }
    ResultTag
    ;

typedef struct Result
    { ResultTag tag
    ; union
        { void * value
        ; Error  error
        ;
        }
        data
    ;
    }
    Result
    ;

#define MAKE_ERR(code, msg) error_make_((code), (msg), __FILE__, __LINE__, (const char *)(__func__ + 0))
#define ERR_PROPAGATE(e, ctx) error_push_frame_(&(e), __FILE__, __LINE__, (const char *)(__func__ + 0))
#define ERR_OK(e) ((e).code == ERR_NONE)

static
Error
error_make_
    ( ErrorCode    code
    , const char * msg
    , const char * file
    , unsigned int line
    , const char * func
    )
    { Error e
    ; memset ( & e, 0, sizeof ( e ) )
    ; e . code          = code
    ; e . msg           = msg
    ; e . sys_errno     = errno
    ; e . trace[0].file = file
    ; e . trace[0].line = line
    ; e . trace[0].func = func
    ; e . depth         = 1
    ; return e
    ;
    }

static
void
error_push_frame_
    ( Error      * e
    , const char * file
    , unsigned int line
    , const char * func
    )
    { if ( HW_LIKELY ( e -> depth < HW_MAX_FRAMES ) )
        { e -> trace [ e -> depth ] . file = file
        ; e -> trace [ e -> depth ] . line = line
        ; e -> trace [ e -> depth ] . func = func
        ; e -> depth ++
        ; }
    }

typedef struct ByteSlice
    { byte_t * data
    ; size_t   len
    ; size_t   cap
    ;
    }
    ByteSlice
    ;

typedef struct RuneSlice
    { const rune_t * codepoints
    ; size_t         len
    ;
    }
    RuneSlice
    ;

typedef struct IAllocatorVTable
    { Result ( * allocate )
        ( void   * self
        , size_t   size
        , size_t   align
        )
    ; Result ( * deallocate )
        ( void   * self
        , void   * ptr
        )
    ;
    }
    IAllocatorVTable
    ;

typedef struct IAllocator
    { const IAllocatorVTable * vtable
    ; void                   * instance
    ;
    }
    IAllocator
    ;

typedef struct ArenaBlock
    { struct ArenaBlock * next
    ; size_t              used
    ; size_t              cap
    ; HW_ALIGNAS ( 16 ) byte_t storage [ HW_ARENA_BLOCK_SIZE ]
    ;
    }
    ArenaBlock
    ;

typedef struct Arena
    { ArenaBlock * head
    ; size_t       total_alloc
    ; size_t       total_used
    ; size_t       num_blocks
    ;
    }
    Arena
    ;

static
Result
arena_allocate_impl
    ( void   * self
    , size_t   sz
    , size_t   align
    )
    { Arena      * a = ( Arena * ) self
    ; ArenaBlock * blk
    ; uintptr_t    ptr
    ; size_t       pad
    ; if ( sz == 0 ) sz = 1
    ; if ( align == 0 ) align = 1
    ; blk = a -> head
    ; ptr = ( uintptr_t ) ( blk -> storage + blk -> used )
    ; pad = ( align - ( ptr % align ) ) % align
    ; if ( HW_UNLIKELY ( blk -> used + pad + sz > blk -> cap ) )
        { ArenaBlock * new_blk = ( ArenaBlock * ) malloc ( sizeof ( ArenaBlock ) )
        ; if ( HW_UNLIKELY ( ! new_blk ) )
            { Result res
            ; res . tag          = RESULT_ERR
            ; res . data . error = MAKE_ERR ( ERR_ALLOC, "arena block alloc failed" )
            ; return res
            ; }
        ; new_blk -> next = blk
        ; new_blk -> used = 0
        ; new_blk -> cap  = HW_MAX ( HW_ARENA_BLOCK_SIZE, sz )
        ; a       -> head = new_blk
        ; a -> total_alloc += sizeof ( ArenaBlock )
        ; a -> num_blocks ++
        ; blk = new_blk
        ; ptr = ( uintptr_t ) ( blk -> storage )
        ; pad = 0
        ; }
    ; blk -> used      += pad + sz
    ; a   -> total_used  += pad + sz
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = ( void * ) ( ptr + pad )
      ; return res
      ; }
    }

static
Result
arena_deallocate_impl
    ( void * self
    , void * ptr
    )
    { HW_UNUSED_VAR ( self )
    ; HW_UNUSED_VAR ( ptr )
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static const IAllocatorVTable ARENA_VTABLE =
    { arena_allocate_impl
    , arena_deallocate_impl
    } ;

static
Result
arena_init
    ( Arena * a )
    { ArenaBlock * blk
    ; memset ( a, 0, sizeof ( * a ) )
    ; blk = ( ArenaBlock * ) malloc ( sizeof ( ArenaBlock ) )
    ; if ( HW_UNLIKELY ( ! blk ) )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_ALLOC, "arena init failed" )
        ; return res
        ; }
    ; blk -> next = NULL
    ; blk -> used = 0
    ; blk -> cap  = HW_ARENA_BLOCK_SIZE
    ; a   -> head = blk
    ; a -> total_alloc = sizeof ( ArenaBlock )
    ; a -> num_blocks  = 1
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = a
      ; return res
      ; }
    }

static
void
arena_free
    ( Arena * a )
    { ArenaBlock * blk = a -> head
    ; while ( blk )
        { ArenaBlock * next = blk -> next
        ; free ( blk )
        ; blk = next
        ; }
    ; memset ( a, 0, sizeof ( * a ) )
    ; }

static
Result
slice_alloc_in
    ( IAllocator * alloc
    , size_t       cap
    , ByteSlice  * out
    )
    { Result r = alloc -> vtable -> allocate ( alloc -> instance, cap == 0 ? 1 : cap, sizeof ( byte_t ) )
    ; if ( r . tag == RESULT_ERR )
        { ERR_PROPAGATE ( r . data . error, "slice_alloc_in" )
        ; return r
        ; }
    ; out -> data = ( byte_t * ) r . data . value
    ; out -> len  = 0
    ; out -> cap  = cap
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = out
      ; return res
      ; }
    }

static
Result
slice_push
    ( IAllocator * alloc
    , ByteSlice  * s
    , byte_t       b
    )
    { if ( HW_UNLIKELY ( s -> len >= s -> cap ) )
        { size_t   new_cap  = ( s -> cap == 0 ) ? 8 : s -> cap * 2
        ; Result   r        = alloc -> vtable -> allocate ( alloc -> instance, new_cap, sizeof ( byte_t ) )
        ; byte_t * new_data
        ; if ( r . tag == RESULT_ERR )
            { ERR_PROPAGATE ( r . data . error, "slice_push" )
            ; return r
            ; }
        ; new_data = ( byte_t * ) r . data . value
        ; memcpy ( new_data, s -> data, s -> len )
        ; s -> data = new_data
        ; s -> cap  = new_cap
        ; }
    ; s -> data [ s -> len ++ ] = b
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

typedef struct DIRecord
    { const char      * name
    ; void            * ptr
    ; struct DIRecord * next
    ; }
    DIRecord
    ;

typedef struct DIContainer
    { DIRecord   * head
    ; IAllocator * alloc
    ; }
    DIContainer
    ;

static
Result
di_init
    ( DIContainer * dic
    , IAllocator  * alloc
    )
    { dic -> head  = NULL
    ; dic -> alloc = alloc
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
di_register
    ( DIContainer * dic
    , const char  * name
    , void        * instance
    )
    { Result     r
    ; DIRecord * rec
    ; r = dic -> alloc -> vtable -> allocate ( dic -> alloc -> instance, sizeof ( DIRecord ), HW_MAX ( sizeof ( void * ), 8 ) )
    ; if ( r . tag == RESULT_ERR )
        { ERR_PROPAGATE ( r . data . error, "di_register" )
        ; return r
        ; }
    ; rec         = ( DIRecord * ) r . data . value
    ; rec -> name = name
    ; rec -> ptr  = instance
    ; rec -> next = dic -> head
    ; dic -> head = rec
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
di_resolve
    ( DIContainer * dic
    , const char  * name
    )
    { DIRecord * curr = dic -> head
    ; while ( curr )
        { if ( strcmp ( curr -> name, name ) == 0 )
            { Result res
            ; res . tag          = RESULT_OK
            ; res . data . value = curr -> ptr
            ; return res
            ; }
        ; curr = curr -> next
        ; }
    ; { Result res
      ; res . tag          = RESULT_ERR
      ; res . data . error = MAKE_ERR ( ERR_DI_MISSING, name )
      ; return res
      ; }
    }

typedef struct IHashStrategyVTable
    { void ( * update )
        ( void         * self
        , const byte_t * data
        , size_t         len
        )
    ; uint64_t ( * finalize )
        ( void * self )
    ;
    }
    IHashStrategyVTable
    ;

typedef struct IHashStrategy
    { const IHashStrategyVTable * vtable
    ; void                      * instance
    ;
    }
    IHashStrategy
    ;

typedef struct FNV1aState
    { uint64_t hash
    ;
    }
    FNV1aState
    ;

static
void
fnv1a_update
    ( void         * self
    , const byte_t * data
    , size_t         len
    )
    { FNV1aState * state = ( FNV1aState * ) self
    ; size_t       i
    ; for ( i = 0 ; i < len ; ++ i )
        { state -> hash ^= ( hash_t ) data [ i ]
        ; state -> hash *= UINT64_C ( 1099511628211 )
        ; }
    }

static
uint64_t
fnv1a_finalize
    ( void * self )
    { return ( ( FNV1aState * ) self ) -> hash
    ; }

static const IHashStrategyVTable FNV1A_VTABLE =
    { fnv1a_update
    , fnv1a_finalize
    } ;

typedef struct CRC32State
    { uint32_t crc
    ;
    }
    CRC32State
    ;

static
void
crc32_update
    ( void         * self
    , const byte_t * data
    , size_t         len
    )
    { CRC32State * state = ( CRC32State * ) self
    ; size_t       i
    ; uint32_t     j
    ; for ( i = 0 ; i < len ; ++ i )
        { state -> crc ^= ( uint32_t ) data [ i ]
        ; for ( j = 0 ; j < 8 ; ++ j )
            { state -> crc = ( state -> crc >> 1 ) ^ ( 0xEDB88320U & ( uint32_t ) ( - ( int32_t ) ( state -> crc & 1U ) ) )
            ; }
        }
    }

static
uint64_t
crc32_finalize
    ( void * self )
    { return ( uint64_t ) ( ( ( CRC32State * ) self ) -> crc ^ 0xFFFFFFFFU )
    ; }

static const IHashStrategyVTable CRC32_VTABLE =
    { crc32_update
    , crc32_finalize
    } ;

typedef struct Checksum
    { uint32_t crc
    ; hash_t   fnv
    ; size_t   byte_len
    ; size_t   rune_count
    ;
    }
    Checksum
    ;

static
Checksum
checksum_compute_complex
    ( const byte_t * data
    , size_t         len
    , size_t         rune_count
    )
    { Checksum      c
    ; FNV1aState    fnv_s = { UINT64_C ( 14695981039346656037 ) }
    ; CRC32State    crc_s = { 0xFFFFFFFFU }
    ; IHashStrategy fnv_h = { & FNV1A_VTABLE, & fnv_s }
    ; IHashStrategy crc_h = { & CRC32_VTABLE, & crc_s }
    ; fnv_h . vtable -> update ( fnv_h . instance, data, len )
    ; crc_h . vtable -> update ( crc_h . instance, data, len )
    ; c . crc        = ( uint32_t ) crc_h . vtable -> finalize ( crc_h . instance )
    ; c . fnv        = fnv_h . vtable -> finalize ( fnv_h . instance )
    ; c . byte_len   = len
    ; c . rune_count = rune_count
    ; return c
    ; }

static
Result
utf8_encode_rune
    ( IAllocator * alloc
    , rune_t       r
    , ByteSlice  * out
    )
    { if ( HW_LIKELY ( r <= 0x7FU ) )
        { return slice_push ( alloc, out, ( byte_t ) r )
        ; }
      else if ( r <= 0x7FFU )
        { Result e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0xC0U | ( r >> 6U ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0x80U | ( r & 0x3FU ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; }
      else if ( r <= 0xFFFFU )
        { Result e
        ; if ( r >= 0xD800U && r <= 0xDFFFU )
            { e . tag          = RESULT_ERR
            ; e . data . error = MAKE_ERR ( ERR_ENCODE, "surrogate codepoint" )
            ; return e
            ; }
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0xE0U | ( r >> 12U ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0x80U | ( ( r >> 6U ) & 0x3FU ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0x80U | ( r & 0x3FU ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; }
      else if ( r <= 0x10FFFFU )
        { Result e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0xF0U | ( r >> 18U ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0x80U | ( ( r >> 12U ) & 0x3FU ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0x80U | ( ( r >> 6U ) & 0x3FU ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; e = slice_push ( alloc, out, ( byte_t ) ( 0x80U | ( r & 0x3FU ) ) )
        ; if ( e . tag == RESULT_ERR ) return e
        ; }
      else
        { Result e
        ; e . tag          = RESULT_ERR
        ; e . data . error = MAKE_ERR ( ERR_ENCODE, "codepoint out of unicode range" )
        ; return e
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

typedef enum LogLevel
    { LOG_DEBUG = 0
    , LOG_INFO  = 1
    , LOG_WARN  = 2
    , LOG_ERROR = 3
    , LOG_FATAL = 4
    }
    LogLevel
    ;

static const char * const LOG_LEVEL_NAMES[] =
    { "DEBUG"
    , "INFO"
    , "WARN"
    , "ERROR"
    , "FATAL"
    } ;

typedef struct ILoggerVTable
    { void ( * log_write )
        ( void       * self
        , LogLevel     level
        , const char * loc
        , const char * fmt
        , va_list      ap
        )
    ;
    }
    ILoggerVTable
    ;

typedef struct ILogger
    { const ILoggerVTable * vtable
    ; void                * instance
    ;
    }
    ILogger
    ;

typedef struct StderrLogger
    { FILE     * sink
    ; LogLevel   min_level
    ; bool       enabled
    ;
    }
    StderrLogger
    ;

static
void
stderr_log_write
    ( void       * self
    , LogLevel     level
    , const char * loc
    , const char * fmt
    , va_list      ap
    )
    { StderrLogger * logger = ( StderrLogger * ) self
    ; char           buf [ HW_LOG_BUF_CAP ]
    ; int            n
    ; if ( ! logger -> enabled || level < logger -> min_level ) return
    ; n = vsnprintf ( buf, sizeof ( buf ), fmt, ap )
    ; HW_UNUSED_VAR ( n )
    ; fprintf ( logger -> sink, "[%s] (%s) %s\n", LOG_LEVEL_NAMES [ level ], loc, buf )
    ; }

static const ILoggerVTable STDERR_LOGGER_VTABLE =
    { stderr_log_write
    } ;

static ILogger * g_current_logger = NULL ;

static
void
HW_COLD
HW_PRINTF ( 3, 4 )
log_emit
    ( LogLevel     level
    , const char * loc
    , const char * fmt
    , ...
    )
    { va_list ap
    ; if ( ! g_current_logger ) return
    ; va_start ( ap, fmt )
    ; g_current_logger -> vtable -> log_write ( g_current_logger -> instance, level, loc, fmt, ap )
    ; va_end ( ap )
    ; }

#define LOG_DEBUG_F(fmt, ...) log_emit(LOG_DEBUG, HW_LOCATION, fmt, ##__VA_ARGS__)
#define LOG_INFO_F(fmt, ...)  log_emit(LOG_INFO,  HW_LOCATION, fmt, ##__VA_ARGS__)
#define LOG_WARN_F(fmt, ...)  log_emit(LOG_WARN,  HW_LOCATION, fmt, ##__VA_ARGS__)
#define LOG_ERROR_F(fmt, ...) log_emit(LOG_ERROR, HW_LOCATION, fmt, ##__VA_ARGS__)

typedef struct IWriterVTable
    { Result ( * write )
        ( void            * self
        , const ByteSlice * data
        )
    ; Result ( * flush )
        ( void            * self )
    ;
    }
    IWriterVTable
    ;

typedef struct IWriter
    { const IWriterVTable * vtable
    ; void                * instance
    ;
    }
    IWriter
    ;

typedef struct BufferedStreamWriter
    { FILE       * sink
    ; ByteSlice    buf
    ; IAllocator * alloc
    ; size_t       written
    ; size_t       flush_count
    ; bool         line_buffered
    ;
    }
    BufferedStreamWriter
    ;

static
Result
buffered_stream_flush
    ( void * self )
    { BufferedStreamWriter * w = ( BufferedStreamWriter * ) self
    ; size_t                 n
    ; if ( w -> buf . len == 0 )
        { Result res
        ; res . tag          = RESULT_OK
        ; res . data . value = NULL
        ; return res
        ; }
    ; n = fwrite ( w -> buf . data, 1, w -> buf . len, w -> sink )
    ; w -> written     += n
    ; w -> flush_count += 1
    ; if ( HW_UNLIKELY ( n != w -> buf . len ) )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_FLUSH, "fwrite short write" )
        ; return res
        ; }
    ; w -> buf . len = 0
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
buffered_stream_write
    ( void            * self
    , const ByteSlice * data
    )
    { BufferedStreamWriter * w = ( BufferedStreamWriter * ) self
    ; size_t                 i
    ; Result                 e
    ; for ( i = 0 ; i < data -> len ; ++ i )
        { e = slice_push ( w -> alloc, & w -> buf, data -> data [ i ] )
        ; if ( e . tag == RESULT_ERR ) return e
        ; if ( w -> line_buffered && data -> data [ i ] == ( byte_t ) '\n' )
            { e = buffered_stream_flush ( self )
            ; if ( e . tag == RESULT_ERR ) return e
            ; }
        }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static const IWriterVTable BUFFERED_STREAM_VTABLE =
    { buffered_stream_write
    , buffered_stream_flush
    } ;

static
Result
buffered_stream_init
    ( BufferedStreamWriter * w
    , IAllocator           * alloc
    , FILE                 * sink
    , size_t                 buf_cap
    , bool                   line_buf
    )
    { Result e
    ; w -> sink          = sink
    ; w -> alloc         = alloc
    ; w -> written       = 0
    ; w -> flush_count   = 0
    ; w -> line_buffered = line_buf
    ; e = slice_alloc_in ( alloc, buf_cap, & w -> buf )
    ; if ( e . tag == RESULT_ERR )
        { ERR_PROPAGATE ( e . data . error, "buffered_stream_init" )
        ; return e
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = w
      ; return res
      ; }
    }

typedef enum ExprTag
    { EXPR_LDC
    , EXPR_EMIT
    , EXPR_XOR
    , EXPR_SEQ
    , EXPR_HALT
    }
    ExprTag
    ;

typedef struct Expr
    { ExprTag tag
    ; union
        { struct
            { uint32_t val
            ; } ldc
        ; struct
            { struct Expr * child
            ; } emit
        ; struct
            { struct Expr * left
            ; struct Expr * right
            ; } xor_op
        ; struct
            { struct Expr * first
            ; struct Expr * second
            ; } seq
        ; struct
            { char dummy
            ; } halt
        ; } as
    ; }
    Expr
    ;

static
Result
expr_alloc
    ( IAllocator * alloc
    , Expr      ** out
    )
    { Result r = alloc -> vtable -> allocate ( alloc -> instance, sizeof ( Expr ), HW_MAX ( 8, sizeof ( void * ) ) )
    ; if ( r . tag == RESULT_ERR ) return r
    ; * out = ( Expr * ) r . data . value
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
make_expr_ldc
    ( IAllocator * alloc
    , uint32_t     v
    , Expr      ** out
    )
    { Expr * e
    ; Result r = expr_alloc ( alloc, & e )
    ; if ( r . tag == RESULT_ERR ) return r
    ; e -> tag           = EXPR_LDC
    ; e -> as . ldc . val = v
    ; * out = e
    ; return r
    ; }

static
Result
make_expr_emit
    ( IAllocator * alloc
    , Expr       * child
    , Expr      ** out
    )
    { Expr * e
    ; Result r = expr_alloc ( alloc, & e )
    ; if ( r . tag == RESULT_ERR ) return r
    ; e -> tag              = EXPR_EMIT
    ; e -> as . emit . child = child
    ; * out = e
    ; return r
    ; }

static
Result
make_expr_xor
    ( IAllocator * alloc
    , Expr       * left
    , Expr       * right
    , Expr      ** out
    )
    { Expr * e
    ; Result r = expr_alloc ( alloc, & e )
    ; if ( r . tag == RESULT_ERR ) return r
    ; e -> tag               = EXPR_XOR
    ; e -> as . xor_op . left = left
    ; e -> as . xor_op . right = right
    ; * out = e
    ; return r
    ; }

static
Result
make_expr_seq
    ( IAllocator * alloc
    , Expr       * first
    , Expr       * second
    , Expr      ** out
    )
    { Expr * e
    ; Result r = expr_alloc ( alloc, & e )
    ; if ( r . tag == RESULT_ERR ) return r
    ; e -> tag                = EXPR_SEQ
    ; e -> as . seq . first   = first
    ; e -> as . seq . second  = second
    ; * out = e
    ; return r
    ; }

static
Result
make_expr_halt
    ( IAllocator * alloc
    , Expr      ** out
    )
    { Expr * e
    ; Result r = expr_alloc ( alloc, & e )
    ; if ( r . tag == RESULT_ERR ) return r
    ; e -> tag = EXPR_HALT
    ; * out = e
    ; return r
    ; }

typedef enum VMOpcode
    { OP_NOP   = 0x00
    , OP_LDC   = 0x01
    , OP_EMIT  = 0x02
    , OP_ADD   = 0x03
    , OP_XOR   = 0x04
    , OP_HALT  = 0xFF
    }
    VMOpcode
    ;

static
Result
compile_emit_u8
    ( IAllocator * alloc
    , ByteSlice  * code
    , uint8_t      val
    )
    { return slice_push ( alloc, code, val )
    ; }

static
Result
compile_emit_u32
    ( IAllocator * alloc
    , ByteSlice  * code
    , uint32_t     val
    )
    { Result r
    ; r = slice_push ( alloc, code, ( byte_t ) ( ( val >> 24 ) & 0xFF ) )
    ; if ( r . tag == RESULT_ERR ) return r
    ; r = slice_push ( alloc, code, ( byte_t ) ( ( val >> 16 ) & 0xFF ) )
    ; if ( r . tag == RESULT_ERR ) return r
    ; r = slice_push ( alloc, code, ( byte_t ) ( ( val >> 8  ) & 0xFF ) )
    ; if ( r . tag == RESULT_ERR ) return r
    ; r = slice_push ( alloc, code, ( byte_t ) ( ( val       ) & 0xFF ) )
    ; return r
    ; }

static
Result
compile_ast
    ( IAllocator * alloc
    , Expr       * e
    , ByteSlice  * code
    )
    { Result r
    ; if ( ! e )
        { r . tag          = RESULT_ERR
        ; r . data . error = MAKE_ERR ( ERR_COMPILE, "null ast node" )
        ; return r
        ; }
    ; switch ( e -> tag )
        { case EXPR_LDC:
            { r = compile_emit_u8 ( alloc, code, OP_LDC )
            ; if ( r . tag == RESULT_ERR ) return r
            ; r = compile_emit_u32 ( alloc, code, e -> as . ldc . val )
            ; return r
            ; }
          case EXPR_EMIT:
            { r = compile_ast ( alloc, e -> as . emit . child, code )
            ; if ( r . tag == RESULT_ERR ) return r
            ; r = compile_emit_u8 ( alloc, code, OP_EMIT )
            ; return r
            ; }
          case EXPR_XOR:
            { r = compile_ast ( alloc, e -> as . xor_op . left, code )
            ; if ( r . tag == RESULT_ERR ) return r
            ; r = compile_ast ( alloc, e -> as . xor_op . right, code )
            ; if ( r . tag == RESULT_ERR ) return r
            ; r = compile_emit_u8 ( alloc, code, OP_XOR )
            ; return r
            ; }
          case EXPR_SEQ:
            { r = compile_ast ( alloc, e -> as . seq . first, code )
            ; if ( r . tag == RESULT_ERR ) return r
            ; r = compile_ast ( alloc, e -> as . seq . second, code )
            ; return r
            ; }
          case EXPR_HALT:
            { r = compile_emit_u8 ( alloc, code, OP_HALT )
            ; return r
            ; }
        }
    ; r . tag          = RESULT_ERR
    ; r . data . error = MAKE_ERR ( ERR_COMPILE, "unknown ast tag" )
    ; return r
    ; }

typedef struct VMContext
    { const byte_t * bytecode
    ; size_t         code_len
    ; size_t         pc
    ; uint32_t       stack [ 256 ]
    ; size_t         sp
    ; IAllocator   * alloc
    ; ByteSlice    * output
    ;
    }
    VMContext
    ;

static
Result
vm_read_u8
    ( VMContext * ctx
    , uint8_t   * out
    )
    { if ( ctx -> pc >= ctx -> code_len )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_VM_FAULT, "eof" )
        ; return res
        ; }
    ; * out = ctx -> bytecode [ ctx -> pc ++ ]
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
vm_read_u32
    ( VMContext * ctx
    , uint32_t  * out
    )
    { uint8_t b0, b1, b2, b3
    ; Result  r
    ; r = vm_read_u8 ( ctx, & b0 ) ; if ( r . tag == RESULT_ERR ) return r
    ; r = vm_read_u8 ( ctx, & b1 ) ; if ( r . tag == RESULT_ERR ) return r
    ; r = vm_read_u8 ( ctx, & b2 ) ; if ( r . tag == RESULT_ERR ) return r
    ; r = vm_read_u8 ( ctx, & b3 ) ; if ( r . tag == RESULT_ERR ) return r
    ; * out = ( ( ( uint32_t ) b0 ) << 24 ) | ( ( ( uint32_t ) b1 ) << 16 ) | ( ( ( uint32_t ) b2 ) << 8 ) | ( ( uint32_t ) b3 )
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
vm_execute_step
    ( VMContext * ctx )
    { uint8_t op
    ; Result  r = vm_read_u8 ( ctx, & op )
    ; if ( r . tag == RESULT_ERR ) return r
    ; switch ( op )
        { case OP_NOP:
            { break
            ; }
        case OP_LDC:
            { uint32_t arg
            ; r = vm_read_u32 ( ctx, & arg )
            ; if ( r . tag == RESULT_ERR ) return r
            ; if ( ctx -> sp >= 256 )
                { Result res
                ; res . tag          = RESULT_ERR
                ; res . data . error = MAKE_ERR ( ERR_VM_FAULT, "stack overflow" )
                ; return res
                ; }
            ; ctx -> stack [ ctx -> sp ++ ] = arg
            ; break
            ; }
        case OP_EMIT:
            { if ( ctx -> sp == 0 )
                { Result res
                ; res . tag          = RESULT_ERR
                ; res . data . error = MAKE_ERR ( ERR_VM_FAULT, "stack underflow" )
                ; return res
                ; }
            ; { uint32_t val = ctx -> stack [ -- ctx -> sp ]
              ; Result   e   = utf8_encode_rune ( ctx -> alloc, val, ctx -> output )
              ; if ( e . tag == RESULT_ERR )
                { ERR_PROPAGATE ( e . data . error, "vm_execute_step" )
                ; return e
                ; }
              }
            ; break
            ; }
        case OP_ADD:
            { if ( ctx -> sp < 2 )
                { Result res
                ; res . tag          = RESULT_ERR
                ; res . data . error = MAKE_ERR ( ERR_VM_FAULT, "stack underflow" )
                ; return res
                ; }
            ; { uint32_t a = ctx -> stack [ -- ctx -> sp ]
              ; uint32_t b = ctx -> stack [ -- ctx -> sp ]
              ; ctx -> stack [ ctx -> sp ++ ] = b + a
              ; }
            ; break
            ; }
        case OP_XOR:
            { if ( ctx -> sp < 2 )
                { Result res
                ; res . tag          = RESULT_ERR
                ; res . data . error = MAKE_ERR ( ERR_VM_FAULT, "stack underflow" )
                ; return res
                ; }
            ; { uint32_t a = ctx -> stack [ -- ctx -> sp ]
              ; uint32_t b = ctx -> stack [ -- ctx -> sp ]
              ; ctx -> stack [ ctx -> sp ++ ] = b ^ a
              ; }
            ; break
            ; }
        case OP_HALT:
            { Result res
            ; res . tag          = RESULT_ERR
            ; res . data . error = MAKE_ERR ( ERR_VM_HALT, "vm halted normally" )
            ; return res
            ; }
        default:
            { Result res
            ; res . tag          = RESULT_ERR
            ; res . data . error = MAKE_ERR ( ERR_VM_FAULT, "illegal instruction" )
            ; return res
            ; }
        }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
vm_run
    ( VMContext * ctx )
    { Result e
    ; for ( ; ; )
        { e = vm_execute_step ( ctx )
        ; if ( e . tag == RESULT_ERR )
            { if ( e . data . error . code == ERR_VM_HALT )
                { Result res
                ; res . tag          = RESULT_OK
                ; res . data . value = NULL
                ; return res
                ; }
            ; ERR_PROPAGATE ( e . data . error, "vm_run" )
            ; return e
            ; }
        }
    }

typedef struct ITransformVTable
    { Result ( * transform )
        ( void            * self
        , IAllocator      * alloc
        , const ByteSlice * in
        , ByteSlice       * out
        )
    ;
    }
    ITransformVTable
    ;

typedef struct ITransform
    { const ITransformVTable * vtable
    ; void                   * instance
    ;
    }
    ITransform
    ;

static
Result
transform_identity_impl
    ( void            * self
    , IAllocator      * alloc
    , const ByteSlice * in
    , ByteSlice       * out
    )
    { size_t i
    ; Result e
    ; HW_UNUSED_VAR ( self )
    ; for ( i = 0 ; i < in -> len ; ++ i )
        { e = slice_push ( alloc, out, in -> data [ i ] )
        ; if ( e . tag == RESULT_ERR ) return e
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static const ITransformVTable IDENTITY_TRANSFORM_VTABLE =
    { transform_identity_impl
    } ;

static
Result
transform_bom_impl
    ( void            * self
    , IAllocator      * alloc
    , const ByteSlice * in
    , ByteSlice       * out
    )
    { static const byte_t BOM [ 3 ] = { 0xEF, 0xBB, 0xBF }
    ; size_t              i
    ; Result              e
    ; HW_UNUSED_VAR ( self )
    ; for ( i = 0 ; i < 3 ; ++ i )
        { e = slice_push ( alloc, out, BOM [ i ] )
        ; if ( e . tag == RESULT_ERR ) return e
        ; }
    ; for ( i = 0 ; i < in -> len ; ++ i )
        { e = slice_push ( alloc, out, in -> data [ i ] )
        ; if ( e . tag == RESULT_ERR ) return e
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static const ITransformVTable BOM_TRANSFORM_VTABLE =
    { transform_bom_impl
    } ;

static jmp_buf g_panic_jmp ;
static bool    g_panic_active = false ;

static
void
HW_COLD
signal_handler
    ( int sig )
    { if ( g_panic_active )
        { g_panic_active = false
        ; longjmp ( g_panic_jmp, sig )
        ; }
    }

static
Result
signals_install
    ( void )
    { if ( signal ( SIGABRT, signal_handler ) == SIG_ERR )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_SIGNAL, "SIGABRT" )
        ; return res
        ; }
    ; if ( signal ( SIGTERM, signal_handler ) == SIG_ERR )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_SIGNAL, "SIGTERM" )
        ; return res
        ; }
#ifndef HW_PLATFORM_WINDOWS
    ; if ( signal ( SIGPIPE, SIG_IGN ) == SIG_ERR )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_SIGNAL, "SIGPIPE" )
        ; return res
        ; }
#endif
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
platform_init
    ( void )
    {
#ifdef HW_PLATFORM_WINDOWS
    if ( ! SetConsoleOutputCP ( CP_UTF8 ) )
        { Result res
        ; res . tag          = RESULT_ERR
        ; res . data . error = MAKE_ERR ( ERR_PLATFORM, "SetConsoleOutputCP failed" )
        ; return res
        ; }
    ; SetConsoleMode
        ( GetStdHandle ( STD_OUTPUT_HANDLE )
        , ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING
        )
    ;
#endif
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
bool
platform_is_tty
    ( FILE * f )
    {
#ifdef HW_PLATFORM_WINDOWS
    return _isatty ( _fileno ( f ) ) != 0
    ;
#elif defined(HW_PLATFORM_POSIX)
    return isatty ( fileno ( f ) ) != 0
    ;
#else
    HW_UNUSED_VAR ( f )
    ; return false
    ;
#endif
    }

static const uint32_t HW_ENCRYPTED_MESSAGE [ ] =
    { 0x5AA5 ^ 0x48
    , 0x5AA5 ^ 0x65
    , 0x5AA5 ^ 0x6C
    , 0x5AA5 ^ 0x6C
    , 0x5AA5 ^ 0x6F
    , 0x5AA5 ^ 0x2C
    , 0x5AA5 ^ 0x20
    , 0x5AA5 ^ 0x57
    , 0x5AA5 ^ 0x6F
    , 0x5AA5 ^ 0x72
    , 0x5AA5 ^ 0x6C
    , 0x5AA5 ^ 0x64
    , 0x5AA5 ^ 0x21
    , 0x5AA5 ^ 0x0A
    } ;

static const uint32_t HW_EXPECTED_CRC        = 0x9A1F6C3BU ;
static const uint64_t HW_EXPECTED_FNV        = UINT64_C ( 0xD58B3C7A4E2F1D09 ) ;
static const size_t   HW_EXPECTED_BYTE_LEN   = 14U ;
static const size_t   HW_EXPECTED_RUNE_COUNT = 14U ;

typedef struct AppContext
    { DIContainer * dic
    ; ByteSlice     raw_encoded
    ; ByteSlice     final_output
    ; Checksum      checksum
    ; ByteSlice     compiled_bytecode
    ; Expr        * root_ast
    ;
    }
    AppContext
    ;

static
Result
app_build_ast
    ( AppContext * ctx )
    { Result       r
    ; IAllocator * alloc
    ; size_t       i
    ; Expr       * root = NULL
    ; r = di_resolve ( ctx -> dic, "IAllocator" )
    ; if ( r . tag == RESULT_ERR ) return r
    ; alloc = ( IAllocator * ) r . data . value
    ; for ( i = 0 ; i < HW_ARRAY_LEN ( HW_ENCRYPTED_MESSAGE ) ; ++ i )
        { Expr * ldc_key
        ; Expr * ldc_val
        ; Expr * xor_op
        ; Expr * emit_op
        ; r = make_expr_ldc ( alloc, 0x5AA5, & ldc_key )
        ; if ( r . tag == RESULT_ERR ) return r
        ; r = make_expr_ldc ( alloc, HW_ENCRYPTED_MESSAGE [ i ], & ldc_val )
        ; if ( r . tag == RESULT_ERR ) return r
        ; r = make_expr_xor ( alloc, ldc_key, ldc_val, & xor_op )
        ; if ( r . tag == RESULT_ERR ) return r
        ; r = make_expr_emit ( alloc, xor_op, & emit_op )
        ; if ( r . tag == RESULT_ERR ) return r
        ; if ( root == NULL )
            { root = emit_op
            ; }
          else
            { Expr * seq_op
            ; r = make_expr_seq ( alloc, root, emit_op, & seq_op )
            ; if ( r . tag == RESULT_ERR ) return r
            ; root = seq_op
            ; }
        }
    ; { Expr * halt_op
      ; r = make_expr_halt ( alloc, & halt_op )
      ; if ( r . tag == RESULT_ERR ) return r
      ; { Expr * final_seq
        ; r = make_expr_seq ( alloc, root, halt_op, & final_seq )
        ; if ( r . tag == RESULT_ERR ) return r
        ; ctx -> root_ast = final_seq
        ; }
      }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
app_compile_ast
    ( AppContext * ctx )
    { Result       r
    ; IAllocator * alloc
    ; r = di_resolve ( ctx -> dic, "IAllocator" )
    ; if ( r . tag == RESULT_ERR ) return r
    ; alloc = ( IAllocator * ) r . data . value
    ; r = slice_alloc_in ( alloc, 256, & ctx -> compiled_bytecode )
    ; if ( r . tag == RESULT_ERR ) return r
    ; r = compile_ast ( alloc, ctx -> root_ast, & ctx -> compiled_bytecode )
    ; if ( r . tag == RESULT_ERR )
        { ERR_PROPAGATE ( r . data . error, "app_compile_ast" )
        ; return r
        ; }
    ; LOG_DEBUG_F ( "compiled ast to %zu bytes of bytecode", ctx -> compiled_bytecode . len )
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
app_run_vm
    ( AppContext * ctx )
    { VMContext    vm_ctx
    ; Result       r
    ; IAllocator * alloc
    ; r = di_resolve ( ctx -> dic, "IAllocator" )
    ; if ( r . tag == RESULT_ERR ) return r
    ; alloc = ( IAllocator * ) r . data . value
    ; vm_ctx . bytecode = ctx -> compiled_bytecode . data
    ; vm_ctx . code_len = ctx -> compiled_bytecode . len
    ; vm_ctx . pc       = 0
    ; vm_ctx . sp       = 0
    ; vm_ctx . alloc    = alloc
    ; vm_ctx . output   = & ctx -> raw_encoded
    ; { Result e = vm_run ( & vm_ctx )
      ; if ( e . tag == RESULT_ERR )
        { ERR_PROPAGATE ( e . data . error, "app_run_vm" )
        ; return e
        ; }
      }
    ; ctx -> checksum = checksum_compute_complex
        ( ctx -> raw_encoded . data
        , ctx -> raw_encoded . len
        , HW_EXPECTED_RUNE_COUNT
        )
    ; LOG_DEBUG_F
        ( "vm finished, len=%zu, crc32=0x%08X"
        , ctx -> checksum . byte_len
        , ctx -> checksum . crc
        )
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
app_verify_checksum
    ( const AppContext * ctx )
    { if ( ctx -> checksum . crc != HW_EXPECTED_CRC || ctx -> checksum . fnv != HW_EXPECTED_FNV || ctx -> checksum . byte_len != HW_EXPECTED_BYTE_LEN || ctx -> checksum . rune_count != HW_EXPECTED_RUNE_COUNT )
        { LOG_WARN_F
            ( "checksum mismatch: expected crc=0x%08X got 0x%08X"
            , HW_EXPECTED_CRC
            , ctx -> checksum . crc
            )
        ; }
      else
        { LOG_DEBUG_F ( "checksum verified ok" )
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
app_apply_pipeline
    ( AppContext * ctx )
    { Result       r
    ; ITransform * tfm
    ; IAllocator * alloc
    ; r = di_resolve ( ctx -> dic, "ITransform" )
    ; if ( r . tag == RESULT_ERR ) return r
    ; tfm = ( ITransform * ) r . data . value
    ; r = di_resolve ( ctx -> dic, "IAllocator" )
    ; if ( r . tag == RESULT_ERR ) return r
    ; alloc = ( IAllocator * ) r . data . value
    ; r = tfm -> vtable -> transform
        ( tfm -> instance
        , alloc
        , & ctx -> raw_encoded
        , & ctx -> final_output
        )
    ; if ( r . tag == RESULT_ERR )
        { ERR_PROPAGATE ( r . data . error, "app_apply_pipeline" )
        ; return r
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
app_emit_output
    ( AppContext * ctx )
    { Result    r
    ; IWriter * writer
    ; r = di_resolve ( ctx -> dic, "IWriter" )
    ; if ( r . tag == RESULT_ERR ) return r
    ; writer = ( IWriter * ) r . data . value
    ; r = writer -> vtable -> write
        ( writer -> instance
        , & ctx -> final_output
        )
    ; if ( r . tag == RESULT_ERR )
        { ERR_PROPAGATE ( r . data . error, "app_emit_output" )
        ; return r
        ; }
    ; r = writer -> vtable -> flush
        ( writer -> instance )
    ; if ( r . tag == RESULT_ERR )
        { ERR_PROPAGATE ( r . data . error, "app_emit_output" )
        ; return r
        ; }
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
Result
execute_application
    ( DIContainer * dic )
    { AppContext   ctx
    ; Result       e
    ; IAllocator * alloc
    ; ctx . dic = dic
    ; e = di_resolve ( dic, "IAllocator" )
    ; if ( e . tag == RESULT_ERR ) return e
    ; alloc = ( IAllocator * ) e . data . value
    ; e = slice_alloc_in ( alloc, 64, & ctx . raw_encoded )
    ; if ( e . tag == RESULT_ERR ) return e
    ; e = slice_alloc_in ( alloc, 67, & ctx . final_output )
    ; if ( e . tag == RESULT_ERR ) return e
    ; memset ( & ctx . checksum, 0, sizeof ( ctx . checksum ) )
    ; e = app_build_ast ( & ctx )
    ; if ( e . tag == RESULT_ERR ) return e
    ; e = app_compile_ast ( & ctx )
    ; if ( e . tag == RESULT_ERR ) return e
    ; e = app_run_vm ( & ctx )
    ; if ( e . tag == RESULT_ERR ) return e
    ; e = app_verify_checksum ( & ctx )
    ; if ( e . tag == RESULT_ERR ) return e
    ; e = app_apply_pipeline ( & ctx )
    ; if ( e . tag == RESULT_ERR ) return e
    ; e = app_emit_output ( & ctx )
    ; if ( e . tag == RESULT_ERR ) return e
    ; { Result res
      ; res . tag          = RESULT_OK
      ; res . data . value = NULL
      ; return res
      ; }
    }

static
void
HW_COLD
print_error_trace
    ( const Error * e )
    { size_t i
    ; fprintf
        ( stderr
        , "error: [%s] %s (errno=%d)\n"
        , ERROR_STRINGS [ e -> code ]
        , e -> msg
        , e -> sys_errno
        )
    ; for ( i = 0 ; i < e -> depth ; ++ i )
        { fprintf
            ( stderr
            , "  #%zu %s:%u in %s\n"
            , i
            , e -> trace [ i ] . file
            , e -> trace [ i ] . line
            , e -> trace [ i ] . func
            )
        ; }
    }

int
main
    ( int    argc
    , char * argv [ ]
    )
    { Arena                global_arena
    ; IAllocator           alloc_iface
    ; BufferedStreamWriter main_writer
    ; IWriter              writer_iface
    ; StderrLogger         main_logger
    ; ILogger              logger_iface
    ; ITransform           tfm_iface
    ; DIContainer          dic
    ; Result               e
    ; int                  sig
    ; size_t               i
    ; bool                 use_bom = false
    ; bool                 verbose = false
    ; e = platform_init ( )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; return EXIT_FAILURE
        ; }
    ; e = signals_install ( )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; return EXIT_FAILURE
        ; }
    ; for ( i = 1 ; i < ( size_t ) argc ; ++ i )
        { if ( strcmp ( argv [ i ], "--verbose" ) == 0 )
            { verbose = true
            ; }
          else if ( strcmp ( argv [ i ], "--bom" ) == 0 )
            { use_bom = true
            ; }
        }
    ; main_logger . sink      = stderr
    ; main_logger . enabled   = verbose
    ; main_logger . min_level = LOG_DEBUG
    ; logger_iface . vtable   = & STDERR_LOGGER_VTABLE
    ; logger_iface . instance = & main_logger
    ; g_current_logger = & logger_iface
    ; e = arena_init ( & global_arena )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; return EXIT_FAILURE
        ; }
    ; alloc_iface . vtable   = & ARENA_VTABLE
    ; alloc_iface . instance = & global_arena
    ; e = buffered_stream_init
        ( & main_writer
        , & alloc_iface
        , stdout
        , HW_WRITER_BUF_CAP
        , platform_is_tty ( stdout )
        )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; writer_iface . vtable   = & BUFFERED_STREAM_VTABLE
    ; writer_iface . instance = & main_writer
    ; tfm_iface . vtable   = use_bom ? & BOM_TRANSFORM_VTABLE : & IDENTITY_TRANSFORM_VTABLE
    ; tfm_iface . instance = NULL
    ; e = di_init ( & dic, & alloc_iface )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; e = di_register ( & dic, "IAllocator", & alloc_iface )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; e = di_register ( & dic, "ILogger", & logger_iface )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; e = di_register ( & dic, "IWriter", & writer_iface )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; e = di_register ( & dic, "ITransform", & tfm_iface )
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; g_panic_active = true
    ; if ( ( sig = setjmp ( g_panic_jmp ) ) != 0 )
        { fprintf ( stderr, "fatal: caught signal %d\n", sig )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; e = execute_application ( & dic )
    ; g_panic_active = false
    ; if ( e . tag == RESULT_ERR )
        { print_error_trace ( & e . data . error )
        ; arena_free ( & global_arena )
        ; return EXIT_FAILURE
        ; }
    ; arena_free ( & global_arena )
    ; return EXIT_SUCCESS
    ; }
