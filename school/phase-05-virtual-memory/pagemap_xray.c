/*
 * Lab 5.3 — X-Ray Physical DRAM Frames via /proc/self/pagemap!
 *
 * Build (aarch64-musl-gcc is in ~/.local/bin!):
 *   aarch64-musl-gcc -static -O2 -Wall -Wextra pagemap_xray.c -o pagemap_xray
 *
 * Run on PEAK OS (runs as uid=0, so real PFNs are visible!):
 *   python3 put_exec.py pagemap_xray
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define PAGE_SIZE 4096UL
#define PFN_MASK  ((1ULL << 55) - 1ULL)

static int g_data = 42; /* initialized non-zero -> lives in .data */

static const char *which_bank(uint64_t pa) {
    if (pa >= 0x80000000ULL && pa <= 0x856fffffULL) return "Bank1 (87 MiB)";
    if (pa >= 0x97f17000ULL && pa <= 0x9e3fffffULL) return "Bank2 (101 MiB)";
    if (pa >= 0xa1600000ULL && pa <= 0xaeffffffULL) return "Bank3 (218 MiB)";
    if (pa >= 0xb0000000ULL && pa <= 0x1fcbfffffULL) return "Bank4 (5324 MiB)";
    return "OUTSIDE known System RAM banks!";
}

static uint64_t xray(int pm_fd, const char *label, const void *ptr) {
    uint64_t va = (uint64_t)(uintptr_t)ptr;
    uint64_t entry = 0;

    /*
     * TODO 1: Read the 8-byte pagemap entry for `va` and unpack it!
     *   1. off_t foff = (off_t)((va >> 12) * 8ULL);
     *   2. pread(pm_fd, &entry, 8, foff)   (return 0 on error)
     *   3. present = (entry >> 63) & 1ULL;
     *   4. swapped = (entry >> 62) & 1ULL;
     *   5. pfn     = entry & PFN_MASK;
     *   6. pa      = (pfn << 12) | (va & 0xFFFULL);
     */
    uint64_t present = 0, swapped = 0, pfn = 0, pa = 0;
    /* <-- fill in pread + bit unpack here */
	uint64_t page_table_offset = (uint64_t)(va >> 12) * 8ULL;
	if (pread(pm_fd, &entry, 8, page_table_offset) != 8) return 0;
	present = (entry >> 63) & 1ULL;
	swapped = (entry >> 62) & 1ULL;
	pfn = entry & PFN_MASK;
	pa = (pfn << 12) | (va & 0xFFFULL);

    if (present) {
        printf("%-26s VA=0x%012llx  present=1 swap=%llu PFN=0x%06llx PA=0x%09llx  [%s]\n",
               label, (unsigned long long)va, (unsigned long long)swapped,
               (unsigned long long)pfn, (unsigned long long)pa, which_bank(pa));
    } else {
        printf("%-26s VA=0x%012llx  present=0 swap=%llu PFN=0x%06llx (raw=0x%016llx)\n",
               label, (unsigned long long)va, (unsigned long long)swapped,
               (unsigned long long)pfn, (unsigned long long)entry);
    }
    fflush(stdout);
    return present ? pfn : 0;
}

int main(void) {
    int pm_fd = open("/proc/self/pagemap", O_RDONLY);
    if (pm_fd < 0) {
        fprintf(stderr, "open /proc/self/pagemap failed: %s (need root!)\n", strerror(errno));
        return 1;
    }

    int stack_var = 7;
    printf("=== 1. Program segments (do PAs land in sweetin's 4 RAM banks?) ===\n");
    xray(pm_fd, "stack (&stack_var)", &stack_var);
    xray(pm_fd, ".data (&g_data)", &g_data);
    xray(pm_fd, ".text (&main)", (const void *)(uintptr_t)main);

    unsigned char *p = mmap(NULL, 2 * PAGE_SIZE, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        fprintf(stderr, "mmap failed: %s\n", strerror(errno));
        return 1;
    }
    volatile unsigned char *vp = p;

    printf("\n=== 2. Fresh mmap(8 KiB) page lifecycle ===\n");
    xray(pm_fd, "pg0 BEFORE touch", &p[0]);
    xray(pm_fd, "pg1 BEFORE touch", &p[PAGE_SIZE]);

    /* Read-only touch on BOTH untouched pages! */
    unsigned char r0 = vp[0];
    unsigned char r1 = vp[PAGE_SIZE];
    printf("   read values: pg0=%u pg1=%u\n", r0, r1);
    uint64_t pfn_r0 = xray(pm_fd, "pg0 AFTER READ", &p[0]);
    uint64_t pfn_r1 = xray(pm_fd, "pg1 AFTER READ", &p[PAGE_SIZE]);
    if (pfn_r0 && pfn_r0 == pfn_r1) {
        printf("   >>> WHOA! BOTH pages share the EXACT SAME PFN (zero page!) <<<\n");
    }

    /* Now write to pg0 ONLY (leave pg1 read-only!). */
    vp[0] = 0x42;
    xray(pm_fd, "pg0 AFTER WRITE 0x42", &p[0]);
    xray(pm_fd, "pg1 still read-only", &p[PAGE_SIZE]);

    printf("\n=== 3. fork() Copy-on-Write in physical silicon! ===\n");
    xray(pm_fd, "parent pg0 pre-fork", &p[0]);
    fflush(stdout);

    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "fork failed: %s\n", strerror(errno));
        return 1;
    }
    if (pid == 0) {
        /* IMPORTANT: open /proc/self/pagemap AFTER fork() so it reads the CHILD's mm! */
        int cfd = open("/proc/self/pagemap", O_RDONLY);
        if (cfd < 0) _exit(1);

        xray(cfd, "child  pg0 AFTER fork", &p[0]);

        /*
         * TODO 2: Trigger Copy-on-Write in the child by writing 0x99 to vp[0]!
         * Then watch child's PFN jump while VA stays IDENTICAL!
         */
        /* <-- write: vp[0] = 0x99; */
		vp[0] = 0x99;
        xray(cfd, "child  pg0 AFTER 0x99", &p[0]);
        printf("   child  sees *p = 0x%02x at VA=0x%012llx\n",
               vp[0], (unsigned long long)(uintptr_t)&p[0]);
        fflush(stdout);
        close(cfd);
        _exit(0);
    }

    waitpid(pid, NULL, 0);
    xray(pm_fd, "parent pg0 post-child", &p[0]);
    printf("   parent sees *p = 0x%02x at VA=0x%012llx\n",
           vp[0], (unsigned long long)(uintptr_t)&p[0]);

    close(pm_fd);
    munmap(p, 2 * PAGE_SIZE);
    return 0;
}
