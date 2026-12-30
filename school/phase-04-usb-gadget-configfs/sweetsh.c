/*
 * Lab 4.2 — sweetsh.c: PEAK OS v0.3 PID 1 + Live TCP Shell on 10.0.0.1:1337!
 *
 * Pure freestanding ARM64 C (zero libc, zero Android, zero BusyBox!).
 * Features:
 *   - Reuses your Lab 4.1 CDC-NCM USB Ethernet gadget ("PEAK OS", 10.0.0.1/24)
 *   - Built-in commands: help, uname, ps, ls, cat, write, dmesg, mem, cpu, temp,
 *                        put <path> <len>, exec <path>, reboot, poweroff, panic
 *   - Upload & run new ARM64 binaries straight in RAM in < 1 second!
 *
 * Compile:
clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
      -fno-stack-protector -fno-pie -static -O2 -Wall -Wextra \
      -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
      sweetsh.c -o sweetsh
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

#define MS_NOSUID                    2
#define MS_NODEV                     4
#define MS_NOEXEC                    8

/* Verified from /usr/include/ */
#define AF_INET                      2
#define SOCK_STREAM                  1
#define SOCK_DGRAM                   2
#define SOL_SOCKET                   1
#define SO_REUSEADDR                 2
#define IFF_UP                       0x1
#define IFF_RUNNING                  0x40
#define SIOCSIFFLAGS                 0x8914
#define SIOCSIFADDR                  0x8916
#define SIOCSIFNETMASK               0x891c
#define SYS_dup3                     24
#define SYS_ftruncate                46
#define SYS_fchmod                   52
#define SIGCHLD                      17
#define SYSLOG_ACTION_READ_ALL       3
#define LINUX_REBOOT_MAGIC1          0xfee1dead
#define LINUX_REBOOT_MAGIC2          672274793
#define LINUX_REBOOT_CMD_RESTART     0x01234567
#define LINUX_REBOOT_CMD_POWER_OFF   0x4321fedc
#define LINUX_REBOOT_CMD_RESTART2    0xa1b2c3d4

#define GADGET "/sys/kernel/config/usb_gadget/sweetos"

struct sockaddr_in_k {
    u16 sin_family;
    u16 sin_port;       /* big-endian (use htons16!) */
    u32 sin_addr;       /* big-endian (use ip4_be!) */
    u8  sin_zero[8];
};

struct ifreq_k {
    char ifr_name[16];
    union {
        struct sockaddr_in_k addr;
        i16 flags;
        u8  pad[24];
    } ifr_u;
};

/* Static buffer in .bss (0 bytes on disk, won't bloat the stack!) */
static char g_klog_buf[65536];
static char g_file_buf[4096];

static void sleep_ms(i64 ms) {
    struct m_timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    m_nanosleep(&ts, NULL);
}

static i64 write_bytes(const char *path, const void *buf, usize len) {
    i64 fd = m_openat(AT_FDCWD, path, O_WRONLY, 0);
    if (fd < 0) return fd;
    i64 n = m_write((int)fd, buf, len);
    m_close((int)fd);
    return n;
}

static i64 write_file(const char *path, const char *val) {
    return write_bytes(path, val, m_strlen(val));
}

/* Standard 63-byte USB HID Boot Keyboard Report Descriptor (HID 1.11 Appendix B.1) */
static const u8 g_kbd_report_desc[63] = {
    0x05, 0x01, 0x09, 0x06, 0xa1, 0x01,
    0x05, 0x07, 0x19, 0xe0, 0x29, 0xe7,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x03,
    0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05, 0x91, 0x02,
    0x95, 0x01, 0x75, 0x03, 0x91, 0x03,
    0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
    0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
    0xc0
};

static inline u64 makedev_new(u64 maj, u64 min) {
    return (min & 0xffULL) | ((maj & 0xfffULL) << 8)
         | ((min & ~0xffULL) << 12) | ((maj & ~0xfffULL) << 32);
}

static void create_hidg0_node(void) {
    char buf[32];
    for (int i = 0; i < 50; i++) {
        i64 fd = m_openat(AT_FDCWD, "/sys/class/hidg/hidg0/dev", O_RDONLY, 0);
        if (fd >= 0) {
            i64 n = m_read((int)fd, buf, sizeof(buf) - 1);
            m_close((int)fd);
            if (n > 0) {
                buf[n] = '\0';
                u64 maj = 0, min = 0;
                char *p = buf;
                while (*p >= '0' && *p <= '9') { maj = maj * 10 + (u64)(*p - '0'); p++; }
                if (*p == ':') {
                    p++;
                    while (*p >= '0' && *p <= '9') { min = min * 10 + (u64)(*p - '0'); p++; }
                    m_mknodat(AT_FDCWD, "/dev/hidg0", S_IFCHR | 0600, makedev_new(maj, min));
                }
            }
            return;
        }
        sleep_ms(100);
    }
}

