#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* 1. Driver-style vtable (exact pattern of Linux struct file_operations!) */
struct sweet_ops {
    const char *name;
    long (*read)(char *buf, size_t n);
    long (*write)(const char *buf, size_t n);
};

static char dev_mem[64];
static size_t dev_len = 0;

static long null_read(char *buf, size_t n) { (void)buf; (void)n; return 0; }
static long null_write(const char *buf, size_t n) { (void)buf; return (long)n; }

static long echo_read(char *buf, size_t n) {
    size_t k = (n < dev_len) ? n : dev_len;
    memcpy(buf, dev_mem, k);
    return (long)k;
}
static long echo_write(const char *buf, size_t n) {
    size_t k = (n < sizeof(dev_mem)) ? n : sizeof(dev_mem);
    memcpy(dev_mem, buf, k);
    dev_len = k;
    return (long)k;
}

static const struct sweet_ops null_ops = { "null", null_read, null_write };
static const struct sweet_ops echo_ops = { "echo", echo_read, echo_write };

int main(void) {
    int grid[2][4] = { {1,2,3,4}, {5,6,7,8} };
    int (*ptr_to_arr)[4] = grid;       /* pointer to array of 4 ints */
    int *arr_of_ptrs[4] = { &grid[0][0], &grid[0][1], &grid[0][2], &grid[0][3] };

    printf("ptr_to_arr:  sizeof=%zu  sizeof(*p)=%zu  stride=%td bytes\n",
           sizeof(ptr_to_arr), sizeof(*ptr_to_arr),
           (char *)(ptr_to_arr + 1) - (char *)ptr_to_arr);
	// 8, 16, 16? as char?
    printf("arr_of_ptrs: sizeof=%zu  sizeof(*p)=%zu  stride=%td bytes\n",
           sizeof(arr_of_ptrs), sizeof(*arr_of_ptrs),
           (char *)(arr_of_ptrs + 1) - (char *)arr_of_ptrs);
	// 4, 8, 4?

    /* Swap "drivers" at runtime using the exact same caller code! */
    const struct sweet_ops *drv[2] = { &null_ops, &echo_ops };
    for (int i = 0; i < 2; i++) {
        char out[64] = {0};
        long w = drv[i]->write("hello driver!", 13);
        long r = drv[i]->read(out, sizeof(out) - 1);
        printf("drv=%-4s  wrote=%ld  read=%ld  data=\"%s\"\n", drv[i]->name, w, r, out);
    }
    return 0;
}

