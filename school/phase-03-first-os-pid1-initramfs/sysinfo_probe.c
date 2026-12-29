/*
 * Lab 3.5 — sysinfo_probe.c: Pure-C Boot-Time Hardware Probe (zero libc!)
 *
 * Reads the exact /proc & /sys vitals SweetOS PID 1 checks at startup:
 *   - /proc/cpuinfo (Kryo 470 Silver vs Gold)
 *   - /proc/iomem   (physical RAM & MMIO map — compare non-root vs su!)
 *   - battery capacity / voltage_now / temp
 *   - OLED card0-DSI-1 status & modes
 *   - /sys/class/udc/ (USB gadget controller name for Phase 4!)
 *   - /proc/self/maps (our own virtual address space!)
 *
 * Compile:
   clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
         -fno-stack-protector -fno-pie -static -O2 -Wall -Wextra \
         -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
         sysinfo_probe.c -o sysinfo_probe
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

/* TODO 1: Open `path` read-only (O_RDONLY), loop m_read() into `char buf[512]`,
 *         and m_write(1, buf, (usize)n) until EOF (n <= 0), then m_close().
 *         Hint: print "\n--- <tag> (<path>) ---\n" first; if fd < 0, print
 *               "  (open failed: %ld)\n" and return!
 *         (No NUL-termination needed because m_write takes exact byte count `n`!)
 */
static void dump_file(const char *tag, const char *path) {
	m_printf(1, "\n--- <%s> (<%s>) ---\n", tag, path);	
	i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
	if (fd < 0) {
		m_printf(1, "    open failed: %ld ", fd);
		return;
	}
	char buf[512];
	i64 n = m_read(fd, buf, sizeof(buf));

	while ( n > 0 ) {
		m_write(1, buf, n);
		n = m_read(fd, buf, sizeof(buf));
	}
	m_close(fd);
}

/* TODO 2: Open directory `path` (O_RDONLY | O_DIRECTORY), loop m_getdents64()
 *         into `u8 buf[1024]`, skip "." and "..", and print each d->d_name!
 *         (Used for /sys/class/udc so SweetOS discovers `a600000.dwc3` dynamically!)
 */
static void list_dir(const char *tag, const char *path) {
	i64 fd = m_openat(AT_FDCWD, path, O_RDONLY | O_DIRECTORY, 0);
	if (fd < 0) {
		m_printf(1, "opening directory failed: %ld ", fd);
		return;
	}
	u8 buf[1024];
	for (;;) {
        i64 nread = m_getdents64(fd, buf, 1024);
        if (nread <= 0) break;
        for (i64 pos = 0; pos < nread; ) {
            struct linux_dirent64 *d = (struct linux_dirent64 *)(buf + pos);
            /* inspect d->d_ino, d->d_type, d->d_name */
			if (m_strcmp(d->d_name, ".") != 0 && m_strcmp(d->d_name, "..") != 0) {
				m_printf(1, "%s\n", d->d_name);
			}
            pos += d->d_reclen;
        }
    }
}

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;

    m_printf(1, "=== SweetOS Lab 3.5: Hardware Probe ===\n");
    dump_file("CPUINFO",      "/proc/cpuinfo");
    dump_file("IOMEM",        "/proc/iomem");
    dump_file("BATT_CAP",     "/sys/class/power_supply/battery/capacity");
    dump_file("BATT_VOLT",    "/sys/class/power_supply/battery/voltage_now");
    dump_file("BATT_TEMP",    "/sys/class/power_supply/battery/temp");
    dump_file("OLED_STATUS",  "/sys/class/drm/card0-DSI-1/status");
    dump_file("OLED_MODES",   "/sys/class/drm/card0-DSI-1/modes");
    list_dir("UDC",           "/sys/class/udc");
    dump_file("SELF_MAPS",    "/proc/self/maps");
    m_printf(1, "\n=== Probe complete ===\n");
    return 0;
}

MINILIB_START(app_main)
