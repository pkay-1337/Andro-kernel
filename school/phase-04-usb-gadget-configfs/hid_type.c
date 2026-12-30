/*
 * Lab 4.5 — hid_type.c: Make PEAK OS Type Real Keystrokes Onto Your Laptop!
 *
 * Our FIRST real musl C program on PEAK OS (uses <stdio.h>, <fcntl.h>, <unistd.h>!)
 * Compile with your new cross-compiler:
 *   ./sysroot/bin/aarch64-musl-gcc -static -O2 -s hid_type.c -o hid_type
 * Upload & run straight into PEAK OS:
 *   python3 put_exec.py hid_type
 * (You get 3 seconds after running to click into an empty notepad or terminal!)
 */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

/* TODO 1: Translate an ASCII character `c` into a USB HID modifier byte + keycode!
 *         USB HID Usage IDs (NOT ASCII!):
 *           - 'a'..'z' -> mod=0x00, key=0x04 + (c - 'a')
 *           - 'A'..'Z' -> mod=0x02 (LShift!), key=0x04 + (c - 'A')
 *           - '1'..'9' -> mod=0x00, key=0x1e + (c - '1')
 *           - '0'      -> mod=0x00, key=0x27
 *           - ' '      -> mod=0x00, key=0x2c
 *           - '\n'     -> mod=0x00, key=0x28
 *           - '!'      -> mod=0x02 (LShift!), key=0x1e (Shift+'1'!)
 *         Return 1 if mapped, 0 if unknown.
 */
static int ascii_to_hid(char c, uint8_t *mod, uint8_t *key) {
	if (c >= 'a' && c <= 'z') {
		*key = 0x04 + (c - 'a');
		*mod = 0x00;
		return 1;
	} else if (c >= 'A' && c <= 'Z') {
		*key = 0x04 + (c - 'A');
		*mod = 0x02;
		return 1;
	} else if (c >= '1' && c <= '9') {
		*key = 0x1E + (c - '1');
		*mod = 0x00;
		return 1;
	} else if (c == '0') {
		*key = 0x27;
		return 1;
	} else if (c == ' ') {
		*key = 0x2c;
		return 1;
	} else if (c == '\n') {
		*key = 0x28;
		return 1;
	} else if (c == '!') {
		*key = 0x1e;
		*mod = 0x02;
		return 1;
	}else  return 0;
}

/* TODO 2: Send ONE complete key tap to /dev/hidg0:
 *           1. Build 8-byte Key DOWN report: { mod, 0, key, 0, 0, 0, 0, 0 } -> write(fd, down, 8)
 *           2. Sleep 20 ms: usleep(20000);
 *           3. Build 8-byte Key UP report:   { 0, 0, 0, 0, 0, 0, 0, 0 }     -> write(fd, up, 8)
 *           4. Sleep 20 ms: usleep(20000);
 */
static void tap_key(int fd, uint8_t mod, uint8_t key) {
	uint8_t down[8] = {0};
	down[0] = mod;
	down[2] = key;
	write(fd, down, 8);
	usleep(20000);
	uint8_t up[8] = {0};
	write(fd, up, 8);
	usleep(20000);
}

int main(void) {
    int fd = open("/dev/hidg0", O_WRONLY);
    if (fd < 0) {
        perror("open /dev/hidg0");
        return 1;
    }

    printf("HID keyboard ready! Click a blank editor/terminal - typing in 3s...\n");
    fflush(stdout);
    sleep(3);

    const char *msg = "hello from PEAK OS!\n";
    for (const char *p = msg; *p; p++) {
        uint8_t mod = 0, key = 0;
        if (ascii_to_hid(*p, &mod, &key)) {
            tap_key(fd, mod, key);
        }
    }

    close(fd);
    printf("Done typing %s", msg);
    return 0;
}
