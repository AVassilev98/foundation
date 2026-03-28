#pragma once

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/*
 * FDN_BITVEC_DEFINE(Name)
 *
 * Generates a dynamic bit vector type named `Name`.
 * `len` and `cap` are measured in bits; storage is a uint8_t array.
 * All functions are static inline — no separate .c file required.
 *
 * Invariant: bits in [len, cap) are always 0, so count() needs no masking.
 *
 * Example:
 *
 *   FDN_BITVEC_DEFINE(BitSet)
 *
 *   BitSet bs;
 *   BitSet_init(&bs);
 *   BitSet_resize(&bs, 64);
 *   BitSet_set(&bs, 7);
 *   bool v = BitSet_get(&bs, 7);       // true
 *   printf("%zu\n", BitSet_count(&bs)); // 1
 *   BitSet_free(&bs);
 */


#define FDN_BITVEC_DEFINE(Name)                                                 \
                                                                                \
typedef struct {                                                                 \
    uint8_t *data;                                                               \
    size_t   len;                                                                \
    size_t   cap;                                                                \
} Name;                                                                          \
                                                                                \
static inline void Name##_init(Name *bv) {                                       \
    bv->data = NULL;                                                             \
    bv->len  = 0;                                                                \
    bv->cap  = 0;                                                                \
}                                                                                \
                                                                                \
static inline void Name##_free(Name *bv) {                                       \
    free(bv->data);                                                              \
    bv->data = NULL;                                                             \
    bv->len  = 0;                                                                \
    bv->cap  = 0;                                                                \
}                                                                                \
                                                                                \
/* Ensure capacity for at least min_cap bits. New bytes are zeroed. */           \
static inline bool Name##_reserve(Name *bv, size_t min_cap) {                   \
    if (min_cap <= bv->cap) return true;                                         \
    size_t new_cap = bv->cap ? bv->cap * 2 : 64;                                \
    while (new_cap < min_cap) new_cap *= 2;                                      \
    size_t old_bytes = (bv->cap + 7) / 8;                                       \
    size_t new_bytes = (new_cap + 7) / 8;                                       \
    uint8_t *p = (uint8_t *)realloc(bv->data, new_bytes);                       \
    if (!p) return false;                                                        \
    memset(p + old_bytes, 0, new_bytes - old_bytes);                            \
    bv->data = p;                                                                \
    bv->cap  = new_cap;                                                          \
    return true;                                                                 \
}                                                                                \
                                                                                \
/* Resize to n bits. New bits are 0. Bits removed on shrink are zeroed. */       \
static inline bool Name##_resize(Name *bv, size_t n) {                          \
    if (n > bv->cap && !Name##_reserve(bv, n)) return false;                    \
    if (n < bv->len) {                                                           \
        size_t byte = n / 8;                                                     \
        size_t end  = (bv->len + 7) / 8;                                        \
        if (n % 8) {                                                             \
            bv->data[byte] &= (uint8_t)((1u << (n % 8)) - 1u);                 \
            byte++;                                                              \
        }                                                                        \
        if (end > byte) memset(bv->data + byte, 0, end - byte);                 \
    }                                                                            \
    bv->len = n;                                                                 \
    return true;                                                                 \
}                                                                                \
                                                                                \
/* Reset length to zero and zero all bits, keep allocation. */                   \
static inline void Name##_clear(Name *bv) {                                      \
    if (bv->len) memset(bv->data, 0, (bv->len + 7) / 8);                       \
    bv->len = 0;                                                                 \
}                                                                                \
                                                                                \
/* Return value of bit i, or false if out of bounds. */                          \
static inline bool Name##_get(const Name *bv, size_t i) {                       \
    if (i >= bv->len) return false;                                              \
    return (bool)((bv->data[i / 8] >> (i % 8)) & 1u);                          \
}                                                                                \
                                                                                \
/* Set bit i to 1. No-op if out of bounds. */                                    \
static inline void Name##_set(Name *bv, size_t i) {                             \
    if (i >= bv->len) return;                                                    \
    bv->data[i / 8] |= (uint8_t)(1u << (i % 8));                               \
}                                                                                \
                                                                                \
/* Set bit i to 0. No-op if out of bounds. */                                    \
static inline void Name##_unset(Name *bv, size_t i) {                           \
    if (i >= bv->len) return;                                                    \
    bv->data[i / 8] &= (uint8_t)(~(1u << (i % 8)));                            \
}                                                                                \
                                                                                \
