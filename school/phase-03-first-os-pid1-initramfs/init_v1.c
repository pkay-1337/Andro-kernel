/*
 * Lab 3.1 / 3.2 — SweetOS v0.1 PID 1 (pure C, zero libc, zero Android!)
 *
 * Compile with:
 *   clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
 *         -fno-stack-protector -fno-pie -no-pie -static -O2 -Wall -Wextra \
 *         -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
 *         init_v1.c -o init_v1
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

/* Verified from /usr/include/linux/mount.h & /usr/include/linux/reboot.h */
#define MS_NOSUID                  2
#define MS_NODEV                   4
#define MS_NOEXEC                  8

#define LINUX_REBOOT_MAGIC1        0xfee1dead
#define LINUX_REBOOT_MAGIC2        672274793
#define LINUX_REBOOT_CMD_RESTART   0x01234567

/*
 * Linux ARM64 dev_t encoding (from include/linux/kdev_t.h -> new_encode_dev).
 * Notice how maj & min are split into bitfields (just like Phase 1B bitops.h!):
 *   bits  7..0  = low 8 bits of minor
 *   bits 19..8  = low 12 bits of major
 *   bits 31..20 = upper bits of minor
 *   bits 63..32 = upper bits of major
 */
static inline u64 makedev_new(u64 maj, u64 min) {
    return (min & 0xffULL)
         | ((maj & 0xfffULL) << 8)
         | ((min & ~0xffULL) << 12)
         | ((maj & ~0xfffULL) << 32);
}

static int g_kmsg = -1;

static void klog(const char *msg) {
    if (g_kmsg >= 0) {
        m_write(g_kmsg, msg, m_strlen(msg));
    }
}

static void klog_file(const char *tag, const char *path) {
    char buf[512];
    i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
    if (fd < 0) {
        klog("<4>SWEETOS ");
        klog(tag);
        klog(": open failed\n");
        return;
    }
    i64 n = m_read((int)fd, buf, sizeof(buf) - 1);
    m_close((int)fd);
    if (n > 0) {
        buf[n] = '\0';
        klog("<6>SWEETOS ");
        klog(tag);
        klog(": ");
        klog(buf);
        klog("\n");
    }
}

static void sleep_sec(i64 s) {
    struct m_timespec ts = { s, 0 };
    m_nanosleep(&ts, NULL);
}
static void sleep_ms(i64 ms) {
	struct m_timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	m_nanosleep(&ts, NULL);
}

static void write_sysfs(const char *path, const char *val) {
	i64 fd = m_openat(AT_FDCWD, path, O_WRONLY, 0);
	if (fd >= 0) {
		m_write((int)fd, val, m_strlen(val));
		m_close((int)fd);
	}
}

static void torch_pulse(i64 on_ms, i64 off_ms) {
	write_sysfs("/sys/class/leds/led:torch_0/brightness", "80");
	write_sysfs("/sys/class/leds/led:switch_0/brightness", "1");
	sleep_ms(on_ms);
	write_sysfs("/sys/class/leds/led:switch_0/brightness", "0");
	write_sysfs("/sys/class/leds/led:torch_0/brightness", "0");
	sleep_ms(off_ms);
}



