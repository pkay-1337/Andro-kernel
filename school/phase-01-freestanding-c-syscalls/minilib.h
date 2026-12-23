/*
 * minilib.h — Zero-dependency freestanding ARM64 Linux mini-library
 * Built for SweetOS (sweetin / Snapdragon 732G, Linux 4.14+)
 *
 * Compile with:
 *   clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
 *         -fno-stack-protector -fno-pie -no-pie -static -O2 -Wall -Wextra \
 *         -fuse-ld=lld -Wl,-e,_start foo.c -o foo
 */
#ifndef SWEET_MINILIB_H
#define SWEET_MINILIB_H

/* ---------- 1. Fixed-width types (ARM64 Linux = LP64) ---------- */
typedef signed char        i8;
typedef unsigned char      u8;
typedef short              i16;
typedef unsigned short     u16;
typedef int                i32;
typedef unsigned int       u32;
typedef long               i64;
typedef unsigned long      u64;
typedef unsigned long      usize;
typedef long               isize;

#define NULL ((void *)0)

/* ---------- 2. Verified ARM64 Linux syscall numbers ---------- */
/* Source: /usr/include/asm-generic/unistd.h */
#define SYS_ioctl           29
#define SYS_mknodat         33
#define SYS_mkdirat         34
#define SYS_unlinkat        35
#define SYS_symlinkat       36
#define SYS_umount2         39
#define SYS_mount           40
#define SYS_pivot_root      41
#define SYS_chdir           49
#define SYS_chroot          51
#define SYS_openat          56
#define SYS_close           57
#define SYS_pipe2           59
#define SYS_getdents64      61
#define SYS_lseek           62
#define SYS_read            63
#define SYS_write           64
#define SYS_readlinkat      78
#define SYS_fstatat         79
#define SYS_fstat           80
#define SYS_sync            81
#define SYS_exit            93
#define SYS_exit_group      94
#define SYS_futex           98
#define SYS_nanosleep       101
#define SYS_clock_gettime   113
#define SYS_syslog          116
#define SYS_kill            129
#define SYS_rt_sigaction    134
#define SYS_rt_sigprocmask  135
#define SYS_reboot          142
#define SYS_setsid          157
#define SYS_uname           160
#define SYS_sethostname     161
#define SYS_getpid          172
#define SYS_getppid         173
#define SYS_getuid          174
#define SYS_socket          198
#define SYS_bind            200
#define SYS_listen          201
#define SYS_connect         203
#define SYS_setsockopt      208
#define SYS_munmap          215
#define SYS_clone           220
#define SYS_execve          221
#define SYS_mmap            222
#define SYS_mprotect        226
#define SYS_accept4         242
#define SYS_wait4           260
#define SYS_getrandom       278

/* ---------- 3. Common ARM64 Linux constants ---------- */
#define AT_FDCWD            (-100)
#define AT_REMOVEDIR        0x200

/*
 * WARNING — ARM64 override! (arch/arm64/include/uapi/asm/fcntl.h)
 * On ARM64, O_DIRECTORY is (1 << 14), NOT (1 << 16) like x86-64/generic!
 * Using (1 << 16) on ARM64 accidentally sets O_DIRECT!
 */
#define O_RDONLY            0
#define O_WRONLY            (1 << 0)
#define O_RDWR              (1 << 1)
#define O_CREAT             (1 << 6)
#define O_TRUNC             (1 << 9)
#define O_APPEND            (1 << 10)
#define O_NONBLOCK          (1 << 11)
#define O_DIRECTORY         (1 << 14)   /* ARM64-specific! */
#define O_NOFOLLOW          (1 << 15)   /* ARM64-specific! */
#define O_DIRECT            (1 << 16)   /* ARM64-specific! */
#define O_LARGEFILE         (1 << 17)   /* ARM64-specific! */
#define O_CLOEXEC           (1 << 19)

#define SEEK_SET            0
#define SEEK_CUR            1
#define SEEK_END            2

