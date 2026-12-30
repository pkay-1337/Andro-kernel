/*
 * Lab 4.3 — sweetdash.c: PEAK OS Live HTTP/1.1 Telemetry Dashboard (port 8080!)
 *
 * Pure freestanding ARM64 C (zero libc, zero JS, zero nginx, zero Python!).
 * Upload & run straight inside live PEAK OS via:
 *   python3 put_exec.py sweetdash
 * Then open in your laptop browser:
 *   http://10.0.0.1:8080
 *   http://10.0.0.1:8080/api/stats
 *   http://10.0.0.1:8080/stop       (cleanly exits and returns control to sweetsh!)
 *
 * Compile:
clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
      -fno-stack-protector -fno-pie -static -O2 -Wall -Wextra \
      -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
      sweetdash.c -o sweetdash
 */
#include "../phase-01-freestanding-c-syscalls/minilib.h"

#define AF_INET       2
#define SOCK_STREAM   1
#define SOL_SOCKET    1
#define SO_REUSEADDR  2

struct sockaddr_in_k {
    u16 sin_family;
    u16 sin_port;
    u32 sin_addr;
    u8  sin_zero[8];
};

static inline u16 htons16(u16 x) {
    return (u16)(((x & 0x00ffu) << 8) | ((x & 0xff00u) >> 8));
}

static inline u32 ip4_be(u8 a, u8 b, u8 c, u8 d) {
    return (u32)a | ((u32)b << 8) | ((u32)c << 16) | ((u32)d << 24);
}

/* TODO 1: Read a tiny /proc or /sys file into `out` (NUL-terminated), stripping trailing '\n'.
 *         If open/read fails, copy "?" into `out`!
 *         Hint:
i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
if (fd < 0) { out[0] = '?'; out[1] = '\0'; return; }
i64 n = m_read((int)fd, out, cap - 1);
m_close((int)fd);
if (n <= 0) { out[0] = '?'; out[1] = '\0'; return; }
out[n] = '\0';
while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = '\0';
 */
static void read_small(const char *path, char *out, usize cap) {
	i64 fd = m_openat(AT_FDCWD, path, O_RDONLY, 0);
	if (fd < 0) { out[0] = '?'; out[1] = '\0'; return; }
	i64 n = m_read((int)fd, out, cap - 1);
	m_close((int)fd);
	if (n <= 0) { out[0] = '?'; out[1] = '\0'; return; }
	out[n] = '\0';
	while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r')) out[--n] = '\0';
}

static int start_server(u16 port) {
    i64 lfd = sys3(SYS_socket, AF_INET, SOCK_STREAM, 0);
    if (lfd < 0) return -1;
    int one = 1;
    sys5(SYS_setsockopt, lfd, SOL_SOCKET, SO_REUSEADDR, (i64)&one, sizeof(one));
    struct sockaddr_in_k addr;
    m_memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons16(port);
    addr.sin_addr   = ip4_be(0, 0, 0, 0);
    if (sys3(SYS_bind, lfd, (i64)&addr, sizeof(addr)) < 0) { m_close((int)lfd); return -1; }
    if (sys2(SYS_listen, lfd, 8) < 0) { m_close((int)lfd); return -1; }
    return (int)lfd;
}

