/*
 * Bonus Fun (Lab 4.5b) — hid_party.c: PEAK OS Hardware Workspace DJ!
 *
 * 1. Types "Let's get this party started!\n" into your active terminal.
 * 2. Cycles workspaces Super+1 .. Super+9 for 3 full rounds!
 *
 * Compile & run (zero reboot!):
 *   ./sysroot/bin/aarch64-musl-gcc -static -O2 -s hid_party.c -o hid_party
 *   python3 put_exec.py hid_party
 */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#define MOD_SHIFT 0x02
#define MOD_SUPER 0x08   /* Left Windows / Super / Meta key! */

static int ascii_to_hid(char c, uint8_t *mod, uint8_t *key) {
    *mod = 0x00;
    if (c >= 'a' && c <= 'z') { *key = (uint8_t)(0x04 + (c - 'a')); return 1; }
    if (c >= 'A' && c <= 'Z') { *mod = MOD_SHIFT; *key = (uint8_t)(0x04 + (c - 'A')); return 1; }
    if (c >= '1' && c <= '9') { *key = (uint8_t)(0x1e + (c - '1')); return 1; }
    if (c == '0')  { *key = 0x27; return 1; }
    if (c == '\n') { *key = 0x28; return 1; }
    if (c == ' ')  { *key = 0x2c; return 1; }
    if (c == '\'') { *key = 0x34; return 1; }
    if (c == '!')  { *mod = MOD_SHIFT; *key = 0x1e; return 1; }
    return 0;
}

static void tap_key(int fd, uint8_t mod, uint8_t key, useconds_t hold_us) {
    uint8_t down[8] = { mod, 0, key, 0, 0, 0, 0, 0 };
    uint8_t up[8]   = { 0,   0, 0,   0, 0, 0, 0, 0 };
    if (write(fd, down, 8) != 8) return;
    usleep(hold_us);
    if (write(fd, up, 8) != 8) return;
    usleep(20000);
}

int main(void) {
    int fd = open("/dev/hidg0", O_WRONLY);
    if (fd < 0) {
        perror("open /dev/hidg0");
        return 1;
    }

    printf("PEAK OS party mode! Click your terminal - starting in 3s...\n");
    fflush(stdout);
    sleep(3);

    const char *msg = "Let's get this party started!\n";
    for (const char *p = msg; *p; p++) {
        uint8_t mod = 0, key = 0;
        if (ascii_to_hid(*p, &mod, &key)) {
            tap_key(fd, mod, key, 25000);
            usleep(60000);
        }
    }

    usleep(1000000);

    /* 3 full rounds of Super+1 .. Super+9! */
    for (int round = 1; round <= 3; round++) {
        printf("Round %d/3!\n", round);
        fflush(stdout);
        for (int ws = 1; ws <= 9; ws++) {
            uint8_t key = (uint8_t)(0x1e + (ws - 1));
            tap_key(fd, MOD_SUPER, key, 40000);
            usleep(500000);
        }
    }

    /* Land gracefully back on workspace 1! */
    tap_key(fd, MOD_SUPER, 0x1e, 30000);
    close(fd);
    printf("Party complete!\n");
    return 0;
}
