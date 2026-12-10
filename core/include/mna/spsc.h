#ifndef MNA_SPSC_H
#define MNA_SPSC_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Lock-free Single-Producer Single-Consumer ring buffer for fixed-size items.
 * Capacity must be a power of two. Safe for UI <-> Audio communication. */
typedef struct {
    uint8_t       *buffer;
    uint32_t       elem_size;
    uint32_t       mask;
    atomic_uint    head; /* written by producer */
    atomic_uint    tail; /* written by consumer */
} mna_spsc_t;

static inline bool mna_spsc_init(mna_spsc_t *q, void *storage,
                                 uint32_t elem_size, uint32_t capacity_pow2)
{
    if (!q || !storage || elem_size == 0u || capacity_pow2 < 2u) {
        return false;
    }
    if ((capacity_pow2 & (capacity_pow2 - 1u)) != 0u) {
        return false;
    }
    q->buffer = (uint8_t *)storage;
    q->elem_size = elem_size;
    q->mask = capacity_pow2 - 1u;
    atomic_init(&q->head, 0u);
    atomic_init(&q->tail, 0u);
    return true;
}

static inline bool mna_spsc_push(mna_spsc_t *q, const void *elem)
{
    uint32_t head = atomic_load_explicit(&q->head, memory_order_relaxed);
    uint32_t tail = atomic_load_explicit(&q->tail, memory_order_acquire);
    if (((head - tail) & q->mask) == q->mask) {
        return false; /* full (capacity - 1 usable slots) */
    }
    uint32_t idx = head & q->mask;
    const uint8_t *src = (const uint8_t *)elem;
    uint8_t *dst = q->buffer + (size_t)idx * q->elem_size;
    for (uint32_t i = 0; i < q->elem_size; ++i) {
        dst[i] = src[i];
    }
    atomic_store_explicit(&q->head, head + 1u, memory_order_release);
    return true;
}

static inline bool mna_spsc_pop(mna_spsc_t *q, void *out_elem)
{
    uint32_t tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    uint32_t head = atomic_load_explicit(&q->head, memory_order_acquire);
    if (head == tail) {
        return false; /* empty */
    }
    uint32_t idx = tail & q->mask;
    const uint8_t *src = q->buffer + (size_t)idx * q->elem_size;
    uint8_t *dst = (uint8_t *)out_elem;
    for (uint32_t i = 0; i < q->elem_size; ++i) {
        dst[i] = src[i];
    }
    atomic_store_explicit(&q->tail, tail + 1u, memory_order_release);
    return true;
}

static inline uint32_t mna_spsc_count(const mna_spsc_t *q)
{
    uint32_t head = atomic_load_explicit(&q->head, memory_order_acquire);
    uint32_t tail = atomic_load_explicit(&q->tail, memory_order_acquire);
    return head - tail;
}

#ifdef __cplusplus
}
#endif

#endif /* MNA_SPSC_H */
