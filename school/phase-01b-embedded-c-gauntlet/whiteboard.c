#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MY_OFFSETOF(T, member)   ((size_t)&(((T *)0)->member))
#define CONTAINER_OF(ptr, T, m)  ((T *)((char *)(ptr) - MY_OFFSETOF(T, m)))

static void *naive_fwd_copy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

static void *safe_memmove(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d < s) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else if (d > s) {
        for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

static size_t p_strlen(const char *s) {
    const char *p = s;
    while (*p) p++;
    return (size_t)(p - s);
}

static int p_strcmp(const char *a, const char *b) {
    const unsigned char *p = (const unsigned char *)a;
    const unsigned char *q = (const unsigned char *)b;
    while (*p && *p == *q) { p++; q++; }
    return (int)*p - (int)*q;
}

struct list_node { struct list_node *next, *prev; };
struct task {
    int pid;
    struct list_node node;
    char name[16];
};

int main(void) {
    char b1[] = "ABCDEFGH", b2[] = "ABCDEFGH";
    naive_fwd_copy(b1 + 2, b1, 4);
    safe_memmove(b2 + 2, b2, 4);
    printf("naive_fwd_copy = \"%s\"\n", b1);
    printf("safe_memmove   = \"%s\"\n", b2);

    uint32_t e = 1;
    printf("endianness     = %s\n", (*(uint8_t *)&e == 1) ? "little-endian" : "big-endian");

    printf("p_strlen(\"sweet\")      = %zu\n", p_strlen("sweet"));
    printf("p_strcmp(0x7f, 0x80)   = %d (negative means 0x7f < 0x80!)\n",
           p_strcmp("\x7f", "\x80"));

    struct task t = { .pid = 42, .name = "sweetos" };
    struct list_node *nptr = &t.node;
    struct task *recovered = CONTAINER_OF(nptr, struct task, node);
    printf("&t=%p  nptr=%p  off=%zu  recovered=%p  pid=%d  name=%s\n",
           (void *)&t, (void *)nptr, MY_OFFSETOF(struct task, node),
           (void *)recovered, recovered->pid, recovered->name);
    return 0;
}