static void blink_n(int n, i64 on_ms, i64 off_ms) {
    for (int i = 0; i < n; i++) {
        write_file("/sys/class/leds/led:torch_0/brightness", "60");
        write_file("/sys/class/leds/led:switch_0/brightness", "1");
        sleep_ms(on_ms);
        write_file("/sys/class/leds/led:switch_0/brightness", "0");
        write_file("/sys/class/leds/led:torch_0/brightness", "0");
        sleep_ms(off_ms);
    }
    sleep_ms(300);
}

static inline u32 ip4_be(u8 a, u8 b, u8 c, u8 d) {
    return (u32)a | ((u32)b << 8) | ((u32)c << 16) | ((u32)d << 24);
}

/* TODO 1: Swap the two bytes of a 16-bit port number (little-endian -> network big-endian).
 *         Check: htons16(1337) -> 1337 = 0x0539 -> returns 0x3905!
 */
static inline u16 htons16(u16 x) {
	return (u16)(((x & 0x00ffu) << 8) | ((x & 0xff00u) >> 8));
}

/* ---------- Lab 4.1 USB CDC-NCM setup (already wired in!) ---------- */
static i64 setup_usb_ncm(void) {
    m_mkdirat(AT_FDCWD, GADGET, 0755);
    write_file(GADGET "/idVendor",  "0x1d6b\n");
    write_file(GADGET "/idProduct", "0x0104\n");
    write_file(GADGET "/bcdDevice", "0x0100\n");
    write_file(GADGET "/bcdUSB",    "0x0200\n");

    m_mkdirat(AT_FDCWD, GADGET "/strings/0x409", 0755);
    write_file(GADGET "/strings/0x409/serialnumber", "PEAKOS-0001\n");
    write_file(GADGET "/strings/0x409/manufacturer", "PeakOS\n");
    write_file(GADGET "/strings/0x409/product",      "PEAK OS\n");

    m_mkdirat(AT_FDCWD, GADGET "/functions/ncm.usb0", 0755);
    write_file(GADGET "/functions/ncm.usb0/dev_addr",  "02:11:22:33:44:55\n");
    write_file(GADGET "/functions/ncm.usb0/host_addr", "02:11:22:33:44:56\n");

    m_mkdirat(AT_FDCWD, GADGET "/configs/c.1", 0755);
    m_mkdirat(AT_FDCWD, GADGET "/configs/c.1/strings/0x409", 0755);
    write_file(GADGET "/configs/c.1/strings/0x409/configuration", "NCM\n");
    write_file(GADGET "/configs/c.1/MaxPower", "250\n");

    m_symlinkat(GADGET "/functions/ncm.usb0", AT_FDCWD,
                GADGET "/configs/c.1/ncm.usb0");

    /* Lab 4.5: Composite HID Keyboard right alongside NCM Ethernet! */
    m_mkdirat(AT_FDCWD, GADGET "/functions/hid.usb0", 0755);
    write_file(GADGET "/functions/hid.usb0/protocol", "1\n");
    write_file(GADGET "/functions/hid.usb0/subclass", "1\n");
    write_file(GADGET "/functions/hid.usb0/report_length", "8\n");
    write_bytes(GADGET "/functions/hid.usb0/report_desc", g_kbd_report_desc, sizeof(g_kbd_report_desc));
    m_symlinkat(GADGET "/functions/hid.usb0", AT_FDCWD,
                GADGET "/configs/c.1/hid.usb0");

    /* Lab 4.6: 16 MiB Virtual USB Flash Drive in tmpfs RAM! */
    i64 dfd = m_openat(AT_FDCWD, "/tmp/disk.img", O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (dfd >= 0) {
        sys2(SYS_ftruncate, dfd, 16LL * 1024 * 1024);
        m_close((int)dfd);
    }
    m_mkdirat(AT_FDCWD, GADGET "/functions/mass_storage.usb0", 0755);
    write_file(GADGET "/functions/mass_storage.usb0/lun.0/removable", "1\n");
    write_file(GADGET "/functions/mass_storage.usb0/lun.0/file", "/tmp/disk.img\n");
    m_symlinkat(GADGET "/functions/mass_storage.usb0", AT_FDCWD,
                GADGET "/configs/c.1/mass_storage.usb0");

    return write_file(GADGET "/UDC", "a600000.dwc3\n");
}

static int net_if_config(const char *ifname, u32 ip, u32 mask) {
    i64 s = sys3(SYS_socket, AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return -1;
    struct ifreq_k ifr;
    m_memset(&ifr, 0, sizeof(ifr));
    m_memcpy(ifr.ifr_name, ifname, m_strlen(ifname));

    ifr.ifr_u.addr.sin_family = AF_INET;
    ifr.ifr_u.addr.sin_addr = ip;
    m_ioctl((int)s, SIOCSIFADDR, (u64)&ifr);

    ifr.ifr_u.addr.sin_family = AF_INET;
    ifr.ifr_u.addr.sin_addr = mask;
    m_ioctl((int)s, SIOCSIFNETMASK, (u64)&ifr);

    m_memset(&ifr.ifr_u, 0, sizeof(ifr.ifr_u));
    ifr.ifr_u.flags = IFF_UP | IFF_RUNNING;
    m_ioctl((int)s, SIOCSIFFLAGS, (u64)&ifr);
    m_close((int)s);
    return 0;
}

static void start_hid_watcher(void) {
    if (m_clone(SIGCHLD, 0, 0, 0, 0) != 0) return;

    /* Background child: watch UDC state for (!configured -> "configured") edge! */
    int prev_cfg = 0;
    char st_buf[32];
    for (;;) {
        int is_cfg = 0;
        i64 fd = m_openat(AT_FDCWD, "/sys/class/udc/a600000.dwc3/state", O_RDONLY, 0);
        if (fd >= 0) {
            i64 n = m_read((int)fd, st_buf, sizeof(st_buf) - 1);
            m_close((int)fd);
            if (n > 0) {
                st_buf[n] = '\0';
                is_cfg = (m_strncmp(st_buf, "configured", 10) == 0);
            }
        }
        if (is_cfg && !prev_cfg) {
            i64 p = m_clone(SIGCHLD, 0, 0, 0, 0);
            if (p == 0) {
                char *argv[] = { "/bin/hid_party", NULL };
                char *envp[] = { NULL };
                m_execve("/bin/hid_party", argv, envp);
                m_exit(127);
            } else if (p > 0) {
                int st = 0;
                m_wait4((int)p, &st, 0, NULL);
            }
        }
        prev_cfg = is_cfg;
        sleep_ms(250);
    }
}

static int wait_for_iface(const char *sys_path) {
    for (int i = 0; i < 50; i++) {
        i64 fd = m_openat(AT_FDCWD, sys_path, O_RDONLY | O_DIRECTORY, 0);
        if (fd >= 0) { m_close((int)fd); return 0; }
        sleep_ms(100);
    }
    return -1;
}

/* ---------- Helper utilities for shell commands ---------- */
static int send_all(int fd, const char *buf, usize len) {
	usize sent = 0;
	while (sent < len) {
		i64 n = m_write(fd, buf + sent, len - sent);
		if (n <= 0) return -1;
		sent += (usize)n;
	}
	return 0;
}


static void dump_path(int cfd, const char *path) {
    i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
    if (fd < 0) {
        m_printf(cfd, "open %s failed: %ld\n", path, fd);
        return;
    }
    i64 n;
  	while ((n = m_read((int)fd, g_file_buf, sizeof(g_file_buf))) > 0) {
        if (send_all(cfd, g_file_buf, (usize)n) < 0) break;
    }
    m_close((int)fd);
}

static void cmd_ls(int cfd, const char *path) {
    i64 fd = m_openat(AT_FDCWD, path, O_RDONLY | O_DIRECTORY, 0);
    if (fd < 0) { m_printf(cfd, "ls %s failed: %ld\n", path, fd); return; }
    u8 buf[2048];
    for (;;) {
        i64 n = m_getdents64((int)fd, buf, sizeof(buf));
        if (n <= 0) break;
        for (i64 off = 0; off < n; ) {
            struct linux_dirent64 *d = (struct linux_dirent64 *)(buf + off);
            off += d->d_reclen;
            if (d->d_name[0] == '.' &&
                (d->d_name[1] == '\0' || (d->d_name[1] == '.' && d->d_name[2] == '\0')))
                continue;
            m_printf(cfd, "%s%s\n", d->d_name, (d->d_type == DT_DIR) ? "/" : "");
        }
    }
    m_close((int)fd);
}

static void cmd_ps(int cfd) {
    i64 fd = m_openat(AT_FDCWD, "/proc", O_RDONLY | O_DIRECTORY, 0);
    if (fd < 0) return;
    u8 buf[2048];
    for (;;) {
        i64 n = m_getdents64((int)fd, buf, sizeof(buf));
        if (n <= 0) break;
        for (i64 off = 0; off < n; ) {
            struct linux_dirent64 *d = (struct linux_dirent64 *)(buf + off);
            off += d->d_reclen;
            if (d->d_name[0] < '0' || d->d_name[0] > '9') continue;
            char p[64], comm[64];
            usize nl = m_strlen(d->d_name);
            m_memcpy(p, "/proc/", 6);
            m_memcpy(p + 6, d->d_name, nl);
            m_memcpy(p + 6 + nl, "/comm", 6);
            i64 cfd2 = m_openat(AT_FDCWD, p, O_RDONLY, 0);
            if (cfd2 >= 0) {
                i64 r = m_read((int)cfd2, comm, sizeof(comm) - 1);
                m_close((int)cfd2);
                if (r > 0) {
                    comm[r] = '\0';
                    if (comm[r - 1] == '\n') comm[r - 1] = '\0';
                    m_printf(cfd, "%s  %s\n", d->d_name, comm);
                }
            }
        }
    }
    m_close((int)fd);
}

static void cmd_put(int cfd, const char *path, u64 size) {
    i64 fd = m_openat(AT_FDCWD, path, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (fd < 0) { m_printf(cfd, "put open failed: %ld\n", fd); return; }
    m_printf(cfd, "READY %lu\n", size);
    u64 got = 0;
    while (got < size) {
        usize want = (size - got > sizeof(g_file_buf)) ? sizeof(g_file_buf) : (usize)(size - got);
        i64 n = m_read(cfd, g_file_buf, want);
        if (n <= 0) break;
        m_write((int)fd, g_file_buf, (usize)n);
        got += (u64)n;
    }
    sys2(SYS_fchmod, fd, 0755);
    m_close((int)fd);
    m_printf(cfd, "OK wrote %lu/%lu bytes to %s\n", got, size, path);
}

/* TODO 2: Read the live kernel printk ring buffer and send it to `cfd`!
 *         Hint:
         i64 n = sys3(SYS_syslog, SYSLOG_ACTION_READ_ALL, (i64)g_klog_buf, sizeof(g_klog_buf));
         if (n > 0) send_all(cfd, g_klog_buf, (usize)n);
         else       m_printf(cfd, "syslog failed: %ld\n", n);
 */
static void cmd_dmesg(int cfd) {
	i64 n = sys3(SYS_syslog, SYSLOG_ACTION_READ_ALL, (i64)g_klog_buf, sizeof(g_klog_buf));
	if (n > 0){
		send_all(cfd, g_klog_buf, (usize)n);
	} else m_printf(cfd, "syslog failed: %ld\n", n);
}

/* TODO 3: Clone a child, redirect stdout (1) & stderr (2) onto `cfd` via SYS_dup3,
run `path` with m_execve(path, argv, envp), and reap it in the parent with m_wait4!
Hint:
  - i64 pid = m_clone(SIGCHLD, 0, 0, 0, 0);
  - If pid == 0 (child):
      sys3(SYS_dup3, cfd, 1, 0);
      sys3(SYS_dup3, cfd, 2, 0);
      char *argv[] = { (char *)path, NULL };
      char *envp[] = { NULL };
      m_execve(path, argv, envp);
      m_printf(cfd, "execve %s failed\n", path);
      m_exit(127);
  - If pid > 0 (parent):
      int st = 0;
      m_wait4((int)pid, &st, 0, NULL);
      m_printf(cfd, "[exit code=%d sig=%d]\n", (st >> 8) & 0xff, st & 0x7f);
 */
static void cmd_exec(int cfd, const char *path) {
	i64 pid = m_clone(SIGCHLD, 0, 0, 0, 0);
	if (pid == 0){
		sys3(SYS_dup3, cfd, 0, 0);
		sys3(SYS_dup3, cfd, 1, 0);
		sys3(SYS_dup3, cfd, 2, 0);
		char *argv[] = { (char *)path, NULL };
		char *envp[] = { "PATH=/bin:/sbin:/usr/bin:/usr/sbin", "HOME=/root", "TERM=xterm", NULL };
		m_execve(path, argv, envp);
		m_printf(cfd, "execve %s failed\n", path);
		m_exit(127);
	} else if (pid > 0) {
		int st = 0;
		m_wait4((int)pid, &st, 0, NULL);
		m_printf(cfd, "[exit code=%d sig=%d]\n", (st >> 8) & 0xff, st & 0x7f);
	}
}

/* TODO 4: Create a TCP listening socket bound to 0.0.0.0:<port> and return its fd!
 *         Steps:
            1. i64 lfd = sys3(SYS_socket, AF_INET, SOCK_STREAM, 0); if (lfd < 0) return -1;
            2. int one = 1;
               sys5(SYS_setsockopt, lfd, SOL_SOCKET, SO_REUSEADDR, (i64)&one, sizeof(one));
            3. struct sockaddr_in_k addr; m_memset(&addr, 0, sizeof(addr));
               addr.sin_family = AF_INET;
               addr.sin_port   = htons16(port);
               addr.sin_addr   = ip4_be(0, 0, 0, 0);   // INADDR_ANY!         
            4. if (sys3(SYS_bind, lfd, (i64)&addr, sizeof(addr)) < 0) { m_close((int)lfd); return -1; }
            5. if (sys2(SYS_listen, lfd, 4) < 0) { m_close((int)lfd); return -1; }
            6. return (int)lfd;
 */
static int start_tcp_server(u16 port) {
	i64 lfd = sys3(SYS_socket, AF_INET, SOCK_STREAM, 0); if (lfd < 0) return -1;
	int one = 1;
	sys5(SYS_setsockopt, lfd, SOL_SOCKET, SO_REUSEADDR, (i64)&one, sizeof(one));
	struct sockaddr_in_k addr; m_memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port   = htons16(port);
	addr.sin_addr   = ip4_be(0, 0, 0, 0);   // INADDR_ANY!        
    if (sys3(SYS_bind, lfd, (i64)&addr, sizeof(addr)) < 0) { m_close((int)lfd); return -1; }
    if (sys2(SYS_listen, lfd, 4) < 0) { m_close((int)lfd); return -1; }
	return (int)lfd;
}

/* Read one command line (strips trailing '\r' and '\n'). Returns -1 on EOF. */
static int read_line(int fd, char *out, usize cap) {
    usize i = 0;
    while (i + 1 < cap) {
        char c;
        i64 n = m_read(fd, &c, 1);
        if (n <= 0) return (i > 0) ? (int)i : -1;
        if (c == '\n') break;
        if (c != '\r') out[i++] = c;
    }
    out[i] = '\0';
    return (int)i;
}

static void handle_client(int cfd) {
    char line[512];
    m_printf(cfd, "=== PEAK OS v0.3 TCP Shell (PID 1, zero libc!) ===\n");
    m_printf(cfd, "Type 'help' for commands.\n");

    for (;;) {
        m_printf(cfd, "peakos> ");
        if (read_line(cfd, line, sizeof(line)) < 0) break;
        if (line[0] == '\0') continue;

        if (m_strcmp(line, "help") == 0) {
            m_printf(cfd,
                "help | uname | ps | ls <dir> | cat <file> | write <file> <text>\n"
                "dmesg | mem | cpu | temp | put <path> <len> | exec <path> | sh\n"
                "reboot | poweroff | bootloader | panic | quit\n");
        } else if (m_strcmp(line, "sh") == 0) {
            cmd_exec(cfd, "/bin/sh");
        } else if (m_strcmp(line, "quit") == 0 || m_strcmp(line, "exit") == 0) {
            break;
        } else if (m_strcmp(line, "uname") == 0) {
            dump_path(cfd, "/proc/version");
        } else if (m_strcmp(line, "ps") == 0) {
            cmd_ps(cfd);
        } else if (m_strcmp(line, "dmesg") == 0) {
            cmd_dmesg(cfd);
        } else if (m_strcmp(line, "mem") == 0) {
            dump_path(cfd, "/proc/meminfo");
        } else if (m_strcmp(line, "cpu") == 0) {
            dump_path(cfd, "/proc/cpuinfo");
        } else if (m_strcmp(line, "temp") == 0) {
            dump_path(cfd, "/sys/class/power_supply/battery/temp");
        } else if (m_strncmp(line, "ls ", 3) == 0) {
            cmd_ls(cfd, line + 3);
        } else if (m_strcmp(line, "ls") == 0) {
            cmd_ls(cfd, "/");
        } else if (m_strncmp(line, "cat ", 4) == 0) {
            dump_path(cfd, line + 4);
        } else if (m_strncmp(line, "write ", 6) == 0) {
            char *path = line + 6;
            char *sp = path;
            while (*sp && *sp != ' ') sp++;
            if (*sp == ' ') {
                *sp++ = '\0';
                i64 r = write_file(path, sp);
                m_printf(cfd, "wrote %ld bytes\n", r);
            } else {
                m_printf(cfd, "usage: write <path> <text>\n");
            }
        } else if (m_strncmp(line, "put ", 4) == 0) {
            char *path = line + 4;
            char *sp = path;
            while (*sp && *sp != ' ') sp++;
            if (*sp == ' ') {
                *sp++ = '\0';
                cmd_put(cfd, path, m_atou64(sp));
            } else {
                m_printf(cfd, "usage: put <path> <len>\n");
            }
        } else if (m_strncmp(line, "exec ", 5) == 0) {
            cmd_exec(cfd, line + 5);
        } else if (m_strcmp(line, "reboot") == 0) {
            m_printf(cfd, "Rebooting...\n");
            sys0(SYS_sync);
            m_reboot(LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_RESTART, NULL);
        } else if (m_strcmp(line, "poweroff") == 0) {
            m_printf(cfd, "Powering off...\n");
            sys0(SYS_sync);
            m_reboot(LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2, LINUX_REBOOT_CMD_POWER_OFF, NULL);
        } else if (m_strcmp(line, "panic") == 0) {
            m_printf(cfd, "Triggering PID 1 panic (back to LineageOS in ~5s)...\n");
            *(volatile int *)0 = 42;
		} else if (m_strcmp(line, "bootloader") == 0) {
			m_printf(cfd, "Rebooting straight into fastboot bootloader...\n");
			sys0(SYS_sync);
			m_reboot(LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
			LINUX_REBOOT_CMD_RESTART2, (void *)"bootloader");
        } else {
            m_printf(cfd, "unknown command: %s (try 'help')\n", line);
        }
    }
}

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;

    m_mkdirat(AT_FDCWD, "/proc", 0755);
    m_mkdirat(AT_FDCWD, "/sys",  0755);
    m_mkdirat(AT_FDCWD, "/dev",  0755);
    m_mkdirat(AT_FDCWD, "/tmp",  0777);

    m_mount("proc",  "/proc", "proc",  MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
    m_mount("sysfs", "/sys",  "sysfs", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
    m_mount("tmpfs", "/tmp",  "tmpfs", MS_NOSUID | MS_NODEV, NULL);

    m_mkdirat(AT_FDCWD, "/sys/kernel/config", 0755);
    m_mount("none", "/sys/kernel/config", "configfs", 0, NULL);

    /* Ensure basic /dev nodes exist for any uploaded binary */
    m_mknodat(AT_FDCWD, "/dev/null", S_IFCHR | 0666, (3ULL) | (1ULL << 8));
    m_mknodat(AT_FDCWD, "/dev/zero", S_IFCHR | 0666, (5ULL) | (1ULL << 8));
    m_mknodat(AT_FDCWD, "/dev/kmsg", S_IFCHR | 0600, (11ULL) | (1ULL << 8));

    blink_n(1, 120, 120);
    if (setup_usb_ncm() < 0) {
        for (;;) blink_n(1, 50, 50);
    }
    blink_n(2, 120, 120);

    net_if_config("lo", ip4_be(127, 0, 0, 1), ip4_be(255, 0, 0, 0));
    create_hidg0_node();
    /* start_hid_watcher();  -- disabled for Lab 4.6 so terminal stays calm! */
    if (wait_for_iface("/sys/class/net/usb0") != 0 ||
        net_if_config("usb0", ip4_be(10, 0, 0, 1), ip4_be(255, 255, 255, 0)) != 0) {
        for (;;) { blink_n(2, 60, 60); sleep_ms(400); }
    }
    blink_n(3, 100, 100);

    int lfd = start_tcp_server(1337);
    if (lfd < 0) {
        for (;;) { blink_n(3, 60, 60); sleep_ms(400); }
    }
    blink_n(4, 100, 100);

    /* Accept clients forever! (One at a time; disconnects loop right back!) */
    for (;;) {
        i64 cfd = sys4(SYS_accept4, lfd, 0, 0, 0);
        if (cfd < 0) { sleep_ms(100); continue; }
        handle_client((int)cfd);
        m_close((int)cfd);
    }
}

MINILIB_START(app_main)
