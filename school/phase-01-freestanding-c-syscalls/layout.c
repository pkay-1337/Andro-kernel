#include "minilib.h"

extern char __bss_start[], __bss_end[];

static const int ro_val = 99;          /* .rodata (r--) */
static int data_val = 7;               /* .data   (rw-) */
static int bss_val = 0;                /* .bss    (rw-, 0 bytes in file!) */
static u8 big_bss[65536];              /* 64 KiB of zeros in .bss! */

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;
    int stack_val = 123;

    m_printf(1, ".text   app_main   = %p\n", (void *)app_main);
    m_printf(1, ".rodata ro_val     = %p (%d)\n", (void *)&ro_val, ro_val);
    m_printf(1, ".data   data_val   = %p (%d)\n", (void *)&data_val, data_val);
    m_printf(1, ".bss    bss_val    = %p (%d)\n", (void *)&bss_val, bss_val);
    m_printf(1, ".bss    span       = %p .. %p (%lu bytes)\n",
             __bss_start, __bss_end, (u64)(__bss_end - __bss_start));
    m_printf(1, "stack   stack_val  = %p\n\n", (void *)&stack_val);

    /* Print our OWN live memory map straight from the kernel! */
    i64 fd = m_openat(AT_FDCWD, "/proc/self/maps", O_RDONLY, 0);
    char buf[4096];
    isize n;
    while (fd >= 0 && (n = m_read((int)fd, buf, sizeof(buf))) > 0)
        m_write(1, buf, (usize)n);
    if (fd >= 0) m_close((int)fd);
    volatile int *p = (volatile int *)&ro_val;
    *p = 42;
    m_printf(1, "after write: ro_val = %d\n", ro_val);

    (void)big_bss;
    return 0;
}

MINILIB_START(app_main)

