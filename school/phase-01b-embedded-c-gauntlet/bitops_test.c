#include <stdio.h>
#include <stdint.h>
#include "bitops.h"

/* Compare C bitfield struct against explicit shifts/masks (layout is impl-defined!) */
struct demo_bf {
    uint32_t low  : 4;
    uint32_t mid  : 8;
    uint32_t rest : 20;
};

int main(void) {
    uint64_t reg = 0x12345678ULL;
    printf("start   = 0x%08llx\n", (unsigned long long)reg);
    SET_BIT(reg, 0);
    printf("SET(0)  = 0x%08llx\n", (unsigned long long)reg);
    TOG_BIT(reg, 4);
    printf("TOG(4)  = 0x%08llx\n", (unsigned long long)reg);
    CLR_BIT(reg, 3);
    printf("CLR(3)  = 0x%08llx  TEST(4)=%llu\n",
           (unsigned long long)reg, (unsigned long long)TEST_BIT(reg, 4));

    printf("FIELD_GET(0xdeadbeef, 16, 8) = 0x%llx\n",
           (unsigned long long)FIELD_GET(0xdeadbeefULL, 16, 8));
    FIELD_SET(reg, 8, 8, 0xAB);
    printf("FIELD_SET(reg, 8, 8, 0xAB)   = 0x%08llx\n", (unsigned long long)reg);

    printf("IS_POW2: 0=%d  1=%d  6=%d  4096=%d\n",
           IS_POW2(0), IS_POW2(1), IS_POW2(6), IS_POW2(4096));

    /* THE CLASSIC 64-BIT MASK TRUNCATION BUG! */
    uint64_t addr = 0x123456789abcULL;
    uint64_t bad  = addr & ~(4096u - 1u);       /* 32-bit mask wipes top 32 bits! */
    uint64_t good = ALIGN_DOWN(addr, 4096);     /* 64-bit ULL mask preserves them! */
    printf("addr      = 0x%016llx\n", (unsigned long long)addr);
    printf("BAD  mask = 0x%016llx\n", (unsigned long long)bad);
    printf("GOOD mask = 0x%016llx\n", (unsigned long long)good);
    printf("ALIGN_UP  = 0x%016llx\n", (unsigned long long)ALIGN_UP(addr, 4096));

    /* Endianness byte-swap vs Clang builtin */
    uint32_t x32 = 0xdeadbeefU;
    uint64_t x64 = 0x123456789abcdef0ULL;
    printf("bswap32: manual=0x%08x  builtin=0x%08x\n",
           bswap32_manual(x32), __builtin_bswap32(x32));
    printf("bswap64: manual=0x%016llx  builtin=0x%016llx\n",
           (unsigned long long)bswap64_manual(x64),
           (unsigned long long)__builtin_bswap64(x64));

    /* C bitfield check (unsafe across compilers / big-endian CPUs!) */
    struct demo_bf bf = { .low = 0xA, .mid = 0x55, .rest = 0x12345 };
    uint32_t raw;
    __builtin_memcpy(&raw, &bf, sizeof(raw));
    printf("bitfield sizeof=%zu  raw=0x%08x  (compare to shifts!)\n", sizeof(bf), raw);
    return 0;
}

