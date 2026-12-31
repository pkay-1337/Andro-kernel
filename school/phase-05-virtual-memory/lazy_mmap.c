/*
 * Lab 5.1 — Demand Paging, MADV_DONTNEED, Overcommit & the OOM Killer!
 *
 * Build (static ARM64 musl, runs on LineageOS OR PEAK OS!):
 *   ../phase-04-usb-gadget-configfs/sysroot/bin/aarch64-musl-gcc \
 *       -static -O2 -Wall -Wextra lazy_mmap.c -o lazy_mmap
 *
 * Run:
 *   ./lazy_mmap            (demand paging + MADV_DONTNEED + 200 GiB mmap probe)
 *   ./lazy_mmap --oom      (ALSO touch pages until the OOM killer shoots us!)
 */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define PAGE_SIZE      4096UL
#define BIG_SIZE       (512UL * 1024 * 1024)   /* 512 MiB */
#define TOUCH_PAGES    25600UL                 /* 25,600 * 4 KiB = 100 MiB */
#define DROP_SIZE      (50UL * 1024 * 1024)    /* 50 MiB */
#define CRAZY_SIZE     (200UL * 1024 * 1024 * 1024) /* 200 GiB! */

static long read_status_kb(const char *key) {
    FILE *f = fopen("/proc/self/status", "r");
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

static void read_faults(unsigned long *minflt, unsigned long *majflt) {
    *minflt = 0;
    *majflt = 0;
    FILE *f = fopen("/proc/self/stat", "r");
    if (!f) return;
    char buf[1024];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    /* Program name (comm) in parens can contain spaces: jump past the LAST ')'! */
    char *after = strrchr(buf, ')');
    if (!after) return;
    /* Fields after ')': state ppid pgrp session tty_nr tpgid flags minflt cminflt majflt */
    sscanf(after + 2, "%*c %*d %*d %*d %*d %*d %*u %lu %*u %lu", minflt, majflt);
}

static int read_int_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    int v = -1;
    if (fscanf(f, "%d", &v) != 1) v = -1;
    fclose(f);
    return v;
}

static void show(const char *label, unsigned long base_minflt) {
    long vmsize = read_status_kb("VmSize:");
    long vmrss  = read_status_kb("VmRSS:");
    unsigned long minflt = 0, majflt = 0;
    read_faults(&minflt, &majflt);
    printf("%-24s VmSize=%7ld MiB  VmRSS=%6ld MiB  +minflt=%6lu  majflt=%lu\n",
           label, vmsize / 1024, vmrss / 1024,
           minflt - base_minflt, majflt);
    fflush(stdout);
}

int main(int argc, char **argv) {
    int do_oom = (argc > 1 && strcmp(argv[1], "--oom") == 0);
    unsigned long base_minflt = 0, base_majflt = 0;
    read_faults(&base_minflt, &base_majflt);

    printf("overcommit_memory=%d  overcommit_ratio=%d%%\n\n",
           read_int_file("/proc/sys/vm/overcommit_memory"),
           read_int_file("/proc/sys/vm/overcommit_ratio"));
    show("0. baseline", base_minflt);

    /*
     * TODO 1: Reserve BIG_SIZE (512 MiB) of private anonymous RW memory!
     * Signature: void *mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off);
     * Use: addr=NULL, len=BIG_SIZE, prot=PROT_READ|PROT_WRITE,
     *      flags=MAP_PRIVATE|MAP_ANONYMOUS, fd=-1, off=0
     */
	unsigned char *p = mmap(NULL, BIG_SIZE, PROT_READ|PROT_WRITE, MAP_ANONYMOUS|MAP_PRIVATE, -1, 0); 
    if (p == MAP_FAILED) {
        fprintf(stderr, "TODO 1 not filled or mmap(512 MiB) failed: %s\n", strerror(errno));
        return 1;
    }
    show("1. after mmap(512 MiB)", base_minflt);

    /*
     * TODO 2: Touch 1 byte in each of the first TOUCH_PAGES (25,600) 4 KiB pages!
     * Notice `volatile` stops -O2 from deleting writes we never read back.
     * Print progress every 5,000 pages (i == 4999, 9999, ...).
     */
    volatile unsigned char *vp = p;
    (void)vp;
    for (unsigned long i = 0; i < TOUCH_PAGES; i++) {
        /* <-- write: vp[i * PAGE_SIZE] = 1; */
		vp[i*PAGE_SIZE] = 1;
        if ((i + 1) % 5000 == 0) {
            char tag[32];
            snprintf(tag, sizeof(tag), "2. touched %lu pages", i + 1);
            show(tag, base_minflt);
        }
    }
    show("2b. touched 100 MiB", base_minflt);

    /*
     * TODO 3: Tell the kernel to drop the first DROP_SIZE (50 MiB) of physical frames!
     * Call: madvise(p, DROP_SIZE, MADV_DONTNEED)
     */
    /* <-- add madvise(...) check here */
	madvise(p, 50*1024*1024, MADV_DONTNEED);
    show("3. after MADV_DONTNEED", base_minflt);

    /* Re-touch just the first 100 pages to see them fault right back in! */
    for (unsigned long i = 0; i < 100; i++) vp[i * PAGE_SIZE] = 2;
    show("3b. retouched 100 pgs", base_minflt);

    /* Now try the crazy 200 GiB reservation on a ~5.3 GiB phone! */
    printf("\n--- Overcommit probe: requesting 200 GiB on a ~5.3 GiB phone ---\n");
    void *huge = mmap(NULL, CRAZY_SIZE, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (huge == MAP_FAILED) {
        printf("mmap(200 GiB)           FAILED: errno=%d (%s)\n", errno, strerror(errno));
    } else {
        printf("mmap(200 GiB)           SUCCEEDED at %p!\n", huge);
        show("4. after mmap(200 GiB)", base_minflt);
        munmap(huge, CRAZY_SIZE);
    }

    void *nores = mmap(NULL, CRAZY_SIZE, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (nores == MAP_FAILED) {
        printf("mmap(200 GiB, NORESERVE) FAILED: errno=%d (%s)\n", errno, strerror(errno));
    } else {
        printf("mmap(200 GiB, NORESERVE) SUCCEEDED at %p!\n", nores);
        show("4b. after NORESERVE", base_minflt);

        if (do_oom) {
            printf("\n--oom set! Touching 1 byte per page until the OOM killer shoots us...\n");
            fflush(stdout);
            volatile unsigned char *v = (volatile unsigned char *)nores;
            for (unsigned long i = 0; i < CRAZY_SIZE / PAGE_SIZE; i++) {
                v[i * PAGE_SIZE] = (unsigned char)(i & 0xff);
                if (i > 0 && (i % (64UL * 1024)) == 0) { /* every 256 MiB */
                    printf("   still alive at %lu MiB touched!\n", (i * PAGE_SIZE) / (1024 * 1024));
                    fflush(stdout);
                }
            }
        }
        munmap(nores, CRAZY_SIZE);
    }

    munmap(p, BIG_SIZE);
    return 0;
}
