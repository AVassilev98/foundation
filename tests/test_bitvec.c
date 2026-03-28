#include <foundation/bitvec.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- Harness ------------------------------------------------------------- */

static int g_failed = 0;

#define ASSERT(cond, msg)                                               \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "  FAIL  %s  (line %d)\n", msg, __LINE__); \
            g_failed++;                                                 \
        }                                                               \
    } while (0)

#define TEST(name) static void name(void)
#define RUN(name)  do { printf("%-40s", #name); name(); \
                        printf("%s\n", g_failed == _prev ? "ok" : ""); \
                        _prev = g_failed; } while(0)

/* ---- Instantiate --------------------------------------------------------- */

FDN_BITVEC_DEFINE(BitSet)

/* ---- Tests --------------------------------------------------------------- */

TEST(test_init_is_empty) {
    BitSet bs;
    BitSet_init(&bs);
    ASSERT(BitSet_is_empty(&bs), "new bitvec is empty");
    ASSERT(BitSet_len(&bs) == 0, "len == 0");
    ASSERT(BitSet_cap(&bs) == 0, "cap == 0");
    ASSERT(bs.data == NULL,      "data == NULL");
    BitSet_free(&bs);
}

TEST(test_resize_len) {
    BitSet bs;
    BitSet_init(&bs);
    ASSERT(BitSet_resize(&bs, 32), "resize succeeds");
    ASSERT(BitSet_len(&bs) == 32,  "len == 32");
    ASSERT(BitSet_cap(&bs) >= 32,  "cap >= 32");
    BitSet_free(&bs);
}

TEST(test_bits_zero_after_resize) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 64);
    for (size_t i = 0; i < 64; i++)
        ASSERT(!BitSet_get(&bs, i), "bit is 0 after resize");
    BitSet_free(&bs);
}

TEST(test_set_get) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 64);
    BitSet_set(&bs, 0);
    BitSet_set(&bs, 7);
    BitSet_set(&bs, 8);
    BitSet_set(&bs, 63);
    ASSERT( BitSet_get(&bs,  0), "bit 0 set");
    ASSERT( BitSet_get(&bs,  7), "bit 7 set");
    ASSERT( BitSet_get(&bs,  8), "bit 8 set");
    ASSERT( BitSet_get(&bs, 63), "bit 63 set");
    ASSERT(!BitSet_get(&bs,  1), "bit 1 clear");
    ASSERT(!BitSet_get(&bs, 62), "bit 62 clear");
    BitSet_free(&bs);
}

TEST(test_unset) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 16);
    BitSet_set(&bs, 5);
    ASSERT( BitSet_get(&bs, 5), "bit 5 set");
    BitSet_unset(&bs, 5);
    ASSERT(!BitSet_get(&bs, 5), "bit 5 clear after unset");
    BitSet_unset(&bs, 5);       /* no-op */
    ASSERT(!BitSet_get(&bs, 5), "still clear after second unset");
    BitSet_free(&bs);
}

TEST(test_toggle) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 16);
    BitSet_toggle(&bs, 3);
    ASSERT( BitSet_get(&bs, 3), "bit 3 set after toggle");
    BitSet_toggle(&bs, 3);
    ASSERT(!BitSet_get(&bs, 3), "bit 3 clear after second toggle");
    BitSet_free(&bs);
}

TEST(test_get_out_of_bounds) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 8);
    ASSERT(!BitSet_get(&bs, 8),   "OOB returns false");
    ASSERT(!BitSet_get(&bs, 999), "far OOB returns false");
    BitSet_set(&bs,  8);          /* no-op */
    BitSet_unset(&bs, 8);         /* no-op */
    BitSet_toggle(&bs, 8);        /* no-op */
    ASSERT(BitSet_len(&bs) == 8,  "len unchanged after OOB ops");
    BitSet_free(&bs);
}

TEST(test_count) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 64);
    ASSERT(BitSet_count(&bs) == 0, "count == 0 initially");
    BitSet_set(&bs, 0);
    BitSet_set(&bs, 1);
    BitSet_set(&bs, 63);
    ASSERT(BitSet_count(&bs) == 3, "count == 3");
    BitSet_unset(&bs, 1);
    ASSERT(BitSet_count(&bs) == 2, "count == 2 after unset");
    BitSet_free(&bs);
}

