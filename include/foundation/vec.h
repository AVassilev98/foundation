#pragma once

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/*
 * FDN_VEC_DEFINE(T, Name)
 *
 * Generates a typed dynamic array and its associated functions.
 * All functions are static inline — include this header wherever you need it;
 * no separate .c file is required.
 *
 * Example:
 *
 *   FDN_VEC_DEFINE(int, IntVec)
 *
 *   IntVec v;
 *   IntVec_init(&v);
 *   IntVec_push(&v, 1);
 *   IntVec_push(&v, 2);
 *   printf("%d\n", *IntVec_get(&v, 0));  // 1
 *   IntVec_free(&v);
 *
 * Pointer types work too:
 *
 *   FDN_VEC_DEFINE(MyStruct *, MyPtrVec)
 */

#define FDN_VEC_DEFINE(T, Name)                                                 \
                                                                                \
typedef struct {                                                                 \
    T      *data;                                                                \
    size_t  len;                                                                 \
    size_t  cap;                                                                 \
} Name;                                                                          \
                                                                                \
static inline void Name##_init(Name *v) {                                        \
    v->data = NULL;                                                              \
    v->len  = 0;                                                                 \
    v->cap  = 0;                                                                 \
}                                                                                \
                                                                                \
static inline void Name##_free(Name *v) {                                        \
    free(v->data);                                                               \
    v->data = NULL;                                                              \
    v->len  = 0;                                                                 \
    v->cap  = 0;                                                                 \
}                                                                                \
                                                                                \
/* Reset length to zero, keep allocation. */                                     \
static inline void Name##_clear(Name *v) {                                       \
    v->len = 0;                                                                  \
}                                                                                \
                                                                                \
/* Ensure capacity for at least min_cap elements. */                             \
static inline bool Name##_reserve(Name *v, size_t min_cap) {                    \
    if (min_cap <= v->cap) return true;                                          \
    size_t new_cap = v->cap ? v->cap * 2 : 8;                                   \
    while (new_cap < min_cap) new_cap *= 2;                                      \
    T *p = (T *)realloc(v->data, new_cap * sizeof(T));                           \
    if (!p) return false;                                                        \
    v->data = p;                                                                 \
    v->cap  = new_cap;                                                           \
    return true;                                                                 \
}                                                                                \
                                                                                \
/* Append an element. Returns false on OOM. */                                   \
static inline bool Name##_push(Name *v, T elem) {                               \
    if (!Name##_reserve(v, v->len + 1)) return false;                            \
    v->data[v->len++] = elem;                                                    \
    return true;                                                                 \
}                                                                                \
                                                                                \
/* Remove the last element. No-op if empty. */                                   \
static inline void Name##_pop(Name *v) {                                         \
    if (v->len > 0) v->len--;                                                    \
}                                                                                \
                                                                                \
/* Insert at index, shifting elements right. Returns false on OOM. */           \
static inline bool Name##_insert(Name *v, size_t i, T elem) {                   \
    if (i > v->len) return false;                                                \
    if (!Name##_reserve(v, v->len + 1)) return false;                            \
    memmove(&v->data[i + 1], &v->data[i], (v->len - i) * sizeof(T));            \
    v->data[i] = elem;                                                           \
    v->len++;                                                                    \
    return true;                                                                 \
}                                                                                \
                                                                                \
/* Remove at index, shifting elements left. Preserves order. */                  \
static inline void Name##_remove(Name *v, size_t i) {                           \
    if (i >= v->len) return;                                                     \
    memmove(&v->data[i], &v->data[i + 1], (v->len - i - 1) * sizeof(T));        \
    v->len--;                                                                    \
}                                                                                \
                                                                                \
/* Remove at index by swapping with the last element. O(1), breaks order. */    \
static inline void Name##_swap_remove(Name *v, size_t i) {                      \
    if (i >= v->len) return;                                                     \
    v->data[i] = v->data[--v->len];                                              \
}                                                                                \
                                                                                \
/* Return pointer to element at index, or NULL if out of bounds. */              \
static inline T *Name##_get(const Name *v, size_t i) {                          \
    return (i < v->len) ? &v->data[i] : NULL;                                   \
}                                                                                \
                                                                                \
/* Return pointer to first element, or NULL if empty. */                         \
static inline T *Name##_front(const Name *v) {                                   \
    return v->len ? &v->data[0] : NULL;                                          \
}                                                                                \
                                                                                \
/* Return pointer to last element, or NULL if empty. */                          \
static inline T *Name##_back(const Name *v) {                                    \
    return v->len ? &v->data[v->len - 1] : NULL;                                 \
}                                                                                \
                                                                                \
static inline size_t Name##_len     (const Name *v) { return v->len;       }    \
static inline size_t Name##_cap     (const Name *v) { return v->cap;       }    \
static inline bool   Name##_is_empty(const Name *v) { return v->len == 0;  }
