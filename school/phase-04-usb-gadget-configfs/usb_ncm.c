/*
 * Lab 4.1 — usb_ncm.c: SweetOS v0.2 PID 1 with USB CDC-NCM Ethernet (10.0.0.1/24)!
 *
 * Pure freestanding ARM64 C (zero libc, zero Android!).
 * Builds a USB CDC-NCM gadget in /sys/kernel/config, binds it to a600000.dwc3,
 * configures usb0 = 10.0.0.1/24 via raw socket ioctl(), and blinks a heartbeat!
 *
 * Torch status codes (since ramoops wipes on cold reset):
 *   1 blink  = /proc, /sys, /sys/kernel/config (configfs) mounted
 *   2 blinks = usb_gadget/sweetos + ncm.usb0 + symlink created
 *   3 blinks = UDC ("a600000.dwc3") bound! (laptop should see 1d6b:0104!)
 *   4 blinks = usb0 configured at 10.0.0.1/24 and UP!
 *   steady 1 tiny blink every 2s = alive, ping 10.0.0.1!
 *   rapid flashing = UDC write failed!
 *
 * Compile:
   clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
         -fno-stack-protector -fno-pie -static -O2 -Wall -Wextra \
         -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
         usb_ncm.c -o usb_ncm
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

#define MS_NOSUID        2
#define MS_NODEV         4
#define MS_NOEXEC        8

/* Verified from /usr/include/linux/sockios.h & /usr/include/linux/if.h */
#define AF_INET          2
#define SOCK_DGRAM       2
#define IFF_UP           0x1
#define IFF_RUNNING      0x40
#define SIOCSIFFLAGS     0x8914
#define SIOCSIFADDR      0x8916
#define SIOCSIFNETMASK   0x891c

/* Verified: sizeof(sockaddr_in_k) == 16, sizeof(ifreq_k) == 40 on ARM64 Linux */
struct sockaddr_in_k {
    u16 sin_family;
    u16 sin_port;
    u32 sin_addr;       /* network byte order (big-endian bytes in RAM)! */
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

#define GADGET "/sys/kernel/config/usb_gadget/sweetos"

static void sleep_ms(i64 ms) {
    struct m_timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    m_nanosleep(&ts, NULL);
}

/* TODO 1: Open `path` with O_WRONLY (0), write `val` (m_strlen(val) bytes), close fd.
 *         Return the number of bytes written (or negative -errno if open/write failed!).
 */
static i64 write_file(const char *path, const char *val) {
	i64 fd = m_openat(AT_FDCWD, path, O_WRONLY, 0);
	if (fd < 0) return fd;
	i64 n = m_write(fd, val, m_strlen(val));
	m_close(fd);
    return n;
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
    sleep_ms(500);
}

/* TODO 2: Pack IPv4 dotted quad (a, b, c, d) into network byte order (big-endian wire bytes)
 *         inside a little-endian ARM64 u32.
 *         Verify mentally: ip4_be(10, 0, 0, 1) must equal 0x0100000a!
 */
static inline u32 ip4_be(u8 a, u8 b, u8 c, u8 d) {
    return (u32)a | ((u32)b << 8) | ((u32)c << 16) | ((u32)d << 24);
}

/* TODO 3: Build the CDC-NCM gadget in configfs and bind to "a600000.dwc3"!
 *         Return > 0 on UDC bind success, < 0 on UDC write error.
 *
 *         Steps:
 *           1. mkdir GADGET (0755)
 *           2. write idVendor="0x1d6b\n", idProduct="0x0104\n",
 *                    bcdDevice="0x0100\n", bcdUSB="0x0200\n"
 *           3. mkdir GADGET "/strings/0x409" (0755)
 *              write serialnumber="SWEETOS-0001\n", manufacturer="SweetOS\n",
 *                    product="Sweetin Minimal OS\n"
 *           4. mkdir GADGET "/functions/ncm.usb0" (0755)
 *              write dev_addr="02:11:22:33:44:55\n", host_addr="02:11:22:33:44:56\n"
 *           5. mkdir GADGET "/configs/c.1" (0755)
 *              mkdir GADGET "/configs/c.1/strings/0x409" (0755)
 *              write configuration="NCM\n", MaxPower="250\n"
 *           6. m_symlinkat(GADGET "/functions/ncm.usb0", AT_FDCWD,
 *                          GADGET "/configs/c.1/ncm.usb0");
 *           7. blink_n(2, 120, 120);
 *           8. return write_file(GADGET "/UDC", "a600000.dwc3\n");
 */

/* Join "a" + "/" + "b" safely into dst (returns 0 on ok, -1 if too long). */
static int path_join(char *dst, usize cap, const char *a, const char *b) {
    usize la = m_strlen(a);
    usize lb = m_strlen(b);
    if (la + 1 + lb + 1 > cap) return -1;
    m_memcpy(dst, a, la);
    dst[la] = '/';
    m_memcpy(dst + la + 1, b, lb + 1); /* includes '\0' */
    return 0;
}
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
    write_file(GADGET "/configs/c.1/MaxPower", "250\n");  /* lives in configs/c.1/, NOT strings/! */

