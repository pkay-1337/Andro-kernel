/*
 * Lab 3.3 — devscan.c: Minimal pure-C udevd / ueventd (zero libc!)
 *
 * Why? Because CONFIG_DEVTMPFS=n on sweetin's prebuilt 4.14 kernel!
 * Walks /sys/devices (DT_DIR only — never follows DT_LNK symlink cycles!),
 * parses "<dir>/dev" (MAJOR:MINOR) + "<dir>/uevent" (DEVNAME=...), and
 * creates /dev/<DEVNAME> nodes with mknodat().
 *
 * Safe by default:
 *   ./devscan            -> DRY-RUN (prints every node, touches NOTHING!)
 *   ./devscan --apply    -> creates /dev/ * nodes (use inside SweetOS PID 1!)
 *
 * Compile (clean — no -no-pie!):
 *   clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
 *         -fno-stack-protector -fno-pie -static -O2 -Wall -Wextra \
 *         -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
 *         devscan.c -o devscan
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

#define MAX_PATH 512

static int g_apply = 0;
static int g_count = 0;
static int g_created = 0;
static int g_blk = 0;
static int g_chr = 0;

/* Linux ARM64 dev_t encoding (from include/linux/kdev_t.h -> new_encode_dev) */
static inline u64 makedev_new(u64 maj, u64 min) {
    return (min & 0xffULL)
         | ((maj & 0xfffULL) << 8)
         | ((min & ~0xffULL) << 12)
         | ((maj & ~0xfffULL) << 32);
}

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

/* TODO 1: Return 1 if `needle` appears anywhere inside `haystack`, else 0.
 *         (We use this to check if `dir` contains "/block/" -> S_IFBLK vs S_IFCHR!)
 */
static int contains_str(const char *haystack, const char *needle) {
	if (!haystack || !needle) return 0;
	u32 n_len = m_strlen(needle);
	u32 h_len = m_strlen(haystack);
	if (n_len > h_len) return 0;
	for (u32 i = 0; i <= h_len - n_len; i++){
		i32 r = m_strncmp(&haystack[i], needle, n_len);
		if (r == 0) return 1;
	}
    return 0;
}

/* TODO 2: Parse ASCII "MAJOR:MINOR\n" (e.g., "226:0\n") into *maj and *min.
 *         Return 0 on success, -1 if ':' is missing or format is invalid.
 *         Hint: walk digits for *maj, verify *p == ':', advance p, walk digits for *min!
 */
static int parse_maj_min(const char *buf, u64 *maj, u64 *min) {
	*maj = 0; *min = 0;
	int saw_colon = 0;
	u32 l = m_strlen(buf);
	u32 i = 0;
	for (; i < l; i++){
		if (buf[i] >= (char) '0' && buf[i] <= (char) '9'){
			*maj = *maj * 10 + (u64)(buf[i] - '0');
		} else if (buf[i] == ':'){
			saw_colon = 1;
			break;
		} else {
			return -1;
		}
	}
	if (!saw_colon) return -1;
	i++;
	for (; i < l; i++){
		if (buf[i] >= '0' && buf[i] <= '9'){
			*min = *min * 10 + (u64)(buf[i] - '0');
		} else if (buf[i] == '\n'){
			break;
		} else {
			return -1;
		}
	}
    return 0;
}

/* TODO 3: Read "<dir>/uevent" and extract the value after "DEVNAME=" up to '\n' into out.
 *         Return 0 if found, -1 if missing or open/read failed.
 *         Hint: scan line-by-line checking m_strncmp(line, "DEVNAME=", 8) == 0!
 */
static int parse_devname(const char *dir, char *out, usize out_cap) {
	if (!dir || !out) return -1;
	char path[512] = {0};
	if (path_join(path, sizeof(path), dir, "uevent") == -1) return -1;
	char buf[512];
	i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
	if(fd < 0) return -1;
	i64 n = m_read(fd, buf, sizeof(buf)-1);
	m_close(fd);

	if(n < 0) return -1;
	buf[n] = '\0';

	char *p = buf;
	while (*p){
		if (m_strncmp(p, "DEVNAME=", 8) == 0) {
			p += 8;  /* jump right onto "dri/card0" */
			usize i = 0;
			while (*p && *p != '\n' && i + 1 < out_cap) {
				out[i++] = *p++;
			}
			out[i] = '\0';
			return (i > 0) ? 0 : -1;
		}
		while (*p && *p != '\n') p++;
		if (*p == '\n') p++;
	}
    return -1;
}

/* TODO 4: Create missing parent directories for a path like "/dev/dri/card0"
 *         (creates "/dev", then "/dev/dri" — ignores -EEXIST!).
 *         Hint: copy path to a temp buf; loop over indices starting after '/',
 *               temporarily replace '/' with '\0', call m_mkdirat(AT_FDCWD, tmp, 0755),
 *               and restore '/'!
 */
