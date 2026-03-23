#pragma once

#include <stddef.h>
#include <stdbool.h>

/*
 * FDN_SPAN_DEFINE(T, Name)
 *
 * Generates a typed non-owning view over a contiguous array and its associated
 * functions. A span does not own its memory — it points into existing storage.
 *
 * Example:
 *
 *   FDN_SPAN_DEFINE(int, IntSpan)
 *
 *   int buf[] = { 1, 2, 3 };
 *   IntSpan s = IntSpan_from(buf, 3);
 *   printf("%d\n", *IntSpan_get(&s, 1));  // 2
 *
 *   IntSpan sub = IntSpan_slice(&s, 1, 3);  // elements [1, 3)
 */

#define FDN_SPAN_DEFINE(T, Name)                                                \
                                                                                \
typedef struct Name {                                                           \
    T       *ptr;                                                               \
    size_t   len;                                                               \
} Name;                                                                         \
                                                                                \
static inline Name Name##_from(T *ptr, size_t len)                             \
{                                                                               \
    return (Name){ .ptr = ptr, .len = len };                                    \
}                                                                               \
                                                                                \
static inline Name Name##_empty(void)                                          \
{                                                                               \
    return (Name){ .ptr = NULL, .len = 0 };                                     \
}                                                                               \
                                                                                \
static inline size_t Name##_len(const Name *s)                                 \
{                                                                               \
    return s->len;                                                              \
}                                                                               \
                                                                                \
static inline bool Name##_is_empty(const Name *s)                              \
{                                                                               \
    return s->len == 0;                                                         \
}                                                                               \
                                                                                \
static inline T *Name##_get(const Name *s, size_t i)                           \
{                                                                               \
    return &s->ptr[i];                                                          \
}                                                                               \
                                                                                \
static inline T *Name##_front(const Name *s)                                   \
{                                                                               \
    return &s->ptr[0];                                                          \
}                                                                               \
                                                                                \
static inline T *Name##_back(const Name *s)                                    \
{                                                                               \
    return &s->ptr[s->len - 1];                                                 \
}                                                                               \
                                                                                \
static inline Name Name##_slice(const Name *s, size_t begin, size_t end)       \
{                                                                               \
    return (Name){ .ptr = s->ptr + begin, .len = end - begin };                 \
}                                                                               \
                                                                                \
static inline Name Name##_drop_front(const Name *s, size_t n)                  \
{                                                                               \
    return (Name){ .ptr = s->ptr + n, .len = s->len - n };                      \
}                                                                               \
                                                                                \
static inline Name Name##_take_front(const Name *s, size_t n)                  \
{                                                                               \
    return (Name){ .ptr = s->ptr, .len = n };                                   \
}
