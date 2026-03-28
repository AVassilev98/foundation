#include <foundation/list.h>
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

FDN_LIST_DEFINE(int, IntList)

/* ---- Tests --------------------------------------------------------------- */

TEST(test_init_is_empty) {
    IntList l;
    IntList_init(&l);
    ASSERT(IntList_is_empty(&l), "new list is empty");
    ASSERT(IntList_len(&l) == 0, "len == 0");
    ASSERT(IntList_front(&l) == NULL, "front == NULL");
    ASSERT(IntList_back(&l)  == NULL, "back == NULL");
    IntList_free(&l);
}

TEST(test_push_back_order) {
    IntList l;
    IntList_init(&l);
    IntList_push_back(&l, 1);
    IntList_push_back(&l, 2);
    IntList_push_back(&l, 3);
    ASSERT(IntList_len(&l) == 3,    "len == 3");
    ASSERT(*IntList_front(&l) == 1, "front == 1");
    ASSERT(*IntList_back(&l)  == 3, "back == 3");
    IntList_free(&l);
}

TEST(test_push_front_order) {
    IntList l;
    IntList_init(&l);
    IntList_push_front(&l, 1);
    IntList_push_front(&l, 2);
    IntList_push_front(&l, 3);
    ASSERT(IntList_len(&l) == 3,    "len == 3");
    ASSERT(*IntList_front(&l) == 3, "front == 3");
    ASSERT(*IntList_back(&l)  == 1, "back == 1");
    IntList_free(&l);
}

TEST(test_pop_front) {
    IntList l;
    IntList_init(&l);
    IntList_push_back(&l, 10);
    IntList_push_back(&l, 20);
    IntList_pop_front(&l);
    ASSERT(IntList_len(&l) == 1,     "len == 1 after pop_front");
    ASSERT(*IntList_front(&l) == 20, "front == 20");
    IntList_pop_front(&l);
    ASSERT(IntList_is_empty(&l),      "empty after two pops");
    ASSERT(IntList_front(&l) == NULL, "front NULL when empty");
    ASSERT(IntList_back(&l)  == NULL, "back NULL when empty");
    IntList_free(&l);
}

TEST(test_pop_back) {
    IntList l;
    IntList_init(&l);
    IntList_push_back(&l, 10);
    IntList_push_back(&l, 20);
    IntList_pop_back(&l);
    ASSERT(IntList_len(&l) == 1,     "len == 1 after pop_back");
    ASSERT(*IntList_back(&l) == 10,  "back == 10");
    IntList_free(&l);
}

TEST(test_pop_front_empty_noop) {
    IntList l;
    IntList_init(&l);
    IntList_pop_front(&l);  /* must not crash */
    ASSERT(IntList_is_empty(&l), "still empty");
    IntList_free(&l);
}

TEST(test_remove_middle) {
    IntList l;
    IntList_init(&l);
    IntList_push_back(&l, 1);
    IntListNode *mid = IntList_push_back(&l, 2);
    IntList_push_back(&l, 3);
    IntList_remove(&l, mid);
    ASSERT(IntList_len(&l) == 2,    "len == 2 after remove");
    ASSERT(*IntList_front(&l) == 1, "front == 1");
    ASSERT(*IntList_back(&l)  == 3, "back == 3");
    IntList_free(&l);
}

TEST(test_remove_head) {
    IntList l;
    IntList_init(&l);
    IntListNode *head = IntList_push_back(&l, 1);
    IntList_push_back(&l, 2);
    IntList_remove(&l, head);
    ASSERT(IntList_len(&l) == 1,    "len == 1");
    ASSERT(*IntList_front(&l) == 2, "front == 2");
    IntList_free(&l);
}

TEST(test_remove_tail) {
    IntList l;
    IntList_init(&l);
    IntList_push_back(&l, 1);
    IntListNode *tail = IntList_push_back(&l, 2);
    IntList_remove(&l, tail);
    ASSERT(IntList_len(&l) == 1,   "len == 1");
    ASSERT(*IntList_back(&l) == 1, "back == 1");
    IntList_free(&l);
}

TEST(test_remove_only_node) {
    IntList l;
    IntList_init(&l);
    IntListNode *n = IntList_push_back(&l, 42);
    IntList_remove(&l, n);
    ASSERT(IntList_is_empty(&l),      "empty after removing only node");
    ASSERT(IntList_front(&l) == NULL, "head is NULL");
    ASSERT(IntList_back(&l)  == NULL, "tail is NULL");
    IntList_free(&l);
}

TEST(test_iteration) {
    IntList l;
    IntList_init(&l);
    for (int i = 0; i < 5; i++) IntList_push_back(&l, i);
    int expected = 0;
    for (IntListNode *n = IntList_front_node(&l); n; n = n->next)
        ASSERT(n->value == expected++, "forward iteration in order");
    ASSERT(expected == 5, "iterated all 5 nodes");
    IntList_free(&l);
}

TEST(test_reverse_iteration) {
    IntList l;
    IntList_init(&l);
    for (int i = 0; i < 5; i++) IntList_push_back(&l, i);
    int expected = 4;
    for (IntListNode *n = IntList_back_node(&l); n; n = n->prev)
        ASSERT(n->value == expected--, "reverse iteration in order");
    IntList_free(&l);
}

TEST(test_free_resets_state) {
    IntList l;
    IntList_init(&l);
    IntList_push_back(&l, 1);
    IntList_push_back(&l, 2);
    IntList_free(&l);
    ASSERT(l.head == NULL, "head NULL after free");
    ASSERT(l.tail == NULL, "tail NULL after free");
    ASSERT(l.len  == 0,    "len 0 after free");
}

/* ---- Runner -------------------------------------------------------------- */

int main(void) {
    int _prev = 0;
    RUN(test_init_is_empty);
    RUN(test_push_back_order);
    RUN(test_push_front_order);
    RUN(test_pop_front);
    RUN(test_pop_back);
    RUN(test_pop_front_empty_noop);
    RUN(test_remove_middle);
    RUN(test_remove_head);
    RUN(test_remove_tail);
    RUN(test_remove_only_node);
    RUN(test_iteration);
    RUN(test_reverse_iteration);
    RUN(test_free_resets_state);

    printf("\n%d test(s) failed.\n", g_failed);
    return g_failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