TEST(test_count_partial_byte) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 5);         /* only 5 bits in one byte */
    BitSet_set(&bs, 0);
    BitSet_set(&bs, 4);
    ASSERT(BitSet_count(&bs) == 2, "count == 2 for partial byte");
    BitSet_free(&bs);
}

TEST(test_clear_zeros_bits) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 32);
    BitSet_set(&bs, 0);
    BitSet_set(&bs, 31);
    BitSet_clear(&bs);
    ASSERT(BitSet_is_empty(&bs),   "empty after clear");
    ASSERT(BitSet_cap(&bs) >= 32,  "allocation kept after clear");
    /* Grow back and verify bits are 0 */
    BitSet_resize(&bs, 32);
    ASSERT(BitSet_count(&bs) == 0, "bits are 0 after clear and resize");
    BitSet_free(&bs);
}

TEST(test_shrink_zeroes_bits) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 16);
    BitSet_set(&bs, 8);
    BitSet_set(&bs, 15);
    BitSet_resize(&bs, 8);         /* shrink — bits 8..15 removed */
    BitSet_resize(&bs, 16);        /* grow back */
    ASSERT(!BitSet_get(&bs,  8), "bit 8 zeroed by shrink");
    ASSERT(!BitSet_get(&bs, 15), "bit 15 zeroed by shrink");
    BitSet_free(&bs);
}

TEST(test_reserve) {
    BitSet bs;
    BitSet_init(&bs);
    ASSERT(BitSet_reserve(&bs, 128), "reserve succeeds");
    ASSERT(BitSet_cap(&bs) >= 128,   "cap >= 128");
    ASSERT(BitSet_len(&bs) == 0,     "len still 0 after reserve");
    size_t cap = BitSet_cap(&bs);
    ASSERT(BitSet_reserve(&bs, 10),  "reserve smaller succeeds");
    ASSERT(BitSet_cap(&bs) == cap,   "cap unchanged for smaller reserve");
    BitSet_free(&bs);
}

TEST(test_growth_across_realloc) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 1024);
    for (size_t i = 0; i < 1024; i += 2)
        BitSet_set(&bs, i);
    ASSERT(BitSet_count(&bs) == 512, "count == 512");
    for (size_t i = 0; i < 1024; i++)
        ASSERT(BitSet_get(&bs, i) == (i % 2 == 0), "bit pattern survives realloc");
    BitSet_free(&bs);
}

TEST(test_free_resets_state) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 64);
    BitSet_set(&bs, 0);
    BitSet_free(&bs);
    ASSERT(bs.data == NULL, "data NULL after free");
    ASSERT(bs.len  == 0,    "len 0 after free");
    ASSERT(bs.cap  == 0,    "cap 0 after free");
}

TEST(test_all_set_basic) {
    BitSet bs;
    uint32_t idx;
    BitSet_init(&bs);
    BitSet_resize(&bs, 32);
    BitSet_set_range(&bs, 8, 16);
    ASSERT( BitSet_all_set(&bs,  8, 16, NULL),                    "all set in fully set range");
    ASSERT(!BitSet_all_set(&bs,  0, 16, &idx) && idx == 0,        "first clear bit at index 0");
    ASSERT(!BitSet_all_set(&bs,  7, 16, &idx) && idx == 7,        "first clear bit at index 7");
    ASSERT(!BitSet_all_set(&bs,  8, 17, &idx) && idx == 24,       "first clear bit at index 24");
    BitSet_free(&bs);
}

TEST(test_all_clear_basic) {
    BitSet bs;
    uint32_t idx;
    BitSet_init(&bs);
    BitSet_resize(&bs, 32);
    BitSet_set_range(&bs, 8, 16);
    ASSERT( BitSet_all_clear(&bs,  0,  8, NULL),                  "all clear before set range");
    ASSERT( BitSet_all_clear(&bs, 24,  8, NULL),                  "all clear after set range");
    ASSERT(!BitSet_all_clear(&bs,  8, 16, &idx) && idx == 8,      "first set bit at index 8");
    ASSERT(!BitSet_all_clear(&bs,  7, 16, &idx) && idx == 8,      "first set bit at index 8 when starting at 7");
    BitSet_free(&bs);
}