#define PROT_NONE           0x0
#define PROT_READ           0x1
#define PROT_WRITE          0x2
#define PROT_EXEC           0x4
#define MAP_SHARED          0x01
#define MAP_PRIVATE         0x02
#define MAP_ANONYMOUS       0x20

#define S_IFCHR             0020000
#define S_IFDIR             0040000
#define S_IFBLK             0060000
#define S_IFREG             0100000

#define DT_UNKNOWN          0
#define DT_DIR              4
#define DT_REG              8
#define DT_LNK              10

struct linux_dirent64 {
    u64 d_ino;
    i64 d_off;
    u16 d_reclen;
    u8  d_type;
    char d_name[];
};

struct m_timespec {
    i64 tv_sec;
    i64 tv_nsec;
};

/* ---------- 4. Raw ARM64 svc #0 syscall primitives ---------- */
static inline i64 sys0(i64 nr) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0");
    __asm__ volatile("svc #0" : "=r"(x0) : "r"(x8) : "memory", "cc");
    return x0;
}

static inline i64 sys1(i64 nr, i64 a0) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory", "cc");
    return x0;
}

static inline i64 sys2(i64 nr, i64 a0, i64 a1) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1) : "memory", "cc");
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

static inline i64 sys4(i64 nr, i64 a0, i64 a1, i64 a2, i64 a3) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    register i64 x2 __asm__("x2") = a2;
    register i64 x3 __asm__("x3") = a3;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory", "cc");
    return x0;
}

static inline i64 sys5(i64 nr, i64 a0, i64 a1, i64 a2, i64 a3, i64 a4) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    register i64 x2 __asm__("x2") = a2;
    register i64 x3 __asm__("x3") = a3;
    register i64 x4 __asm__("x4") = a4;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4) : "memory", "cc");
    return x0;
}

static inline i64 sys6(i64 nr, i64 a0, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    register i64 x2 __asm__("x2") = a2;
    register i64 x3 __asm__("x3") = a3;
    register i64 x4 __asm__("x4") = a4;
    register i64 x5 __asm__("x5") = a5;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory", "cc");
    return x0;
}

/* ---------- 5. String & memory helpers (no libc!) ---------- */
static inline usize m_strlen(const char *s) {
    usize n = 0;
    while (s[n]) n++;
    return n;
}

static inline int m_strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (int)(u8)*a - (int)(u8)*b;
}

static inline int m_strncmp(const char *a, const char *b, usize n) {
    for (usize i = 0; i < n; i++) {
        if (a[i] != b[i] || a[i] == '\0')
            return (int)(u8)a[i] - (int)(u8)b[i];
    }
    return 0;
}

