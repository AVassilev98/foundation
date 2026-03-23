#include <foundation/vec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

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

/* ---- Instantiate vec types used in tests --------------------------------- */

FDN_VEC_DEFINE(int,      IntVec)
FDN_VEC_DEFINE(float,    FloatVec)
FDN_VEC_DEFINE(uint8_t,  ByteVec)

typedef struct { int x, y; } Point;
FDN_VEC_DEFINE(Point, PointVec)

/* ---- Tests --------------------------------------------------------------- */

TEST(test_init_is_empty) {
    IntVec v;
    IntVec_init(&v);
    ASSERT(IntVec_is_empty(&v),   "new vec is empty");
    ASSERT(IntVec_len(&v) == 0,   "len == 0");
    ASSERT(IntVec_cap(&v) == 0,   "cap == 0");
    ASSERT(v.data == NULL,        "data == NULL");
    IntVec_free(&v);
}

TEST(test_push_and_get) {
    IntVec v;
    IntVec_init(&v);
    for (int i = 0; i < 16; i++)
        ASSERT(IntVec_push(&v, i), "push succeeds");
    ASSERT(IntVec_len(&v) == 16, "len == 16");
    for (int i = 0; i < 16; i++)
        ASSERT(*IntVec_get(&v, (size_t)i) == i, "value correct");
    IntVec_free(&v);
}

TEST(test_get_out_of_bounds) {
    IntVec v;
    IntVec_init(&v);
    IntVec_push(&v, 1);
    ASSERT(IntVec_get(&v, 0) != NULL, "in-bounds returns non-null");
    ASSERT(IntVec_get(&v, 1) == NULL, "out-of-bounds returns NULL");
    ASSERT(IntVec_get(&v, 999) == NULL, "far out-of-bounds returns NULL");
    IntVec_free(&v);
}

TEST(test_pop) {
    IntVec v;
    IntVec_init(&v);
    IntVec_push(&v, 10);
    IntVec_push(&v, 20);
    IntVec_pop(&v);
    ASSERT(IntVec_len(&v) == 1,         "len == 1 after pop");
    ASSERT(*IntVec_back(&v) == 10,      "back is 10");
    IntVec_pop(&v);
    ASSERT(IntVec_is_empty(&v),         "empty after two pops");
    IntVec_pop(&v);                      /* no-op on empty */
    ASSERT(IntVec_is_empty(&v),         "still empty after pop on empty");
    IntVec_free(&v);
}

TEST(test_front_back) {
    IntVec v;
    IntVec_init(&v);
    ASSERT(IntVec_front(&v) == NULL, "front NULL when empty");
    ASSERT(IntVec_back(&v)  == NULL, "back NULL when empty");
    IntVec_push(&v, 1);
    IntVec_push(&v, 2);
    IntVec_push(&v, 3);
    ASSERT(*IntVec_front(&v) == 1, "front == 1");
    ASSERT(*IntVec_back(&v)  == 3, "back == 3");
    IntVec_free(&v);
}

TEST(test_clear_keeps_allocation) {
    IntVec v;
    IntVec_init(&v);
    for (int i = 0; i < 32; i++) IntVec_push(&v, i);
    size_t cap_before = IntVec_cap(&v);
    IntVec_clear(&v);
    ASSERT(IntVec_is_empty(&v),           "empty after clear");
    ASSERT(IntVec_cap(&v) == cap_before,  "capacity unchanged");
    ASSERT(v.data != NULL,                "allocation still live");
    IntVec_free(&v);
}

TEST(test_reserve) {
    IntVec v;
    IntVec_init(&v);
    ASSERT(IntVec_reserve(&v, 100), "reserve succeeds");
    ASSERT(IntVec_cap(&v) >= 100,   "cap >= 100");
    ASSERT(IntVec_len(&v) == 0,     "len still 0");
    /* Reserve smaller than current — no-op */
    size_t cap = IntVec_cap(&v);
    ASSERT(IntVec_reserve(&v, 10),  "reserve smaller succeeds");
    ASSERT(IntVec_cap(&v) == cap,   "cap unchanged for smaller reserve");
    IntVec_free(&v);
}

TEST(test_growth_across_realloc) {
    IntVec v;
    IntVec_init(&v);
    /* Push enough to trigger multiple reallocations */
    for (int i = 0; i < 1000; i++)
        ASSERT(IntVec_push(&v, i * 3), "push");
    ASSERT(IntVec_len(&v) == 1000, "len == 1000");
    for (int i = 0; i < 1000; i++)
        ASSERT(*IntVec_get(&v, (size_t)i) == i * 3, "value survives realloc");
    IntVec_free(&v);
}

TEST(test_insert_middle) {
    IntVec v;
    IntVec_init(&v);
    IntVec_push(&v, 1);
    IntVec_push(&v, 2);
    IntVec_push(&v, 4);
    ASSERT(IntVec_insert(&v, 2, 3), "insert at index 2");
    ASSERT(IntVec_len(&v) == 4,        "len == 4");
    ASSERT(*IntVec_get(&v, 2) == 3,    "inserted value at 2");
    ASSERT(*IntVec_get(&v, 3) == 4,    "shifted value at 3");
    IntVec_free(&v);
}