/* Flip bit i. No-op if out of bounds. */                                        \
static inline void Name##_toggle(Name *bv, size_t i) {                          \
    if (i >= bv->len) return;                                                    \
    bv->data[i / 8] ^= (uint8_t)(1u << (i % 8));                               \
}                                                                                \
                                                                                \
/* Set count bits to 1 starting at start. Clamps to bv->len. */                 \
static inline void Name##_set_range(Name *bv, size_t start, size_t count) {     \
    if (start >= bv->len || count == 0) return;                                  \
    if (count > bv->len - start) count = bv->len - start;                       \
    size_t end        = start + count;                                           \
    size_t first_byte = start / 8;                                               \
    size_t last_byte  = (end - 1) / 8;                                           \
    if (first_byte == last_byte) {                                               \
        bv->data[first_byte] |= (uint8_t)(((1u << count) - 1u) << (start % 8)); \
        return;                                                                  \
    }                                                                            \
    bv->data[first_byte] |= (uint8_t)(~((1u << (start % 8)) - 1u));            \
    if (last_byte > first_byte + 1)                                              \
        memset(bv->data + first_byte + 1, 0xffu, last_byte - first_byte - 1);  \
    size_t tail = end % 8;                                                       \
    bv->data[last_byte] |= tail ? (uint8_t)((1u << tail) - 1u) : 0xffu;        \
}                                                                                \
                                                                                \
/* Set count bits to 0 starting at start. Clamps to bv->len. */                 \
static inline void Name##_unset_range(Name *bv, size_t start, size_t count) {   \
    if (start >= bv->len || count == 0) return;                                  \
    if (count > bv->len - start) count = bv->len - start;                       \
    size_t end        = start + count;                                           \
    size_t first_byte = start / 8;                                               \
    size_t last_byte  = (end - 1) / 8;                                           \
    if (first_byte == last_byte) {                                               \
        bv->data[first_byte] &= (uint8_t)~(((1u << count) - 1u) << (start % 8)); \
        return;                                                                  \
    }                                                                            \
    bv->data[first_byte] &= (uint8_t)((1u << (start % 8)) - 1u);               \
    if (last_byte > first_byte + 1)                                              \
        memset(bv->data + first_byte + 1, 0, last_byte - first_byte - 1);      \
    size_t tail = end % 8;                                                       \
    bv->data[last_byte] &= tail ? (uint8_t)(~((1u << tail) - 1u)) : 0u;        \
}                                                                                \
                                                                                \
/* Flip count bits starting at start. Clamps to bv->len. */                     \
static inline void Name##_toggle_range(Name *bv, size_t start, size_t count) {  \
    if (start >= bv->len || count == 0) return;                                  \
    if (count > bv->len - start) count = bv->len - start;                       \
    size_t end        = start + count;                                           \
    size_t first_byte = start / 8;                                               \
    size_t last_byte  = (end - 1) / 8;                                           \
    if (first_byte == last_byte) {                                               \
        bv->data[first_byte] ^= (uint8_t)(((1u << count) - 1u) << (start % 8)); \
        return;                                                                  \
    }                                                                            \
    bv->data[first_byte] ^= (uint8_t)(~((1u << (start % 8)) - 1u));            \
    for (size_t b = first_byte + 1; b < last_byte; b++)                         \
        bv->data[b] ^= 0xffu;                                                   \
    size_t tail = end % 8;                                                       \
    bv->data[last_byte] ^= tail ? (uint8_t)((1u << tail) - 1u) : 0xffu;        \
}                                                                                \
                                                                                \
/* Check if all count bits starting at start are 1.                             \
 * Returns true on success. On failure, returns false and writes the index of   \
 * the first clear bit to *out_index (if non-NULL). out_index is not written    \
 * on success. Returns false without writing out_index for invalid arguments. */\
