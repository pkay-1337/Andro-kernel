typedef long i64;
typedef unsigned long u64;

#define SYS_write       9999
#define SYS_exit_group  94

static inline i64 sys1(i64 nr, i64 a0) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory", "cc");
    return x0;
}

static inline i64 sys3(i64 nr, i64 a0, i64 a1, i64 a2) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    register i64 x2 __asm__("x2") = a2;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory", "cc");
    return x0;
}

static u64 cstr_len(const char *s) {
    u64 n = 0;
    while (s[n]) n++;
    return n;
}

void _start(void) {
    const char msg[] = "Hello from bare EL0 on Snapdragon 732G!\n";
    i64 r = sys3(SYS_write, 1, (i64)msg, (i64)cstr_len(msg));
    sys1(SYS_exit_group, r);
    __builtin_unreachable();
}

