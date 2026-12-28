#ifndef IOP_QUEUE_H
#define IOP_QUEUE_H

#define STAILQ_HEAD(name, type)                                 \
struct name {                                                   \
    struct type *stqh_first;                                    \
    struct type **stqh_last;                                    \
}

#define STAILQ_ENTRY(type)                                      \
struct {                                                        \
    struct type *stqe_next;                                     \
}

#define STAILQ_INIT(head) do {                                  \
    (head)->stqh_first = NULL;                                  \
    (head)->stqh_last = &(head)->stqh_first;                    \
} while (0)

#define STAILQ_FIRST(head)      ((head)->stqh_first)
#define STAILQ_NEXT(elm, field) ((elm)->field.stqe_next)

#define STAILQ_INSERT_TAIL(head, elm, field) do {               \
    (elm)->field.stqe_next = NULL;                              \
    *(head)->stqh_last = (elm);                                 \
    (head)->stqh_last = &(elm)->field.stqe_next;                \
} while (0)

#define STAILQ_REMOVE_HEAD(head, elm, field) do {               \
    if (((head)->stqh_first = (elm)->field.stqe_next) == NULL)  \
        (head)->stqh_last = &(head)->stqh_first;                \
} while (0)

#define TAILQ_HEAD(name, type)                                  \
struct name {                                                   \
    struct type *tqh_first;                                     \
    struct type **tqh_last;                                     \
}

#define TAILQ_ENTRY(type)                                       \
struct {                                                        \
    struct type *tqe_next;                                      \
    struct type **tqe_prev;                                     \
}

#define TAILQ_INIT(head) do {                                   \
    (head)->tqh_first = NULL;                                   \
    (head)->tqh_last = &(head)->tqh_first;                      \
} while (0)

#define TAILQ_FIRST(head)       ((head)->tqh_first)
#define TAILQ_NEXT(elm, field)  ((elm)->field.tqe_next)

#define TAILQ_INSERT_TAIL(head, elm, field) do {                \
    (elm)->field.tqe_next = NULL;                               \
    (elm)->field.tqe_prev = (head)->tqh_last;                   \
    *(head)->tqh_last = (elm);                                  \
    (head)->tqh_last = &(elm)->field.tqe_next;                  \
} while (0)

#define TAILQ_REMOVE(head, elm, field) do {                     \
    if (((elm)->field.tqe_next) != NULL)                        \
        (elm)->field.tqe_next->field.tqe_prev =                 \
            (elm)->field.tqe_prev;                              \
    else                                                        \
        (head)->tqh_last = (elm)->field.tqe_prev;               \
    *(elm)->field.tqe_prev = (elm)->field.tqe_next;             \
} while (0)

#endif /* IOP_QUEUE_H */