static inline bool Name##_all_set(const Name *bv, size_t start, size_t count,   \
                                   uint32_t *out_index) {                        \
    if (start >= bv->len || count == 0 || count > bv->len - start) return false;\
    size_t _end = start + count;                                                 \
    size_t _fb  = start / 8;                                                     \
    size_t _lb  = (_end - 1) / 8;                                                \
    uint8_t _m, _bd;                                                             \
    if (_fb == _lb) {                                                            \
        _m  = (uint8_t)(((1u << count) - 1u) << (start % 8));                   \
        _bd = _m & ~bv->data[_fb];                                               \
        if (!_bd) return true;                                                   \
        if (out_index) *out_index = (uint32_t)(_fb * 8 + __builtin_ctz(_bd));   \
        return false;                                                            \
    }                                                                            \
    _m  = (uint8_t)(~((1u << (start % 8)) - 1u));                               \
    _bd = _m & ~bv->data[_fb];                                                   \
    if (_bd) { if (out_index) *out_index = (uint32_t)(_fb * 8 + __builtin_ctz(_bd)); return false; } \
    for (size_t _b = _fb + 1; _b < _lb; _b++) {                                 \
        _bd = (uint8_t)~bv->data[_b];                                            \
        if (_bd) { if (out_index) *out_index = (uint32_t)(_b * 8 + __builtin_ctz(_bd)); return false; } \
    }                                                                            \
    size_t _tl = _end % 8;                                                       \
    _m  = _tl ? (uint8_t)((1u << _tl) - 1u) : 0xffu;                           \
    _bd = _m & ~bv->data[_lb];                                                   \
    if (!_bd) return true;                                                       \
    if (out_index) *out_index = (uint32_t)(_lb * 8 + __builtin_ctz(_bd));       \
    return false;                                                                \
}                                                                                \
                                                                                \
/* Check if all count bits starting at start are 0.                             \
 * Returns true on success. On failure, returns false and writes the index of   \
 * the first set bit to *out_index (if non-NULL). out_index is not written      \
 * on success. Returns false without writing out_index for invalid arguments. */\
static inline bool Name##_all_clear(const Name *bv, size_t start, size_t count, \
                                     uint32_t *out_index) {                      \
    if (start >= bv->len || count == 0 || count > bv->len - start) return false;\
    size_t _end = start + count;                                                 \
    size_t _fb  = start / 8;                                                     \
    size_t _lb  = (_end - 1) / 8;                                                \
    uint8_t _m, _bd;                                                             \
    if (_fb == _lb) {                                                            \
        _m  = (uint8_t)(((1u << count) - 1u) << (start % 8));                   \
        _bd = _m & bv->data[_fb];                                                \
        if (!_bd) return true;                                                   \
        if (out_index) *out_index = (uint32_t)(_fb * 8 + __builtin_ctz(_bd));   \
        return false;                                                            \
    }                                                                            \
    _m  = (uint8_t)(~((1u << (start % 8)) - 1u));                               \
    _bd = _m & bv->data[_fb];                                                    \
    if (_bd) { if (out_index) *out_index = (uint32_t)(_fb * 8 + __builtin_ctz(_bd)); return false; } \
    for (size_t _b = _fb + 1; _b < _lb; _b++) {                                 \
        _bd = bv->data[_b];                                                      \
        if (_bd) { if (out_index) *out_index = (uint32_t)(_b * 8 + __builtin_ctz(_bd)); return false; } \
    }                                                                            \
    size_t _tl = _end % 8;                                                       \
    _m  = _tl ? (uint8_t)((1u << _tl) - 1u) : 0xffu;                           \
    _bd = _m & bv->data[_lb];                                                    \
    if (!_bd) return true;                                                       \
    if (out_index) *out_index = (uint32_t)(_lb * 8 + __builtin_ctz(_bd));       \
    return false;                                                                \
}                                                                                \
                                                                                \
/* Return number of set bits. */                                                 \
static inline size_t Name##_count(const Name *bv) {                             \
    size_t n     = 0;                                                            \
    size_t bytes = (bv->len + 7) / 8;                                           \
    for (size_t i = 0; i < bytes; i++) {                                         \
        uint8_t b = bv->data[i];                                                 \
        b = (uint8_t)(b - ((b >> 1) & 0x55u));                                  \
        b = (uint8_t)((b & 0x33u) + ((b >> 2) & 0x33u));                       \
        b = (uint8_t)((b + (b >> 4)) & 0x0fu);                                  \
        n += b;                                                                  \
    }                                                                            \
    return n;                                                                    \
}                                                                                \
                                                                                \
static inline size_t Name##_len     (const Name *bv) { return bv->len;      }   \
static inline size_t Name##_cap     (const Name *bv) { return bv->cap;      }   \
static inline bool   Name##_is_empty(const Name *bv) { return bv->len == 0; }
