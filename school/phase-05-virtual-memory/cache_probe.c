/*
 * Lab 5.4 — Probe Kryo 470 L1 / L2 / L3 / DRAM Cache Cliffs & Line Size!
 *
 * Build:
 *   aarch64-musl-gcc -static -O2 -Wall -Wextra cache_probe.c -o cache_probe
 *
 * Run on PEAK OS:
 *   python3 put_exec.py cache_probe
 *   python3 put_exec.py cache_probe --csv
 */
#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define MAX_SIZE      (64UL * 1024 * 1024) /* 64 MiB max working set */
#define STRIDE_SIZE   (64UL * 1024 * 1024) /* 64 MiB stride buffer */
#define STRIDE_LOADS  1000000UL

/* Each node is EXACTLY 64 bytes -> 1 hop = 1 distinct cache line! */
struct node {
    struct node *next;
    uint8_t pad[56];
};

static volatile uintptr_t g_sink;

static inline uint64_t read_cntfrq(void) {
    uint64_t f;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(f));
    return f;
}

static inline uint64_t read_cntvct(void) {
    /*
     * TODO 1: Read ARM64's virtual timer counter directly in EL0!
     * Replace `c = 0;` with:
     *   __asm__ volatile("isb; mrs %0, cntvct_el0" : "=r"(c) :: "memory");
     */
    uint64_t c = 0;
	__asm__ volatile("isb; mrs %0, cntvct_el0" : "=r"(c) :: "memory");
    return c;
}

static int pin_cpu(int cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        fprintf(stderr, "sched_setaffinity(cpu%d) failed: %s\n", cpu, strerror(errno));
        return -1;
    }
    sched_yield();
    return sched_getcpu();
}

/* Simple fast PRNG (xorshift64*) for deterministic Fisher-Yates shuffle. */
static uint64_t rng_state = 0x5eed1234deadbeefULL;
static uint64_t xorshift64(void) {
    uint64_t x = rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng_state = x;
    return x * 0x2545f4914f6cdd1dULL;
}

/* Build ONE single random Hamiltonian cycle through all `n` nodes (no short loops!). */
static void build_random_cycle(struct node *nodes, size_t n, size_t *perm) {
    for (size_t i = 0; i < n; i++) perm[i] = i;
    for (size_t i = n - 1; i > 0; i--) {
        size_t j = (size_t)(xorshift64() % (i + 1));
        size_t tmp = perm[i];
        perm[i] = perm[j];
        perm[j] = tmp;
    }
    for (size_t i = 0; i < n - 1; i++) nodes[perm[i]].next = &nodes[perm[i + 1]];
    nodes[perm[n - 1]].next = &nodes[perm[0]];
}

static double chase_ns(struct node *nodes, size_t n, unsigned long hops, uint64_t freq) {
    struct node *p = &nodes[0];

    /* Warmup: fault in every page & load cache before starting the stopwatch! */
    unsigned long warm = (n * 2 < 100000UL) ? n * 2 : 100000UL;
    for (unsigned long i = 0; i < warm; i++) p = p->next;

    uint64_t t0 = read_cntvct();
    /*
     * TODO 2: Pointer-chasing hot loop!
     * Inside the loop, write:  p = p->next;
     * (Data dependency stops out-of-order overlap; random order stops prefetch!)
     */
    for (unsigned long i = 0; i < hops; i++) {
        /* <-- write: p = p->next; */
		p = p -> next;
    }
    uint64_t t1 = read_cntvct();

    g_sink = (uintptr_t)p;
    if (freq == 0 || t1 <= t0) return 0.0;
    return ((double)(t1 - t0) * 1e9) / ((double)freq * (double)hops);
}

static void run_core(int cpu, struct node *buf, size_t *perm, uint64_t freq, int csv) {
    static const size_t sizes[] = {
        4*1024, 8*1024, 16*1024, 24*1024, 32*1024, 48*1024, 64*1024,
        96*1024, 128*1024, 192*1024, 256*1024, 384*1024, 512*1024, 768*1024,
        1024*1024, 1536*1024, 2*1024*1024, 3*1024*1024, 4*1024*1024,
        8*1024*1024, 16*1024*1024, 32*1024*1024, 64*1024*1024
    };
    int actual = pin_cpu(cpu);
    if (!csv) {
        printf("\n=== Pointer-chase latency on cpu%d (actual cpu=%d) ===\n", cpu, actual);
        printf("%-10s %10s %s\n", "Size", "ns/hop", "Bar (1 '#' ~ 4 ns)");
    }
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        size_t bytes = sizes[s];
        size_t n = bytes / sizeof(struct node);
        unsigned long hops = (bytes <= 2 * 1024 * 1024) ? 4000000UL : 1000000UL;
        build_random_cycle(buf, n, perm);
        double ns = chase_ns(buf, n, hops, freq);

        if (csv) {
            printf("chase,%d,%zu,%.3f\n", cpu, bytes, ns);
        } else {
            char label[16];
            if (bytes >= 1024 * 1024) {
                if (bytes % (1024 * 1024) == 0)
                    snprintf(label, sizeof(label), "%zu MiB", bytes / (1024 * 1024));
                else
                    snprintf(label, sizeof(label), "%.1f MiB", (double)bytes / (1024.0 * 1024.0));
            } else {
                snprintf(label, sizeof(label), "%zu KiB", bytes / 1024);
            }
            int bars = (int)(ns / 4.0 + 0.5);
            if (bars > 45) bars = 45;
            printf("%-10s %8.2f ns  ", label, ns);
            for (int b = 0; b < bars; b++) putchar('#');
            putchar('\n');
        }
        fflush(stdout);
    }
}