static inline void *m_memcpy(void *dst, const void *src, usize n) {
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    for (usize i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

static inline void *m_memset(void *dst, int val, usize n) {
    u8 *d = (u8 *)dst;
    for (usize i = 0; i < n; i++) d[i] = (u8)val;
    return dst;
}

static inline void *m_memmove(void *dst, const void *src, usize n) {
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    if (d < s) {
        for (usize i = 0; i < n; i++) d[i] = s[i];
    } else if (d > s) {
        for (usize i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

static inline int m_memcmp(const void *a, const void *b, usize n) {
    const u8 *p = (const u8 *)a;
    const u8 *q = (const u8 *)b;
    for (usize i = 0; i < n; i++) {
        if (p[i] != q[i]) return (int)p[i] - (int)q[i];
    }
    return 0;
}

/* ---------- 6. Friendly syscall wrappers ---------- */
static inline i64 m_openat(int dirfd, const char *path, int flags, u32 mode) {
    return sys4(SYS_openat, dirfd, (i64)path, flags, mode);
}
static inline i64 m_close(int fd)                       { return sys1(SYS_close, fd); }
static inline i64 m_read(int fd, void *buf, usize n)    { return sys3(SYS_read, fd, (i64)buf, (i64)n); }
static inline i64 m_write(int fd, const void *buf, usize n) { return sys3(SYS_write, fd, (i64)buf, (i64)n); }
static inline i64 m_lseek(int fd, i64 off, int whence)  { return sys3(SYS_lseek, fd, off, whence); }
static inline i64 m_fstat(int fd, void *st)             { return sys2(SYS_fstat, fd, (i64)st); }
static inline i64 m_getdents64(int fd, void *buf, usize n) { return sys3(SYS_getdents64, fd, (i64)buf, (i64)n); }
static inline void *m_mmap(void *addr, usize len, int prot, int flags, int fd, i64 off) {
    return (void *)sys6(SYS_mmap, (i64)addr, (i64)len, prot, flags, fd, off);
}
static inline i64 m_munmap(void *addr, usize len)       { return sys2(SYS_munmap, (i64)addr, (i64)len); }
static inline i64 m_mkdirat(int dirfd, const char *p, u32 m) { return sys3(SYS_mkdirat, dirfd, (i64)p, m); }
static inline i64 m_mknodat(int dirfd, const char *p, u32 m, u64 dev) { return sys4(SYS_mknodat, dirfd, (i64)p, m, (i64)dev); }
static inline i64 m_mount(const char *src, const char *tgt, const char *fstype, u64 flags, const void *data) {
    return sys5(SYS_mount, (i64)src, (i64)tgt, (i64)fstype, (i64)flags, (i64)data);
}
static inline i64 m_umount2(const char *tgt, int flags) { return sys2(SYS_umount2, (i64)tgt, flags); }
static inline i64 m_symlinkat(const char *oldp, int dirfd, const char *newp) { return sys3(SYS_symlinkat, (i64)oldp, dirfd, (i64)newp); }
static inline i64 m_unlinkat(int dirfd, const char *p, int flags) { return sys3(SYS_unlinkat, dirfd, (i64)p, flags); }
static inline i64 m_clone(u64 flags, void *stack, void *ptid, void *tls, void *ctid) {
    return sys5(SYS_clone, (i64)flags, (i64)stack, (i64)ptid, (i64)tls, (i64)ctid);
}
static inline i64 m_execve(const char *path, char *const argv[], char *const envp[]) {
    return sys3(SYS_execve, (i64)path, (i64)argv, (i64)envp);
}
static inline i64 m_wait4(int pid, int *status, int opts, void *rusage) {
    return sys4(SYS_wait4, pid, (i64)status, opts, (i64)rusage);
}
static inline i64 m_kill(int pid, int sig)              { return sys2(SYS_kill, pid, sig); }
static inline i64 m_nanosleep(const struct m_timespec *req, struct m_timespec *rem) {
    return sys2(SYS_nanosleep, (i64)req, (i64)rem);
}
static inline i64 m_ioctl(int fd, u64 req, u64 arg)     { return sys3(SYS_ioctl, fd, (i64)req, (i64)arg); }
static inline i64 m_reboot(u32 m1, u32 m2, u32 cmd, void *arg) {
    return sys4(SYS_reboot, m1, m2, cmd, (i64)arg);
}
static inline void __attribute__((noreturn)) m_exit(int code) {
    sys1(SYS_exit_group, code);
    __builtin_unreachable();
}

/* ---------- 7. Number formatting, parsing & minimal m_printf ---------- */
static inline usize m_utoa(u64 v, char *buf) {
    char tmp[24];
    usize n = 0;
    if (v == 0) { buf[0] = '0'; buf[1] = '\0'; return 1; }
    while (v) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    for (usize i = 0; i < n; i++) buf[i] = tmp[n - 1 - i];
    buf[n] = '\0';
    return n;
}

static inline usize m_itoa(i64 v, char *buf) {
    if (v < 0) {
        buf[0] = '-';
        /* Cast via u64 so INT64_MIN doesn't overflow signed negation! */
        return 1 + m_utoa((u64)(-(v + 1)) + 1ULL, buf + 1);
    }
    return m_utoa((u64)v, buf);
}

static inline usize m_hex(u64 v, char *buf, int pad16) {
    static const char h[] = "0123456789abcdef";
    char tmp[16];
    int n = 0;
    if (pad16) {
        for (int i = 0; i < 16; i++) buf[i] = h[(v >> ((15 - i) * 4)) & 0xf];
        buf[16] = '\0';
        return 16;
    }
    if (v == 0) { buf[0] = '0'; buf[1] = '\0'; return 1; }
    while (v) { tmp[n++] = h[v & 0xf]; v >>= 4; }
    for (int i = 0; i < n; i++) buf[i] = tmp[n - 1 - i];
    buf[n] = '\0';
    return (usize)n;
}

static inline u64 m_atou64(const char *s) {
    u64 v = 0;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (u64)(*s - '0'); s++; }
    return v;
}

static inline u64 m_parse_hex(const char *s) {
    u64 v = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
    for (; *s; s++) {
        u8 c = (u8)*s;
        if (c >= '0' && c <= '9')      v = (v << 4) | (u64)(c - '0');
        else if (c >= 'a' && c <= 'f') v = (v << 4) | (u64)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v = (v << 4) | (u64)(c - 'A' + 10);
        else break;
    }
    return v;
}

static inline void m_puts_fd(int fd, const char *s) {
    m_write(fd, s, m_strlen(s));
}

/* Supports: %s, %c, %d, %u, %x, %ld, %lu, %lx, %p, %% */
static inline void m_printf(int fd, const char *fmt, ...) {
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    char num[32];

    for (const char *p = fmt; *p; p++) {
        if (*p != '%') {
            const char *start = p;
            while (*p && *p != '%') p++;
            m_write(fd, start, (usize)(p - start));
            if (!*p) break;
        }
        p++;
        if (!*p) break;
        if (*p == '%') {
            m_write(fd, "%", 1);
        } else if (*p == 'c') {
            char c = (char)__builtin_va_arg(ap, int);
            m_write(fd, &c, 1);
        } else if (*p == 's') {
            const char *s = __builtin_va_arg(ap, const char *);
            m_puts_fd(fd, s ? s : "(null)");
        } else if (*p == 'd') {
            usize n = m_itoa((i64)__builtin_va_arg(ap, int), num);
            m_write(fd, num, n);
        } else if (*p == 'u') {
            usize n = m_utoa((u64)__builtin_va_arg(ap, unsigned int), num);
            m_write(fd, num, n);
        } else if (*p == 'x') {
            usize n = m_hex((u64)__builtin_va_arg(ap, unsigned int), num, 0);
            m_write(fd, num, n);
        } else if (*p == 'p') {
            u64 ptr = (u64)__builtin_va_arg(ap, void *);
            m_write(fd, "0x", 2);
            usize n = m_hex(ptr, num, 1);
            m_write(fd, num, n);
        } else if (*p == 'l') {
            p++;
            if (*p == 'd') {
                usize n = m_itoa(__builtin_va_arg(ap, i64), num);
                m_write(fd, num, n);
            } else if (*p == 'u') {
                usize n = m_utoa(__builtin_va_arg(ap, u64), num);
                m_write(fd, num, n);
            } else if (*p == 'x') {
                usize n = m_hex(__builtin_va_arg(ap, u64), num, 0);
                m_write(fd, num, n);
            }
        }
    }
    __builtin_va_end(ap);
}

/* ---------- 8. Clean _start entry stub handing (argc, argv, envp) to main() ---------- */
/* Usage: put `MINILIB_START(app_main)` at bottom of your .c file, where:
 *        int app_main(int argc, char **argv, char **envp) { ... }
 */
#define MINILIB_START(fn)                                    \
    void _minilib_c_start(u64 *sp) {                         \
        int argc = (int)sp[0];                               \
        char **argv = (char **)&sp[1];                       \
        char **envp = &argv[argc + 1];                       \
        m_exit(fn(argc, argv, envp));                        \
    }                                                        \
    __asm__(                                                 \
        ".global _start\n"                                   \
        "_start:\n"                                          \
        "    mov x0, sp\n"                                   \
        "    b _minilib_c_start\n"                           \
    );

#endif /* SWEET_MINILIB_H */
