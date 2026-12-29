/*
 * Lab 3.4 — procs_lab.c: clone(), Orphans, Zombies ('Z'), SIGCHLD & Child Crash!
 *
 * Pure freestanding C (zero libc!) — runs safely over `adb`!
 * (Because parent is NOT PID 1, crashing a child will NOT panic your phone!)
 *
 * Compile:
   clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
         -fno-stack-protector -fno-pie -static -O2 -Wall -Wextra \
         -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
         procs_lab.c -o procs_lab
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

/* Verified from /usr/include/asm-generic/signal.h & /usr/include/linux/wait.h */
#define SIGKILL   9
#define SIGSEGV  11
#define SIGCHLD  17
#define WNOHANG   1

/* ARM64 Linux kernel UAPI struct sigaction (arch/arm64/include/uapi/asm/signal.h) */
struct k_sigaction {
    void (*sa_handler)(int);
    u64    sa_flags;
    void (*sa_restorer)(void);
    u64    sa_mask;
};

/* Incremented inside SIGCHLD handler! (volatile sig_atomic style — single CPU flag!) */
static volatile int g_sigchld_count = 0;

static void sleep_ms(i64 ms) {
    struct m_timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    m_nanosleep(&ts, NULL);
}

/* Already provided: read /proc/<pid>/stat and print the process state letter (R/S/Z)! */
static void print_proc_state(i64 pid) {
    char path[64], buf[256], num[24];
    usize n = m_utoa((u64)pid, num);
    m_memcpy(path, "/proc/", 6);
    m_memcpy(path + 6, num, n);
    m_memcpy(path + 6 + n, "/stat", 6); /* includes '\0' */

    i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
    if (fd < 0) {
        m_printf(1, "  [stat pid=%ld] gone (already reaped!)\n", pid);
        return;
    }
    i64 r = m_read((int)fd, buf, sizeof(buf) - 1);
    m_close((int)fd);
    if (r <= 0) return;
    buf[r] = '\0';

    /* Format: "1234 (comm) Z 1233 ..." — state char sits 2 bytes after ')'! */
    char *p = buf;
    while (*p && *p != ')') p++;
    if (*p == ')' && p[1] == ' ' && p[2]) {
        m_printf(1, "  [stat pid=%ld] state=%c  raw=%s", pid, p[2], buf);
    }
}

/* Decode packed wait4() status integer (bits 6..0 = signal, bits 15..8 = exit code) */
static void print_status(const char *label, i64 pid, int status) {
    int sig = status & 0x7f;
    if (sig == 0) {
        m_printf(1, "  [%s] reaped pid=%ld  EXITED code=%d  (raw status=0x%x)\n",
                 label, pid, (status >> 8) & 0xff, (unsigned int)status);
    } else {
        m_printf(1, "  [%s] reaped pid=%ld  KILLED by sig=%d  core=%d  (raw status=0x%x)\n",
                 label, pid, sig, (status & 0x80) ? 1 : 0, (unsigned int)status);
    }
}

/* TODO 1: SIGCHLD handler! Just increment g_sigchld_count.
 *         (Never call m_printf inside a signal handler — keep handlers tiny & async-safe!)
 */
static void on_sigchld(int sig) {
	g_sigchld_count++;
}

/* Install our SIGCHLD handler using raw SYS_rt_sigaction(134) (sigsetsize = 8).
 * sa_flags=0 & sa_restorer=NULL makes ARM64 Linux automatically use vDSO sigtramp!
 */
