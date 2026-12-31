/*
 * Lab 5.2 — Measure Copy-on-Write (CoW) on fork()!
 *
 * Build:
 *   ../phase-04-usb-gadget-configfs/sysroot/bin/aarch64-musl-gcc \
 *       -static -O2 -Wall -Wextra cow_bench.c -o cow_bench
 *
 * Run on PEAK OS:
 *   python3 put_exec.py cow_bench
 */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PAGE_SIZE  4096UL
#define SIZE       (256UL * 1024 * 1024)       /* 256 MiB */
#define NPAGES     (SIZE / PAGE_SIZE)          /* 65,536 pages */

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static unsigned long read_minflt(void) {
    FILE *f = fopen("/proc/self/stat", "r");
    if (!f) return 0;
    char buf[1024];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    char *after = strrchr(buf, ')');
    if (!after) return 0;
    unsigned long minflt = 0;
    sscanf(after + 2, "%*c %*d %*d %*d %*d %*d %*u %lu", &minflt);
    return minflt;
}

static long read_kb_from(const char *path, const char *key) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[256];
    size_t klen = strlen(key);
    long val = -1;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, key, klen) == 0) {
            sscanf(line + klen, "%ld", &val);
            break;
        }
    }
    fclose(f);
    return val;
}

static void show_mem(const char *label) {
    long rss = read_kb_from("/proc/self/status", "VmRSS:");
    long avail = read_kb_from("/proc/meminfo", "MemAvailable:");
    printf("%-28s VmRSS=%4ld MiB  sys_MemAvail=%5ld MiB\n",
           label, rss / 1024, avail / 1024);
    fflush(stdout);
}

int main(void) {
    show_mem("0. before mmap(256 MiB)");

    unsigned char *p = mmap(NULL, SIZE, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        fprintf(stderr, "mmap failed: %s\n", strerror(errno));
        return 1;
    }

    /* Fault in ALL 65,536 pages right now with 0xAA! */
    double t0 = now_ms();
    memset(p, 0xAA, SIZE);
    double t_fill = now_ms() - t0;
    printf("   memset(256 MiB, 0xAA)     took %.2f ms\n", t_fill);
    show_mem("1. after fill 0xAA");
    fflush(stdout);

    /*
     * TODO 1: Call fork() and time ONLY the fork() syscall!
     * Replace `pid_t pid = -1;` with `pid_t pid = fork();`
     */
    t0 = now_ms();
    pid_t pid = fork(); 
	double t_fork = now_ms() - t0;

    if (pid < 0) {
        fprintf(stderr, "TODO 1 not filled or fork() failed: %s\n", strerror(errno));
        munmap(p, SIZE);
        return 1;
    }

    if (pid == 0) {
        /* ---------- CHILD ---------- */
        printf("\n[child] fork() returned in   %.3f ms!\n", t_fork);
        show_mem("[child] right after fork");

        volatile unsigned char *vp = p;
        (void)vp;

        /* TODO 2: READ 1 byte from each of the NPAGES (65,536) pages! */
        unsigned long f0 = read_minflt();
        t0 = now_ms();
        unsigned long sum = 0;
        for (unsigned long i = 0; i < NPAGES; i++) {
            /* <-- add: sum += vp[i * PAGE_SIZE]; */
			sum += vp[i * PAGE_SIZE];
        }
        double t_read = now_ms() - t0;
        unsigned long df_read = read_minflt() - f0;
        printf("[child] READ  65536 pgs:     %.2f ms  +minflt=%lu  sum=0x%lx\n",
               t_read, df_read, sum);
        show_mem("[child] after READ");

        /* TODO 3: WRITE 0xBB to 1 byte in each of the NPAGES (65,536) pages! */
        f0 = read_minflt();
        t0 = now_ms();
        for (unsigned long i = 0; i < NPAGES; i++) {
			vp[i * PAGE_SIZE] = 0xBB;
        }
        double t_write = now_ms() - t0;
        unsigned long df_write = read_minflt() - f0;
        printf("[child] WRITE 65536 pgs:     %.2f ms  +minflt=%lu\n",
               t_write, df_write);
        show_mem("[child] after WRITE 0xBB");

        printf("[child] sample p[0]=0x%02x p[last]=0x%02x\n",
               vp[0], vp[(NPAGES - 1) * PAGE_SIZE]);
        fflush(stdout);
        _exit(0);
    }

    /* ---------- PARENT ---------- */
    printf("[parent] fork() returned in  %.3f ms (child pid=%d)\n", t_fork, pid);
    int st = 0;
    waitpid(pid, &st, 0);

    volatile unsigned char *vp = p;
    int corrupted = 0;
    for (unsigned long i = 0; i < NPAGES; i++) {
        if (vp[i * PAGE_SIZE] != 0xAA) corrupted++;
    }
    printf("\n[parent] after child exited: p[0]=0x%02x p[last]=0x%02x corrupted=%d\n",
           vp[0], vp[(NPAGES - 1) * PAGE_SIZE], corrupted);
    show_mem("[parent] after child exit");

    munmap(p, SIZE);
    return 0;
}