TEST(test_insert_front) {
    IntVec v;
    IntVec_init(&v);
    IntVec_push(&v, 2);
    IntVec_push(&v, 3);
    ASSERT(IntVec_insert(&v, 0, 1), "insert at front");
    ASSERT(*IntVec_front(&v) == 1,  "front == 1");
    ASSERT(*IntVec_get(&v, 1) == 2, "next == 2");
    IntVec_free(&v);
}

TEST(test_insert_out_of_bounds) {
    IntVec v;
    IntVec_init(&v);
    ASSERT(!IntVec_insert(&v, 1, 99), "insert beyond len fails");
    IntVec_free(&v);
}

TEST(test_remove_middle) {
    IntVec v;
    IntVec_init(&v);
    for (int i = 0; i < 5; i++) IntVec_push(&v, i);
    /* Remove index 2 (value 2), shifting 3,4 left */
    IntVec_remove(&v, 2);
    ASSERT(IntVec_len(&v) == 4,        "len == 4");
    ASSERT(*IntVec_get(&v, 2) == 3,    "value at 2 is now 3");
    ASSERT(*IntVec_get(&v, 3) == 4,    "value at 3 is now 4");
    IntVec_free(&v);
}

TEST(test_remove_out_of_bounds) {
    IntVec v;
    IntVec_init(&v);
    IntVec_push(&v, 1);
    IntVec_remove(&v, 5);             /* no-op, must not crash */
    ASSERT(IntVec_len(&v) == 1, "len unchanged after no-op remove");
    IntVec_free(&v);
}

TEST(test_swap_remove_preserves_len) {
    IntVec v;
    IntVec_init(&v);
    for (int i = 0; i < 5; i++) IntVec_push(&v, i);
    int last = *IntVec_back(&v);      /* == 4 */
    IntVec_swap_remove(&v, 1);        /* replaces index 1 with last */
    ASSERT(IntVec_len(&v) == 4,            "len == 4");
    ASSERT(*IntVec_get(&v, 1) == last,     "index 1 now holds last element");
    IntVec_free(&v);
}

TEST(test_swap_remove_last) {
    IntVec v;
    IntVec_init(&v);
    IntVec_push(&v, 10);
    IntVec_push(&v, 20);
    IntVec_swap_remove(&v, 1);
    ASSERT(IntVec_len(&v) == 1,       "len == 1");
    ASSERT(*IntVec_front(&v) == 10,   "front still 10");
    IntVec_free(&v);
}

TEST(test_free_resets_state) {
    IntVec v;
    IntVec_init(&v);
    for (int i = 0; i < 10; i++) IntVec_push(&v, i);
    IntVec_free(&v);
    ASSERT(v.data == NULL,       "data NULL after free");
    ASSERT(v.len  == 0,          "len 0 after free");
    ASSERT(v.cap  == 0,          "cap 0 after free");
}

TEST(test_struct_elements) {
    PointVec v;
    PointVec_init(&v);
    PointVec_push(&v, ((Point){1, 2}));
    PointVec_push(&v, ((Point){3, 4}));
    Point *p = PointVec_get(&v, 1);
    ASSERT(p->x == 3 && p->y == 4, "struct fields preserved");
    /* Mutate through pointer */
    p->x = 99;
    ASSERT(PointVec_get(&v, 1)->x == 99, "mutation through pointer");
    PointVec_free(&v);
}

TEST(test_multiple_types_independent) {
    IntVec   iv;  IntVec_init(&iv);
    FloatVec fv;  FloatVec_init(&fv);
    ByteVec  bv;  ByteVec_init(&bv);

    IntVec_push(&iv, 1);
    FloatVec_push(&fv, 1.5f);
    ByteVec_push(&bv, 0xFF);

    ASSERT(*IntVec_get(&iv, 0)   == 1,    "IntVec value");
    ASSERT(*FloatVec_get(&fv, 0) == 1.5f, "FloatVec value");
    ASSERT(*ByteVec_get(&bv, 0)  == 0xFF, "ByteVec value");

    IntVec_free(&iv);
    FloatVec_free(&fv);
    ByteVec_free(&bv);
}

/* ---- Runner -------------------------------------------------------------- */

int main(void) {
    int _prev = 0;
    RUN(test_init_is_empty);
    RUN(test_push_and_get);
    RUN(test_get_out_of_bounds);
    RUN(test_pop);
    RUN(test_front_back);
    RUN(test_clear_keeps_allocation);
    RUN(test_reserve);
    RUN(test_growth_across_realloc);
    RUN(test_insert_middle);
    RUN(test_insert_front);
    RUN(test_insert_out_of_bounds);
    RUN(test_remove_middle);
    RUN(test_remove_out_of_bounds);
    RUN(test_swap_remove_preserves_len);
    RUN(test_swap_remove_last);
    RUN(test_free_resets_state);
    RUN(test_struct_elements);
    RUN(test_multiple_types_independent);

    printf("\n%d test(s) failed.\n", g_failed);
    return g_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
