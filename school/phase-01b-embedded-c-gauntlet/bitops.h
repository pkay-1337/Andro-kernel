#ifndef SWEET_BITOPS_H
#define SWEET_BITOPS_H

#include <stdint.h>

/* Always use 1ULL (64-bit unsigned!) so shifting >= 31 bits never hits UB! */
#define BIT(k)              (1ULL << (k))
#define SET_BIT(x, k)       ((x) |= BIT(k))
#define CLR_BIT(x, k)       ((x) &= ~BIT(k))
#define TOG_BIT(x, k)       ((x) ^= BIT(k))
#define TEST_BIT(x, k)      (((x) >> (k)) & 1ULL)

/* Mask of `width` consecutive 1-bits, e.g., width=4 -> 0b1111 = 0xF */
#define GEN_MASK(width)     ((1ULL << (width)) - 1ULL)

/* Read/write a multi-bit field inside a register word (clear first, then OR!) */
#define FIELD_GET(val, shift, width) \
    (((uint64_t)(val) >> (shift)) & GEN_MASK(width))

#define FIELD_SET(val, shift, width, newval) \
    (val = ((val) & ~(GEN_MASK(width) << (shift))) | \
           (((uint64_t)(newval) & GEN_MASK(width)) << (shift)))

/* Power-of-2 check: must exclude 0! (8 = 1000 & 0111 == 0 -> true!) */
#define IS_POW2(x)          ((x) != 0 && (((x) & ((x) - 1)) == 0))

/* Page/alignment rounding (a MUST be a power of 2! Cast to uint64_t first!) */
#define ALIGN_DOWN(x, a)    ((uint64_t)(x) & ~((uint64_t)(a) - 1ULL))
#define ALIGN_UP(x, a)      (((uint64_t)(x) + ((uint64_t)(a) - 1ULL)) & \
                             ~((uint64_t)(a) - 1ULL))

static inline uint32_t bswap32_manual(uint32_t v) {
    return ((v & 0x000000FFU) << 24) |
           ((v & 0x0000FF00U) <<  8) |
           ((v & 0x00FF0000U) >>  8) |
           ((v & 0xFF000000U) >> 24);
}

static inline uint64_t bswap64_manual(uint64_t v) {
    return ((uint64_t)bswap32_manual((uint32_t)(v & 0xFFFFFFFFULL)) << 32) |
           (uint64_t)bswap32_manual((uint32_t)(v >> 32));
}

#endif