    m_symlinkat(GADGET "/functions/ncm.usb0", AT_FDCWD,
                GADGET "/configs/c.1/ncm.usb0");
    blink_n(2, 120, 120);
    return write_file(GADGET "/UDC", "a600000.dwc3\n");
}

/* TODO 4: Configure network interface `ifname` (e.g., "usb0") with IP & netmask and set it UP!
 *         Steps:
 *           1. i64 s = sys3(SYS_socket, AF_INET, SOCK_DGRAM, 0); if (s < 0) return -1;
 *           2. struct ifreq_k ifr; m_memset(&ifr, 0, sizeof(ifr));
 *              m_memcpy(ifr.ifr_name, ifname, m_strlen(ifname));
 *           3. SIOCSIFADDR:    sin_family=AF_INET, sin_addr=ip   -> m_ioctl((int)s, SIOCSIFADDR, (u64)&ifr)
 *           4. SIOCSIFNETMASK: sin_family=AF_INET, sin_addr=mask -> m_ioctl((int)s, SIOCSIFNETMASK, (u64)&ifr)
 *           5. SIOCSIFFLAGS:   m_memset(&ifr.ifr_u, 0, sizeof(ifr.ifr_u));
 *                              ifr.ifr_u.flags = IFF_UP | IFF_RUNNING;
 *                              -> m_ioctl((int)s, SIOCSIFFLAGS, (u64)&ifr)
 *           6. m_close((int)s); return 0;
 */
static int net_if_config(const char *ifname, u32 ip, u32 mask) {
	i64 s = sys3(SYS_socket, AF_INET, SOCK_DGRAM, 0); if (s < 0) return -1;
	struct ifreq_k ifr; m_memset(&ifr, 0, sizeof(ifr));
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
	m_close((int)s); return 0;
}

/* Wait up to ~5s for /sys/class/net/usb0 to appear after binding UDC. */
static int wait_for_iface(const char *sys_path) {
    for (int i = 0; i < 50; i++) {
        i64 fd = m_openat(AT_FDCWD, sys_path, O_RDONLY | O_DIRECTORY, 0);
        if (fd >= 0) {
            m_close((int)fd);
            return 0;
        }
        sleep_ms(100);
    }
    return -1;
}

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;

    /* 1. Mount /proc, /sys, /dev, /tmp, and configfs! */
    m_mkdirat(AT_FDCWD, "/proc", 0755);
    m_mkdirat(AT_FDCWD, "/sys",  0755);
    m_mkdirat(AT_FDCWD, "/dev",  0755);
    m_mkdirat(AT_FDCWD, "/tmp",  0777);

    m_mount("proc",  "/proc", "proc",  MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
    m_mount("sysfs", "/sys",  "sysfs", MS_NOSUID | MS_NODEV | MS_NOEXEC, NULL);
    m_mount("tmpfs", "/tmp",  "tmpfs", MS_NOSUID | MS_NODEV, NULL);

    m_mkdirat(AT_FDCWD, "/sys/kernel/config", 0755);
    m_mount("none", "/sys/kernel/config", "configfs", 0, NULL);
    blink_n(1, 150, 150);

    /* 2. Build & bind USB CDC-NCM gadget */
    if (setup_usb_ncm() < 0) {
        /* Rapid panic-blink so we instantly see UDC bind failed! */
        for (;;) blink_n(1, 50, 50);
    }
    blink_n(3, 120, 120);

    /* 3. Bring up loopback (lo) and wait for usb0 -> set 10.0.0.1/24! */
    net_if_config("lo", ip4_be(127, 0, 0, 1), ip4_be(255, 0, 0, 0));

    if (wait_for_iface("/sys/class/net/usb0") == 0 &&
        net_if_config("usb0", ip4_be(10, 0, 0, 1), ip4_be(255, 255, 255, 0)) == 0) {
        blink_n(4, 100, 100);
    } else {
        /* Double rapid blink forever if usb0 never appeared! */
        for (;;) { blink_n(2, 60, 60); sleep_ms(400); }
    }

    /* 4. Stay alive forever so laptop can enumerate, assign 10.0.0.2/24, and ping! */
    for (;;) {
        blink_n(1, 80, 100);
        sleep_ms(1500);
    }
}

MINILIB_START(app_main)
