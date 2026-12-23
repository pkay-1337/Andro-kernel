typedef long i64;
typedef unsigned long u64;

#define SYS_write       64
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

static void puts_raw(const char *s) {
    u64 n = 0;
    while (s[n]) n++;
    sys3(SYS_write, 1, (i64)s, (i64)n);
}

static void put_u64(u64 v) {
    char buf[24];
    int i = 23;
    buf[i] = '\0';
    if (v == 0) buf[--i] = '0';
    while (v) { buf[--i] = (char)('0' + (v % 10)); v /= 10; }
    puts_raw(&buf[i]);
}

static void put_hex(u64 v) {
    const char *h = "0123456789abcdef";
    char buf[19];
    buf[0] = '0'; buf[1] = 'x';
    for (int i = 0; i < 16; i++) buf[2 + i] = h[(v >> ((15 - i) * 4)) & 0xf];
    buf[18] = '\0';
    puts_raw(buf);
}

void c_entry(u64 *sp) {
    u64 argc = sp[0];
    puts_raw("argc = "); put_u64(argc); puts_raw("\n");

    char **argv = (char **)&sp[1];
    for (u64 i = 0; i < argc; i++) {
        puts_raw("argv["); put_u64(i); puts_raw("] = ");
        puts_raw(argv[i]); puts_raw("\n");
    }

    char **envp = &argv[argc + 1];
    u64 e = 0;
    while (envp[e]) {
        if (e < 5) {
            puts_raw("envp["); put_u64(e); puts_raw("] = ");
            puts_raw(envp[e]); puts_raw("\n");
        }
        e++;
    }
    puts_raw("total envp = "); put_u64(e); puts_raw("\n");

    u64 *auxv = (u64 *)&envp[e + 1];
    puts_raw("--- auxv (key = value) ---\n");
    for (u64 i = 0; auxv[i] != 0; i += 2) {
        puts_raw("  type "); put_u64(auxv[i]);
        puts_raw(" = "); put_hex(auxv[i + 1]); puts_raw("\n");
    }

    sys1(SYS_exit_group, 0);
    __builtin_unreachable();
}

/* Grab the untouched stack pointer into x0 BEFORE any C prologue runs! */
__asm__(
    ".global _start\n"
    "_start:\n"
    "    mov x0, sp\n"
    "    b c_entry\n"
);