static void send_html(int cfd) {
    char p0[32], p6[32], cap[16], volt[24], temp[16], up[64], ver[256], mem[512];
    read_small("/sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq", p0, sizeof(p0));
    read_small("/sys/devices/system/cpu/cpufreq/policy6/scaling_cur_freq", p6, sizeof(p6));
    read_small("/sys/class/power_supply/battery/capacity",    cap,  sizeof(cap));
    read_small("/sys/class/power_supply/battery/voltage_now", volt, sizeof(volt));
    read_small("/sys/class/power_supply/battery/temp",        temp, sizeof(temp));
    read_small("/proc/uptime",  up,  sizeof(up));
    read_small("/proc/version", ver, sizeof(ver));
    read_small("/proc/meminfo", mem, sizeof(mem));
    /* Trim meminfo to first ~220 chars so dashboard stays clean! */
    if (m_strlen(mem) > 220) mem[220] = '\0';

    m_printf(cfd,
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html; charset=utf-8\r\n"
        "Connection: close\r\n"
        "\r\n"
        "<!doctype html><html><head>"
        "<meta charset=utf-8>"
        "<meta http-equiv=refresh content=1>"
        "<title>PEAK OS Dashboard</title>"
        "<style>"
        "body{background:#0d1117;color:#c9d1d9;font-family:monospace;max-width:760px;margin:32px auto;padding:0 16px}"
        "h1{color:#58a6ff;margin-bottom:4px} .sub{color:#8b949e;margin-bottom:20px}"
        ".grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-bottom:16px}"
        ".card{background:#161b22;border:1px solid #30363d;border-radius:8px;padding:14px}"
        ".k{color:#8b949e;font-size:12px} .v{color:#3fb950;font-size:20px;margin-top:4px}"
        "pre{background:#161b22;border:1px solid #30363d;border-radius:8px;padding:14px;white-space:pre-wrap;overflow-wrap:anywhere;word-break:break-all}"
        "a{color:#58a6ff;margin-right:16px}"
        "</style></head><body>"
        "<h1>PEAK OS Telemetry</h1>"
        "<div class=sub>Zero Android &middot; Zero libc &middot; Snapdragon 732G &middot; Auto-refresh 1s</div>"
        "<div class=grid>"
        "<div class=card><div class=k>Kryo Silver (policy0, kHz)</div><div class=v>%s</div></div>"
        "<div class=card><div class=k>Kryo Gold (policy6, kHz)</div><div class=v>%s</div></div>"
        "<div class=card><div class=k>Battery (%% / uV / 0.1C)</div><div class=v>%s%% | %s | %s</div></div>"
        "<div class=card><div class=k>Uptime (s)</div><div class=v>%s</div></div>"
        "</div>"
        "<pre><b>Kernel:</b> %s</pre>"
        "<pre><b>Memory:</b>\n%s</pre>"
        "<div><a href=/api/stats>/api/stats (JSON)</a> <a href=/stop>/stop (return to sweetsh)</a></div>"
        "</body></html>\n",
        p0, p6, cap, volt, temp, up, ver, mem);
}

/* TODO 2: Send HTTP/1.1 200 OK JSON response with Content-Type: application/json
 *         and Connection: close, separated by "\r\n\r\n"!
 *         Include policy0_khz, policy6_khz, batt_pct, batt_uv, batt_dC, uptime.
 */
static void send_json(int cfd) {
    char p0[32], p6[32], cap[16], volt[24], temp[16], up[64];
    read_small("/sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq", p0, sizeof(p0));
    read_small("/sys/devices/system/cpu/cpufreq/policy6/scaling_cur_freq", p6, sizeof(p6));
    read_small("/sys/class/power_supply/battery/capacity",    cap,  sizeof(cap));
    read_small("/sys/class/power_supply/battery/voltage_now", volt, sizeof(volt));
    read_small("/sys/class/power_supply/battery/temp",        temp, sizeof(temp));
    read_small("/proc/uptime", up, sizeof(up));
	
	m_printf(cfd,
	"HTTP/1.1 200 OK\r\n"
		"Content-Type: application/json\r\n"
	"Connection: close\r\n\r\n"
	"{\"policy0_khz\":\"%s\",\"policy6_khz\":\"%s\","
	"\"batt_pct\":\"%s\",\"batt_uv\":\"%s\","
	"\"batt_dC\":\"%s\",\"uptime\":\"%s\"}\n",
	p0, p6, cap, volt, temp, up);

}

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;

    int lfd = start_server(8080);
    if (lfd < 0) {
        m_printf(1, "sweetdash: bind :8080 failed\n");
        return 1;
    }
    m_printf(1, "sweetdash listening on http://10.0.0.1:8080 (open /stop to exit)\n");

    char req[1024];
    for (;;) {
        i64 cfd = sys4(SYS_accept4, lfd, 0, 0, 0);
        if (cfd < 0) continue;

        i64 n = m_read((int)cfd, req, sizeof(req) - 1);
        if (n > 0) {
            req[n] = '\0';
            /* TODO 3: Route the request line!
             *   - If starts with "GET /stop "      -> send tiny 200 OK text, close cfd, break!
             *   - Else if starts with "GET /api/stats " -> call send_json((int)cfd);
             *   - Else if starts with "GET / "    -> call send_html((int)cfd);
             *   - Else                            -> send "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\nnot found\n"
             */
			if (m_strncmp(req, "GET /stop ", 10) == 0){
				m_printf((int)cfd,
					"HTTP/1.1 200 OK\r\n"
					"Content-Type: text/plain\r\n"
					"Connection: close\r\n\r\n"
					"sweetdash stopped cleanly - back to sweetsh!\n");
				m_close(cfd);
				break;
			}else if (m_strncmp(req, "GET /api/stats ", 15) == 0){
				send_json((int)cfd);
			}else if (m_strncmp(req, "GET / ", 6) == 0){
				send_html((int)cfd);
			}else {
				m_printf(cfd, "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\nnot found\n");
			}

        }
        m_close((int)cfd);
    }

    m_close(lfd);
    m_printf(1, "sweetdash stopped cleanly!\n");
    return 0;
}

MINILIB_START(app_main)