static void mkdir_parents(const char *full_path) {
	char tmp[512];
	const char *p = full_path;
	int i = 0;
	while(*p) {
		tmp[i] = *p;
		p++;
		i++;
	}
	tmp[i] = '\0';
	for (char *q = tmp + 1; *q; q++) {
		if (*q == '/') {
			*q = '\0';
			m_mkdirat(AT_FDCWD, tmp, 0755);
			*q = '/';
		}
    }
}

/* TODO 5: Handle one device directory containing a "dev" file:
 *   1. Open "<dir>/dev" (O_RDONLY), read into small buf, NUL-terminate, close.
 *   2. Parse maj/min using parse_maj_min().
 *   3. Call parse_devname(dir, devname, sizeof(devname)).
 *      (If missing, skip it — or fall back to folder name after last '/'.)
 *   4. Decide is_blk = contains_str(dir, "/block/").
 *   5. Build full = "/dev/" + devname (if is_blk and devname doesn't start with "block/",
 *      notice we print it clearly — we'll see what real sweetin uevents say!).
 *   6. Increment g_count and g_blk or g_chr.
 *   7. If g_apply == 0 (dry-run):
 *        m_printf(1, "%c %lu:%lu  %s  (from %s)\n", is_blk ? 'b' : 'c', maj, min, full, dir);
 *      Else (--apply):
 *        mkdir_parents(full);
 *        if (m_mknodat(AT_FDCWD, full, (is_blk ? S_IFBLK : S_IFCHR) | 0600,
 *                      makedev_new(maj, min)) == 0) g_created++;
 */
static void handle_device(const char *dir) {
	char path[512] = {0};
	if (path_join(path, sizeof(path), dir, "dev") == -1) return;
	char buf[512];
	i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
	if (fd < 0) return;
	i64 n = m_read(fd, buf, sizeof(buf)-1);
	m_close(fd);
	buf[n] = '\0';
	u64 maj = 0, min = 0;
	if (parse_maj_min(buf, &maj, &min) != 0) return;
	char devname[100];
	if(parse_devname(dir, devname, 100) != 0) return ;
	i32 is_blk = contains_str(dir, "/block/");
    char full[MAX_PATH];
    if (path_join(full, sizeof(full), "/dev", devname) != 0) return;
	g_count++;
    if (is_blk) g_blk++;
    else        g_chr++;

	if (g_apply == 0){
		m_printf(1, "%c %lu:%lu  %s  (from %s)\n", is_blk ? 'b' : 'c', maj, min, full, dir);
	}else if (g_apply == 1){
		mkdir_parents(full);
		u32 type = is_blk ? S_IFBLK : S_IFCHR;
		if (m_mknodat(AT_FDCWD, full, type | 0600, makedev_new(maj, min)) == 0) {
		    g_created++;
		}
	}


}

static void walk_sys(const char *dir, int depth) {
    if (depth > 16) return;

    i64 fd = m_openat(AT_FDCWD, dir, O_RDONLY | O_DIRECTORY, 0);
    if (fd < 0) return;

    u8 buf[2048];
    char child[MAX_PATH];

    for (;;) {
        i64 n = m_getdents64((int)fd, buf, sizeof(buf));
        if (n <= 0) break;

        for (i64 off = 0; off < n; ) {
            struct linux_dirent64 *d = (struct linux_dirent64 *)(buf + off);
            off += d->d_reclen;

            /* Skip "." and ".." */
            if (d->d_name[0] == '.' &&
                (d->d_name[1] == '\0' || (d->d_name[1] == '.' && d->d_name[2] == '\0'))) {
                continue;
            }

            if (d->d_type == DT_DIR) {
                if (path_join(child, sizeof(child), dir, d->d_name) == 0) {
                    walk_sys(child, depth + 1);
                }
            } else if (m_strcmp(d->d_name, "dev") == 0) {
                /* Wait: also check d->d_type != DT_DIR (already guaranteed!) and != DT_LNK! */
                if (d->d_type == DT_REG) {
                    handle_device(dir);
                }
            }
        }
    }
    m_close((int)fd);
}

int app_main(int argc, char **argv, char **envp) {
    (void)envp;

    if (argc >= 2 && m_strcmp(argv[1], "--apply") == 0) {
        g_apply = 1;
    }

    walk_sys("/sys/devices", 0);

    m_printf(1, "devscan done: total=%d  char=%d  block=%d  created=%d  mode=%s\n",
             g_count, g_chr, g_blk, g_created, g_apply ? "apply" : "dry-run");
    return 0;
}

MINILIB_START(app_main)