int app_main(int argc, char **argv, char **envp) {
    (void)argc;
    (void)argv;
    (void)envp;

    /* TODO 1: Create essential mount points: /proc, /sys, /dev (0755), /tmp (0777)
     *         Hint: m_mkdirat(AT_FDCWD, "/proc", 0755);
     */
	m_mkdirat(AT_FDCWD, "/proc", 0755);
	m_mkdirat(AT_FDCWD, "/sys", 0755);
	m_mkdirat(AT_FDCWD, "/dev", 0755);
	m_mkdirat(AT_FDCWD, "/tmp", 0755);
    /* TODO 2: Mount virtual filesystems:
     *         - "proc"  -> "/proc"  fstype "proc"  flags (MS_NOSUID | MS_NODEV | MS_NOEXEC)
     *         - "sysfs" -> "/sys"   fstype "sysfs" flags (MS_NOSUID | MS_NODEV | MS_NOEXEC)
     *         - "tmpfs" -> "/tmp"   fstype "tmpfs" flags (MS_NOSUID | MS_NODEV)
     *         Hint: m_mount("proc", "/proc", "proc", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
     */
	m_mount("proc", "/proc", "proc", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
	m_mount("sysfs", "/sys", "sysfs", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
	m_mount("tmpfs", "/tmp", "tmpfs", MS_NOSUID | MS_NODEV , NULL);

    /* TODO 3: Manually create basic char devices (CONFIG_DEVTMPFS=n on sweetin!):
     *         - /dev/null  (S_IFCHR | 0666, makedev_new(1, 3))
     *         - /dev/zero  (S_IFCHR | 0666, makedev_new(1, 5))
     *         - /dev/kmsg  (S_IFCHR | 0600, makedev_new(1, 11))
     *         Hint: m_mknodat(AT_FDCWD, "/dev/kmsg", S_IFCHR | 0600, makedev_new(1, 11));
     */
	m_mknodat(AT_FDCWD, "/dev/kmsg", S_IFCHR | 0600, makedev_new(1, 11));
	m_mknodat(AT_FDCWD, "/dev/null", S_IFCHR | 0666, makedev_new(1, 3));
	m_mknodat(AT_FDCWD, "/dev/zero", S_IFCHR | 0666, makedev_new(1, 5));

    /* TODO 4: Open "/dev/kmsg" write-only (O_WRONLY | O_CLOEXEC) and store in g_kmsg!
     *         Then print our banner with klog("<0>SWEETOS v0.1 ALIVE AS PID 1!\n");
     */
	g_kmsg = m_openat(AT_FDCWD, "/dev/kmsg", O_WRONLY | O_CLOEXEC, 0);
	// m_write(fd, "<0>SWEETOS v0.1 ALIVE AS PID 1!\n", 32);
	klog("<0>SWEETOS v0.1 ALIVE AS PID 1!\n");
    /* TODO 5: Set hostname to "sweetos" via sys2(SYS_sethostname, (i64)"sweetos", 7);
     *         and dump these files via klog_file():
     *           "/proc/version", "/proc/cmdline", "/proc/meminfo",
     *           "/proc/uptime", "/sys/class/udc/a600000.dwc3/uevent"
     */
	sys2(SYS_sethostname, (i64)"sweetos", 7);
	klog_file("version ", "/proc/version");
	klog_file("cmdline ", "/proc/cmdline");
	klog_file("meminfo ", "/proc/meminfo");
	klog_file("uptime ", "/proc/uptime");
	klog_file("events ", "/sys/class/udc/a600000.dwc3/uevent");

    /* TODO 6: Sleep 5 seconds (let kernel buffers settle!).
     *         For Lab 3.2's ramoops test:
     *           - Returning 77 makes MINILIB_START call m_exit(77) ->
     *             "Kernel panic - not syncing: Attempted to kill init! exitcode=0x00004d00"
     *             -> panic=5 warm-reboots back to LineageOS! (Tests if ramoops survives panic!)
     *           - Later we can also compare m_reboot(LINUX_REBOOT_MAGIC1,
     *             LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_RESTART, NULL).
     */
    klog("<6>SWEETOS: sleeping 5s then returning 77 (panic=5 -> LineageOS)...\n");
    // sleep_sec(5);
	for (int j = 0; j < 100; j++){
		for (int i = 0; i < 3; i++) torch_pulse(150, 150);
		sleep_ms(300);
		for (int i = 0; i < 3; i++) torch_pulse(450, 150);
		sleep_ms(300);
		for (int i = 0; i < 3; i++) torch_pulse(150, 150);
		sleep_ms(1000);
	}

    return 77;
}

MINILIB_START(app_main)
