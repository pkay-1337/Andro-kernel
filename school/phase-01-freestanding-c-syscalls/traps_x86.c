#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define OFFSETOF(T, field) ((size_t)&(((T *)0)->field))

struct padded {
    char a;   /* 1 byte */
    long b;   /* 8 bytes — wants 8-byte alignment! */
    char c;   /* 1 byte */
};

struct __attribute__((packed)) packed_s {
    char a;
    long b;
    char c;
};

int main(void) {
    char c = (char)-1;
    printf("sizeof(int)=%lu sizeof(long)=%lu sizeof(void*)=%lu\n",
           (uint64_t)sizeof(int), (uint64_t)sizeof(long), (uint64_t)sizeof(void *));
    printf("(int)(char)-1 = %d  (is c < 0? %s)\n", (int)c, (c < 0) ? "YES" : "NO");

    printf("padded: sizeof=%lu  off(a)=%lu off(b)=%lu off(c)=%lu\n",
           (uint64_t)sizeof(struct padded),
           (uint64_t)OFFSETOF(struct padded, a),
           (uint64_t)OFFSETOF(struct padded, b),
           (uint64_t)OFFSETOF(struct padded, c));

    printf("packed: sizeof=%lu  off(a)=%lu off(b)=%lu off(c)=%lu\n",
           (uint64_t)sizeof(struct packed_s),
           (uint64_t)OFFSETOF(struct packed_s, a),
           (uint64_t)OFFSETOF(struct packed_s, b),
           (uint64_t)OFFSETOF(struct packed_s, c));

    /* Unaligned 64-bit load test (address offset +1 — NOT divisible by 8!) */
    uint8_t raw[16] = {0, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    uint64_t copied = 0;
    memcpy(&copied, raw + 1, 8);
    volatile uint64_t *unaligned = (volatile uint64_t *)(raw + 1);
    printf("memcpy unaligned    = 0x%lx\n", copied);
    printf("direct unaligned    = 0x%lx\n", *unaligned);

    return 0;
}
