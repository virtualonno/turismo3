#ifndef CORE_SYSTEM_QUEUE_H
#define CORE_SYSTEM_QUEUE_H

/* Tail queues from the BSD <sys/queue.h>. `tqe_prev` addresses the pointer that
   refers to the element, so removal needs no special case for the first one. */
#define TAILQ_HEAD(name, type) \
    struct name {              \
        type *tqh_first;       \
        type **tqh_last;       \
    }

#define TAILQ_ENTRY(type) \
    struct {              \
        type *tqe_next;   \
        type **tqe_prev;  \
    }

#define TAILQ_LAST(head, headname) (*(((struct headname *)((head)->tqh_last))->tqh_last))
#define TAILQ_INIT(head)                         \
    do {                                         \
        (head)->tqh_first = 0;                   \
        (head)->tqh_last = &(head)->tqh_first;   \
    } while (0)

#define TAILQ_INSERT_HEAD(head, elm, field)                                    \
    do {                                                                       \
        if (((elm)->field.tqe_next = (head)->tqh_first) != 0)                  \
            (head)->tqh_first->field.tqe_prev = &(elm)->field.tqe_next;        \
        else                                                                   \
            (head)->tqh_last = &(elm)->field.tqe_next;                         \
        (head)->tqh_first = (elm);                                             \
        (elm)->field.tqe_prev = &(head)->tqh_first;                            \
    } while (0)

#define TAILQ_INSERT_TAIL(head, elm, field)              \
    do {                                                 \
        (elm)->field.tqe_next = 0;                       \
        (elm)->field.tqe_prev = (head)->tqh_last;        \
        *(head)->tqh_last = (elm);                       \
        (head)->tqh_last = &(elm)->field.tqe_next;       \
    } while (0)

#define TAILQ_INSERT_BEFORE(listelm, elm, field)               \
    do {                                                       \
        (elm)->field.tqe_prev = (listelm)->field.tqe_prev;     \
        (elm)->field.tqe_next = (listelm);                     \
        *(listelm)->field.tqe_prev = (elm);                    \
        (listelm)->field.tqe_prev = &(elm)->field.tqe_next;    \
    } while (0)

#define TAILQ_REMOVE(head, elm, field)                                          \
    do {                                                                        \
        if (((elm)->field.tqe_next) != 0)                                       \
            (elm)->field.tqe_next->field.tqe_prev = (elm)->field.tqe_prev;      \
        else                                                                    \
            (head)->tqh_last = (elm)->field.tqe_prev;                           \
        *(elm)->field.tqe_prev = (elm)->field.tqe_next;                         \
    } while (0)

/* Singly linked tail queues: insert at the tail, remove from the head. */
#define STAILQ_HEAD(name, type) \
    struct name {               \
        type *stqh_first;       \
        type **stqh_last;       \
    }

#define STAILQ_INIT(head)                         \
    do {                                          \
        (head)->stqh_first = 0;                   \
        (head)->stqh_last = &(head)->stqh_first;  \
    } while (0)

#define STAILQ_INSERT_TAIL(head, elm, field)      \
    do {                                          \
        (elm)->field = 0;                         \
        *(head)->stqh_last = (elm);               \
        (head)->stqh_last = &(elm)->field;        \
    } while (0)

#define STAILQ_REMOVE_HEAD(head, elm, field)                  \
    do {                                                      \
        if (((head)->stqh_first = (elm)->field) == 0)         \
            (head)->stqh_last = &(head)->stqh_first;          \
    } while (0)

#endif
