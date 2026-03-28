#pragma once

#include <stdlib.h>
#include <stdbool.h>

/*
 * FDN_LIST_DEFINE(T, Name)
 *
 * Generates an intrusive doubly-linked list for values of type T.
 * The list owns its nodes; each node is heap-allocated and holds one T by value.
 * All functions are static inline — no separate .c file required.
 *
 * Iteration walks nodes directly:
 *
 *   for (NameNode *n = Name_front_node(&list); n; n = n->next)
 *       use(n->value);
 *
 * Example:
 *
 *   FDN_LIST_DEFINE(int, IntList)
 *
 *   IntList list;
 *   IntList_init(&list);
 *   IntList_push_back(&list, 1);
 *   IntList_push_back(&list, 2);
 *   IntList_push_front(&list, 0);
 *   printf("%d\n", *IntList_front(&list));  // 0
 *   IntList_pop_front(&list);
 *   IntList_free(&list);
 */

#define FDN_LIST_DEFINE(T, Name)                                                \
                                                                                \
typedef struct Name##Node {                                                     \
    T                 value;                                                    \
    struct Name##Node *prev;                                                    \
    struct Name##Node *next;                                                    \
} Name##Node;                                                                   \
                                                                                \
typedef struct {                                                                 \
    Name##Node *head;                                                           \
    Name##Node *tail;                                                           \
    size_t      len;                                                            \
} Name;                                                                         \
                                                                                \
static inline void Name##_init(Name *l) {                                       \
    l->head = NULL;                                                             \
    l->tail = NULL;                                                             \
    l->len  = 0;                                                                \
}                                                                               \
                                                                                \
static inline void Name##_free(Name *l) {                                       \
    Name##Node *n = l->head;                                                    \
    while (n) {                                                                 \
        Name##Node *next = n->next;                                             \
        free(n);                                                                \
        n = next;                                                               \
    }                                                                           \
    l->head = NULL;                                                             \
    l->tail = NULL;                                                             \
    l->len  = 0;                                                                \
}                                                                               \
                                                                                \
static inline size_t Name##_len     (const Name *l) { return l->len;      }    \
static inline bool   Name##_is_empty(const Name *l) { return l->len == 0; }    \
                                                                                \
/* Return pointer to the front/back value, or NULL if empty. */                \
static inline T *Name##_front(const Name *l) {                                  \
    return l->head ? &l->head->value : NULL;                                    \
}                                                                               \
static inline T *Name##_back(const Name *l) {                                   \
    return l->tail ? &l->tail->value : NULL;                                    \
}                                                                               \
                                                                                \
/* Return the front/back node, or NULL if empty. Useful for iteration. */      \
static inline Name##Node *Name##_front_node(const Name *l) { return l->head; } \
static inline Name##Node *Name##_back_node (const Name *l) { return l->tail; } \
                                                                                \
/* Prepend a copy of value. Returns the new node, or NULL on OOM. */           \
static inline Name##Node *Name##_push_front(Name *l, T value) {                \
    Name##Node *n = (Name##Node *)malloc(sizeof(Name##Node));                   \
    if (!n) return NULL;                                                        \
    n->value = value;                                                           \
    n->prev  = NULL;                                                            \
    n->next  = l->head;                                                         \
    if (l->head) l->head->prev = n; else l->tail = n;                          \
    l->head  = n;                                                               \
    l->len++;                                                                   \
    return n;                                                                   \
}                                                                               \
                                                                                \
/* Append a copy of value. Returns the new node, or NULL on OOM. */            \
static inline Name##Node *Name##_push_back(Name *l, T value) {                 \
    Name##Node *n = (Name##Node *)malloc(sizeof(Name##Node));                   \
    if (!n) return NULL;                                                        \
    n->value = value;                                                           \
    n->prev  = l->tail;                                                         \
    n->next  = NULL;                                                            \
    if (l->tail) l->tail->next = n; else l->head = n;                          \
    l->tail  = n;                                                               \
    l->len++;                                                                   \
    return n;                                                                   \
}                                                                               \
                                                                                \
/* Remove and free an arbitrary node. The node must belong to this list. */    \
static inline void Name##_remove(Name *l, Name##Node *n) {                     \
    if (n->prev) n->prev->next = n->next; else l->head = n->next;              \
    if (n->next) n->next->prev = n->prev; else l->tail = n->prev;              \
    free(n);                                                                    \
    l->len--;                                                                   \
}                                                                               \
                                                                                \
/* Remove the front node. No-op if empty. */                                   \
static inline void Name##_pop_front(Name *l) {                                  \
    if (l->head) Name##_remove(l, l->head);                                     \
}                                                                               \
                                                                                \
/* Remove the back node. No-op if empty. */                                    \
static inline void Name##_pop_back(Name *l) {                                   \
    if (l->tail) Name##_remove(l, l->tail);                                     \
}