TEST(test_all_set_single_byte) {
    BitSet bs;
    uint32_t idx;
    BitSet_init(&bs);
    BitSet_resize(&bs, 8);
    BitSet_set_range(&bs, 2, 4);            /* bits 2,3,4,5 set */
    ASSERT( BitSet_all_set(&bs,   2, 4, NULL),                    "exact range set");
    ASSERT(!BitSet_all_set(&bs,   1, 4, &idx) && idx == 1,        "first clear bit at index 1");
    ASSERT(!BitSet_all_set(&bs,   2, 5, &idx) && idx == 6,        "first clear bit at index 6");
    ASSERT( BitSet_all_clear(&bs, 0, 2, NULL),                    "bits 0-1 clear");
    ASSERT( BitSet_all_clear(&bs, 6, 2, NULL),                    "bits 6-7 clear");
    BitSet_free(&bs);
}

TEST(test_all_set_cross_byte_boundary) {
    BitSet bs;
    uint32_t idx;
    BitSet_init(&bs);
    BitSet_resize(&bs, 24);
    BitSet_set_range(&bs, 4, 16);           /* bits 4..19 set, crosses bytes 0/1/2 */
    ASSERT( BitSet_all_set(&bs,   4, 16, NULL),                   "full set range");
    ASSERT( BitSet_all_set(&bs,   4,  4, NULL),                   "subset within first byte");
    ASSERT( BitSet_all_set(&bs,   8,  8, NULL),                   "middle full byte");
    ASSERT( BitSet_all_set(&bs,  16,  4, NULL),                   "subset within last byte");
    ASSERT(!BitSet_all_set(&bs,   3, 16, &idx) && idx == 3,       "first clear bit at index 3");
    ASSERT(!BitSet_all_set(&bs,   4, 17, &idx) && idx == 20,      "first clear bit at index 20");
    ASSERT( BitSet_all_clear(&bs, 0,  4, NULL),                   "bits before range clear");
    ASSERT( BitSet_all_clear(&bs, 20, 4, NULL),                   "bits after range clear");
    BitSet_free(&bs);
}

TEST(test_all_set_out_of_bounds) {
    BitSet bs;
    BitSet_init(&bs);
    BitSet_resize(&bs, 8);
    BitSet_set_range(&bs, 0, 8);
    ASSERT(!BitSet_all_set(&bs,   0, 0, NULL), "count 0 returns false");
    ASSERT(!BitSet_all_set(&bs,   8, 1, NULL), "start == len returns false");
    ASSERT(!BitSet_all_set(&bs,   4, 8, NULL), "range exceeds len returns false");
    ASSERT(!BitSet_all_clear(&bs, 0, 0, NULL), "all_clear count 0 returns false");
    ASSERT(!BitSet_all_clear(&bs, 8, 1, NULL), "all_clear OOB returns false");
    BitSet_free(&bs);
}

/* ---- Runner -------------------------------------------------------------- */

int main(void) {
    int _prev = 0;
    RUN(test_init_is_empty);
    RUN(test_resize_len);
    RUN(test_bits_zero_after_resize);
    RUN(test_set_get);
    RUN(test_unset);
    RUN(test_toggle);
    RUN(test_get_out_of_bounds);
    RUN(test_count);
    RUN(test_count_partial_byte);
    RUN(test_clear_zeros_bits);
    RUN(test_shrink_zeroes_bits);
    RUN(test_reserve);
    RUN(test_growth_across_realloc);
    RUN(test_free_resets_state);
    RUN(test_all_set_basic);
    RUN(test_all_clear_basic);
    RUN(test_all_set_single_byte);
    RUN(test_all_set_cross_byte_boundary);
    RUN(test_all_set_out_of_bounds);

    printf("\n%d test(s) failed.\n", g_failed);
    return g_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