static void install_sigchld(void) {
    struct k_sigaction act;
    act.sa_handler = on_sigchld;
    act.sa_flags = 0;
    act.sa_restorer = NULL;
    act.sa_mask = 0;
    i64 r = sys4(SYS_rt_sigaction, SIGCHLD, (i64)&act, 0, 8);
    m_printf(1, "rt_sigaction(SIGCHLD) returned %ld\n", r);
}

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;

    m_printf(1, "=== SweetOS Lab 3.4: parent pid=%ld ppid=%ld ===\n",
             sys0(SYS_getpid), sys0(SYS_getppid));
    install_sigchld();

    /* --- Demo A: Orphan reparenting! ---
     * TODO 2:
     *   - Call i64 p = m_clone(SIGCHLD, 0, 0, 0, 0);
     *   - If p == 0 (Child 2):
     *       - Spawn a grandchild with i64 gc = m_clone(SIGCHLD, 0, 0, 0, 0);
     *       - If gc == 0 (Grandchild):
     *           print initial getpid()/getppid(), sleep_ms(1200), print NEW getppid(), m_exit(0);
     *       - Else (Child 2 exits immediately, leaving Grandchild orphaned!):
     *           m_printf(1, "  [child2] exiting immediately (leaving gc=%ld orphan!)\n", gc);
     *           m_exit(11);
     *   - Else (Parent):
     *       reap Child 2 with m_wait4((int)p, &st, 0, NULL) and print_status("orphan-parent", p, st);
     */
	/*
	i64 p = m_clone(SIGCHLD, 0, 0, 0, 0);
	if (p == 0) {
		i64 g = m_clone(SIGCHLD, 0, 0, 0, 0);
		if (g == 0) {
			i64 my_pid  = sys0(SYS_getpid);
			i64 my_ppid = sys0(SYS_getppid);
			m_printf(1, "pid : %d\n", my_pid);
			m_printf(1, "ppid : %d\n", my_ppid);
			sleep_ms(1200);
			my_pid  = sys0(SYS_getpid);
			my_ppid = sys0(SYS_getppid);
			m_printf(1, "New pid : %d\n", my_pid);
			m_printf(1, "New ppid : %d\n", my_ppid);
			m_exit(0);
		}else{
			sleep_ms(100);
            m_printf(1, "  [child2] exiting immediately (leaving gc=%ld orphan!)\n", g);
            m_exit(11);
		}
	}else {
		int st;
		m_wait4(p, &st, 0, NULL);
		print_status("orphan-parent", p, st);
	}
*/
    /* --- Demo B: Zombie ('Z') + trying kill -9 on a dead process! ---
     * TODO 3:
     *   - Spawn Child 3 with m_clone(SIGCHLD, 0, 0, 0, 0).
     *   - Child 3 immediately calls m_exit(42);
     *   - Parent sleeps 400ms (do NOT call wait4 yet!).
     *   - Call print_proc_state(p) -> watch state='Z' (ZOMBIE)!
     *   - Call m_kill((int)p, SIGKILL); sleep_ms(200);
     *   - Call print_proc_state(p) -> STILL state='Z'! ("no dying again!")
     *   - Now call m_wait4((int)p, &st, 0, NULL); print_status("zombie", p, st);
     *   - Call print_proc_state(p) -> GONE!
     */
/*
	i64 c3 = m_clone(SIGCHLD, 0, 0, 0, 0);
	if (c3 == 0) m_exit(42);
	sleep_ms(400);
	print_proc_state(c3);
	m_kill(c3, SIGKILL);
	print_proc_state(c3);
	int st;
	m_wait4(c3, &st, 0, NULL);
	print_status("zombie", c3, st);
	print_proc_state(c3);
*/
    /* --- Demo C: Child NULL-pointer crash (parent survives!) ---
     * TODO 4:
     *   - Spawn Child 4 with m_clone(SIGCHLD, 0, 0, 0, 0).
     *   - Child 4 does:  *(volatile int *)0 = 1;  m_exit(99);
     *   - Parent calls m_wait4((int)p, &st, 0, NULL);
     *   - Call print_status("crash-child", p, st) -> KILLED by sig=11 (SIGSEGV)!
     */
	i64 c4 = m_clone(SIGCHLD, 0, 0, 0, 0);
	if (c4 == 0) {
		*(volatile int *)0 = 1;
		m_exit(99);
	}
	int st;
	m_wait4(c4, &st, 0, NULL);
	print_status("crash-child", c4, st);
    /* Wait so orphan grandchild finishes printing its new ppid! */
    sleep_ms(1600);
    m_printf(1, "=== Done! g_sigchld_count=%d (parent survived!) ===\n", g_sigchld_count);
    return 0;
}

MINILIB_START(app_main)