static void run_stride(int cpu, uint8_t *buf, uint64_t freq, int csv) {
    static const size_t strides[] = { 1, 2, 4, 8, 16, 32, 64, 128, 256, 512 };
    int actual = pin_cpu(cpu);
    if (!csv) {
        printf("\n=== Sequential stride sweep (cache-line detector) on cpu%d (actual=%d) ===\n",
               cpu, actual);
    }
    const size_t mask = STRIDE_SIZE - 1;
    for (size_t i = 0; i < sizeof(strides) / sizeof(strides[0]); i++) {
        size_t st = strides[i];
        volatile uint8_t *vb = buf;
        uint64_t sum = 0;
        uint64_t t0 = read_cntvct();
        size_t idx = 0;
        for (unsigned long k = 0; k < STRIDE_LOADS; k++) {
            sum += vb[idx];
            idx = (idx + st) & mask;
        }
        uint64_t t1 = read_cntvct();
        g_sink = sum;
        double ns = (freq && t1 > t0)
            ? ((double)(t1 - t0) * 1e9) / ((double)freq * (double)STRIDE_LOADS) : 0.0;
        if (csv) {
            printf("stride,%d,%zu,%.3f\n", cpu, st, ns);
        } else {
            printf("stride=%3zu B   %6.2f ns/load\n", st, ns);
        }
        fflush(stdout);
    }
}

static void print_sysfs_cache(int cpu) {
    printf("\n--- /sys/devices/system/cpu/cpu%d/cache/ ---\n", cpu);
    for (int idx = 0; idx < 8; idx++) {
        char path[128], lvl[32] = "", type[32] = "", sz[32] = "", line[32] = "";
        FILE *f;
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cache/index%d/level", cpu, idx);
        if (!(f = fopen(path, "r"))) break;
        if (fgets(lvl, sizeof(lvl), f)) lvl[strcspn(lvl, "\n")] = '\0';
        fclose(f);
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cache/index%d/type", cpu, idx);
        if ((f = fopen(path, "r"))) { if (fgets(type, sizeof(type), f)) type[strcspn(type, "\n")] = '\0'; fclose(f); }
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cache/index%d/size", cpu, idx);
        if ((f = fopen(path, "r"))) { if (fgets(sz, sizeof(sz), f)) sz[strcspn(sz, "\n")] = '\0'; fclose(f); }
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cache/index%d/coherency_line_size", cpu, idx);
        if ((f = fopen(path, "r"))) { if (fgets(line, sizeof(line), f)) line[strcspn(line, "\n")] = '\0'; fclose(f); }
        printf("  index%d: L%s %-11s size=%-6s line=%s B\n", idx, lvl, type, sz, line);
    }
}

int main(int argc, char **argv) {
    int csv = (argc > 1 && strcmp(argv[1], "--csv") == 0);
    if (sizeof(struct node) != 64) {
        fprintf(stderr, "struct node must be 64 bytes (got %zu)\n", sizeof(struct node));
        return 1;
    }

    uint64_t freq = read_cntfrq();
    if (!csv) {
        printf("cntfrq_el0 = %.2f MHz (%.1f ns/tick)\n",
               (double)freq / 1e6, freq ? 1e9 / (double)freq : 0.0);
    } else {
        printf("kind,cpu,bytes,ns\n");
    }

    size_t max_nodes = MAX_SIZE / sizeof(struct node);
    struct node *buf = mmap(NULL, MAX_SIZE, PROT_READ | PROT_WRITE,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    size_t *perm = mmap(NULL, max_nodes * sizeof(size_t), PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (buf == MAP_FAILED || perm == MAP_FAILED) {
        fprintf(stderr, "mmap failed: %s\n", strerror(errno));
        return 1;
    }

    /* Silver core (cpu0) vs Gold core (cpu7) */
    run_core(0, buf, perm, freq, csv);
    run_core(7, buf, perm, freq, csv);

    /* Stride sweep reuses the 64 MiB buffer (already faulted in!) */
    memset(buf, 1, STRIDE_SIZE);
    run_stride(0, (uint8_t *)buf, freq, csv);
    run_stride(7, (uint8_t *)buf, freq, csv);

    if (!csv) {
        print_sysfs_cache(0);
        print_sysfs_cache(7);
    }

    munmap(perm, max_nodes * sizeof(size_t));
    munmap(buf, MAX_SIZE);
    return 0;
}
