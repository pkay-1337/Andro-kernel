# Phase 4 — USB-C Gadget Engineering (`configfs`, NCM Shell, FunctionFS, HID, Storage) (BOARD)

> **Status:** In Progress (`3/14` — Labs 4.1–4.3 DONE!! Flagship `sweetos`/`peakos` milestone!) ·
> **Current Lab:** Lab 4.4 (`musl` + `BusyBox`) / Lab 4.5 (`F_HID` keyboard!) ·
> **Updated:** 2026-12-30
> **CRITICAL SAFETY:** Broken physical Volume Up/Down keys -> **STRICTLY `fastboot boot` (RAM-only)!**
> **NEVER** run `fastboot flash boot` or `fastboot flash recovery`!

---

## Phase 4 Roadmap (8 Labs + `4.B` + `4.C` = 14 Checkboxes)

| Step | What You'll Build / Prove |
|---|---|
| **4.B** | Zoom out: `UART`/`I2C`/`SPI`/`PCIe`/`USB` buses + Unix `TTY`/`PTY` line disciplines |
| **Lab 4.1** | Live **USB CDC-NCM** Ethernet (`a600000.dwc3`) -> **`ping 10.0.0.1`** from Arch laptop! |
| **Lab 4.2** | Pure-C TCP remote shell **`sweetsh`** (upload & run ARM64 binaries in RAM in `< 1s`!) |
| **Lab 4.3** | Live HTTP/1.1 kernel telemetry dashboard (port `8080`, zero libraries!) **`[sweetos repo]`** |
| **Lab 4.4** | Cross-compile static `musl` + `BusyBox` (optional `dropbear` SSH) |
| **Lab 4.5** | Composite USB gadget: NCM + HID Keyboard/Mouse (`F_HID`, `/dev/hidg0`) |
| **Lab 4.6** | Virtual USB flash drive (`F_MASS_STORAGE`) + incoherency failure mode |
| **Lab 4.7** | Miniature `adbd` over FunctionFS (`F_FS`) `[ADVANCED]` |
| **Lab 4.8** | Bonus gadgets (`F_MIDI`, `F_UAC2`, `F_UVC`) `[OPTIONAL]` |
| **4.C** | *(BSP Career Drill)* Reading datasheet register maps (RO/RW/W1C/RMW) + `I2C`/`SPI`/`UART` |

---

## Big Picture — Turning Your USB-C Cable Into an Ethernet Cable (Zero Android!)

In **Phase 3**, our ~3 KiB SweetOS PID 1 could only talk back by blinking SOS on the camera torch
because `PM6150` wiped `ramoops` on reset. In **Phase 4**, we give SweetOS a **real high-speed
network link straight over the USB-C cable already plugged into your Arch laptop**:

```text
  [ Arch Laptop (USB Host) ]  <==== USB-C cable ====>  [ sweetin (a600000.dwc3 Gadget) ]
     cdc_ncm driver                                      SweetOS pure-C PID 1!
     10.0.0.2/24                                         1. mount configfs -> /sys/kernel/config
         |                                               2. mkdir/write/symlink usb_gadget/sweetos
         +------------ ping / nc / curl ---------------->3. write "a600000.dwc3" -> UDC!
                                                         4. ioctl SIOCSIFADDR -> usb0 = 10.0.0.1/24
```

*Why **CDC-NCM** instead of USB Serial (`ACM`)?*
Because in `sweetin`'s prebuilt `4.14` config, `CONFIG_USB_CONFIGFS_ACM=n`, while
**`CONFIG_USB_CONFIGFS_NCM=y`** — standard USB-IF Ethernet-over-USB, natively supported by Arch
Linux's `cdc_ncm` driver with **zero extra host drivers**!

---

## Current Experiment — Lab 4.1 (`usb_ncm.c` -> `ping 10.0.0.1`) `[SAFE-RAM]`

### (a) Real-World Teaching Walkthrough — USB, `configfs`, and `ioctl()` From Zero!

#### Step 1: Host vs Gadget vs Enumeration (How USB Actually Works)
Unlike Ethernet (equal peers), **USB is strictly boss-and-worker**:
- **USB Host (your Arch laptop):** the boss. Supplies power, assigns addresses, asks *"who are
  you?"*, and polls constantly.
- **USB Device / Gadget (`sweetin`):** the worker. Speaks **only** when the Host asks!
- **Dual-Role (`a600000.dwc3`):** Qualcomm's Synopsys DesignWare USB3 controller chip can play
  *either* role — Host (when you plug a pen drive in via OTG) or **Gadget** (when plugged into your
  laptop!).
- **Enumeration:** the ~50 ms Q&A conversation when a cable connects. The Host asks for small
  binary metadata tables called **USB Descriptors** (Device ID, Manufacturer/Product strings,
  Configuration, Functions/Interfaces, Endpoints), then loads the matching host driver (`cdc_ncm`).

#### Step 2: `sysfs` vs `configfs` (Why `mkdir` Can Invent a Hardware Device!)
- **`sysfs` (`/sys`, Phase 3):** **Kernel creates objects**, userspace only reads/writes knobs
  (e.g., `led:torch_0/brightness`).
- **`configfs` (`/sys/kernel/config`, Phase 4):** **Flips it upside down!** *Userspace* creates and
  destroys live kernel objects with `mkdir()`, `write()`, `symlink()`, and `rmdir()`!
  Calling `mkdir("/sys/kernel/config/usb_gadget/sweetos")` tells Linux's **`libcomposite`** driver:
  *"allocate a brand-new virtual USB device struct in kernel RAM!"*

#### Step 3: Every Single File Inside `/sys/kernel/config/usb_gadget/sweetos/`
```text
  /sys/kernel/config/usb_gadget/sweetos/
    |-- idVendor  ("0x1d6b")   -> Linux Foundation Vendor ID (first 4 hex digits in `lsusb`!)
    |-- idProduct ("0x0104")   -> Multifunction Composite Gadget PID -> shows as `1d6b:0104`!
    |-- bcdUSB    ("0x0200")   -> Binary-Coded Decimal USB spec version: `0x0200` = USB 2.00
    |-- bcdDevice ("0x0100")   -> Your gadget's own version number: `0x0100` = v1.00
    |-- strings/0x409/         -> Language ID `0x0409` = US English!
    |     |-- serialnumber     ("SWEETOS-0001")
    |     |-- manufacturer     ("SweetOS")
    |     +-- product          ("Sweetin Minimal OS")  <-- text `lsusb` prints!
    |-- functions/ncm.usb0/    -> `<driver>.<instance>`: asks `usb_f_ncm` for ONE Ethernet card!
    |     |-- dev_addr         ("02:11:22:33:44:55")   (phone side MAC)
    |     +-- host_addr        ("02:11:22:33:44:56")   (laptop side MAC)
    |-- configs/c.1/           -> Configuration #1 (`<name>.<num>` — power/feature bundle!)
    |     |-- MaxPower         ("250")   -> asks laptop for up to 250 mA
    |     |-- strings/0x409/configuration ("NCM")
    |     +-- ncm.usb0 -> ../../functions/ncm.usb0  (SYMLINK glues function into config #1!)
    +-- UDC ("a600000.dwc3")   -> Power switch! Binds descriptors to physical USB chip!
```
*Why is `symlink()` so genius?* Because a **composite gadget** (Lab 4.5!) is literally just making
`functions/hid.usb0` (a keyboard!) and adding a **second symlink** inside `configs/c.1/`!

#### Step 4: Giving `usb0` IP `10.0.0.1/24` in Pure C (What `ip addr add` Calls Under the Hood!)
Once `UDC` is written, Linux creates network interface **`usb0`** — with NO IP address and turned
OFF (`DOWN`). Without `ip` or `ifconfig`, pure C uses **one dummy UDP socket + 3 `ioctl()` calls**:
1. **`int s = sys3(SYS_socket, AF_INET, SOCK_DGRAM, 0);`**
   We never send a packet on `s`! Linux just needs *any* `AF_INET` socket fd as a handle to talk to
   the IPv4 network stack!
2. Fill **`struct ifreq_k`** (`ifr_name = "usb0"` + union holding either `sockaddr_in` or `flags`):
   - **`SIOCSIFADDR` (`0x8916`):** sets IP **`10.0.0.1`** in **network byte order** (big-endian on
     the wire! On LE ARM64: bytes `[10, 0, 0, 1]` = `u32` **`0x0100000a`**!).
   - **`SIOCSIFNETMASK` (`0x891c`):** sets **`255.255.255.0`** (`/24`, so `10.0.0.1..254` are local
     neighbors!).
   - **`SIOCSIFFLAGS` (`0x8914`):** sets **`IFF_UP | IFF_RUNNING`** (`0x1 | 0x40`) -> turns `usb0` ON!
3. **`m_close(s);`** — `usb0` stays UP at `10.0.0.1/24`! *(And on your Arch laptop, `sudo ip addr add
   10.0.0.2/24 dev <iface>` + `sudo ip link set <iface> up` -> **`ping 10.0.0.1`**!)*

### (b) Prediction Box `[VERIFIED!]`
1. On `sweetin`, **before** PID 1 writes `"a600000.dwc3"` into `UDC`, does your Arch laptop see
   any USB device or network interface at all?
   > *no* — **100% RIGHT!** Until `UDC` binds the descriptor blueprint to `a600000.dwc3`, the USB
   > port stays electrically silent (`lsusb` sees nothing!).
2. Why do `dev_addr` (`02:11:22:33:44:55`) and `host_addr` (`02:11:22:33:44:56`) start with **`02`**
   (binary `0000_0010`) instead of `00` or `01`?
   > *something similar to private IP? Private MAC?*
   > **GENIUS — 100% RIGHT!** Bottom 2 bits of byte 0 in IEEE MAC addresses:
   > - Bit `0` (`0x01`): `0` = **unicast** (1 device), `1` = multicast (Linux REJECTS `01`/`03`!)
   > - Bit `1` (`0x02`): `0` = globally unique (IEEE factory), `1` = **locally administered ("private MAC"!)**
   > `0x02` (`0000_0010`) sets **private=1, unicast=0**!
3. When we plug `devscan --apply` into SweetOS PID 1 alongside `usb_ncm`, why should we still keep
   a tiny torch blink ("heartbeat") while bringing up `usb0`?
   > *So that we know that it's running* — **100% RIGHT!** Blink codes (`1`=mounted, `2`=gadget
   > built, `3`=`UDC` bound, `4`=`usb0` UP, steady 1/2s=`10.0.0.1` alive!) give instant visual debug!

### (c) Skeleton Ready — `school/phase-04-usb-gadget-configfs/usb_ncm.c`
4 tiny TODOs (`write_file`, `ip4_be`, `setup_usb_ncm`, `net_if_config`) reusing `minilib.h`!
Stays alive blinking 1×/2s so Arch can configure `10.0.0.2/24` and run **`ping -c 10 10.0.0.1`**!

---

## Live Discoveries & Gotchas
- **Lab 4.1 (`usb_ncm.c` — FIRST USB CDC-NCM Boot!) `[DONE — FIRST TRY!!]`:**
  - Arch laptop enumerated `/sys/bus/usb/devices/1-1/product: Sweetin Minimal OS` and created
    `enp0s20f0u1 UP 02:11:22:33:44:56 <BROADCAST,MULTICAST,UP,LOWER_UP>`!
  - **`ping -c 10 10.0.0.1`:** `ttl=64`, **`time=2.55–5.82 ms`** (0% loss!) — zero Android, zero
    `libc`, zero `ip`/`ifconfig`, pure-C `configfs` + `SIOCSIFADDR`/`SIOCSIFFLAGS`!
  - Gotchas squashed: `fd <= 0` -> `fd < 0` (`fd=0` is valid when stdin closed!), `configfs` uses
    **individual files** per attr (writing `key=val` to a dir hits `-EISDIR`), `MaxPower` lives in
    `configs/c.1/`, `sin_family`/`sin_addr` must be populated before each `ioctl`, and `ip4_be()`.
  - Arch minimal tip: no `lsusb` installed -> read `/sys/bus/usb/devices/*/product` directly!

## Lab 4.2 — `sweetsh.c`: Your Own Remote TCP Shell (`nc 10.0.0.1 1337`)! `[DONE!]`
- **First interactive shell in `PEAK OS` PID 1!** (`help`, `ls` -> `init tmp/ sys/ proc/ root/ dev/`,
  `ls dev/` -> `kmsg zero null console`!)
- **Bugs caught & fixed:**
  - `htons16()`: `(u16)n` returned the truncated stack pointer address of `u8 n[2]`! Fixed to
    `(u16)(((x & 0x00ffu) << 8) | ((x & 0xff00u) >> 8))`!
  - **`cat dev/zero` `-EPIPE` hang autopsy:** `/dev/zero` never hits EOF, PID 1 ignores default
    `SIGPIPE`, and `send_all()` returned `void` so `dump_path()` kept looping forever on the dead
    socket! Fixed by returning `-1` from `send_all()` and breaking out of `dump_path()`!
- **Bonus command added & verified:** `bootloader` (`LINUX_REBOOT_CMD_RESTART2 = 0xa1b2c3d4`,
  `"bootloader"`) — jumps straight from **`PEAK OS` -> `fastboot`** in ~2s (huge win with broken
  Volume keys!).
- **Added `put_exec.py`:** uploads & executes new ARM64 binaries over `:1337` in `< 1` second!
  Verified live running Phase 3's **`sysinfo_probe`** straight inside **`PEAK OS`** (zero Android)!

## Lab 4.3 — `sweetdash.c`: Live HTTP/1.1 Telemetry Dashboard (`:8080`)! `[DONE!]`
- **OPENED `http://10.0.0.1:8080` LIVE IN BROWSER** — served by pure freestanding ARM64 C inside
  **`PEAK OS`** (zero Android, zero `libc`, zero JS, zero nginx, zero Python!), uploaded in `< 1s`
  with `put_exec.py` (zero reboot!).
- Features working: dark-mode monospace dashboard auto-refreshing every 1s (`policy0`/`policy6` kHz,
  battery `%`/`uV`/`0.1C`, uptime, wrapped `/proc/version`, `/proc/meminfo`), `/api/stats` JSON,
  and `/stop` button returning cleanly to `peakos>`!
- Bugs caught: missing 6 varargs + single quotes in `send_json()`, missing `\r\n\r\n` headers on
  `/stop`, and CSS `overflow-wrap:anywhere;word-break:break-all` for long kernel version strings!
- **FLAGSHIP MILESTONE (`[PORTFOLIO-REPO: sweetos]`):** ready to spin out public repo!

### (a) Real-World Problem & Context FIRST — HTTP Is Just Plain Text Over TCP!
With `put_exec.py`, we don't even have to reboot `PEAK OS`! We'll upload **`sweetdash`** straight
into RAM in `< 1s`, open **`http://10.0.0.1:8080`** in your laptop browser, and watch live
Snapdragon 732G vitals (CPUfreq `policy0`/`policy6`, battery %, voltage, temp, RAM, uptime,
thermal zones, IRQs) auto-refresh every **1 second** — **zero nginx, zero Python, zero `libc`!**

### (b) Plain Step-by-Step Walkthrough — What Your Browser Sends & Expects!
HTTP/1.1 uses the **exact same 5 TCP syscalls** from Lab 4.2 (`socket`/`setsockopt`/`bind`/`listen`
/`accept4` on port **`8080`**!), just speaking this simple text format:
```text
  Browser -> sweetdash:
    GET / HTTP/1.1\r\n
    Host: 10.0.0.1:8080\r\n
    User-Agent: Mozilla/5.0 ...\r\n
    \r\n

  sweetdash -> Browser:
    HTTP/1.1 200 OK\r\n
    Content-Type: text/html; charset=utf-8\r\n
    Connection: close\r\n
    \r\n
    <!doctype html><html><head><meta http-equiv="refresh" content="1">...</head>...
```
- The browser reads that HTML tag `<meta http-equiv="refresh" content="1">` and **automatically
  re-requests `GET /` every 1 second** — zero JavaScript needed!
- And if the request starts with `GET /api/stats `, we return `Content-Type: application/json`!

### (c) Prediction Box `[VERIFIED!]`
1. What **exact 4-byte sequence** separates the HTTP response headers from the HTML body? (Hint:
   look closely at the blank line above!)
   > `\r\n\r\n` — **100% BULLSEYE!**
2. Why do we send **`Connection: close\r\n`** in our tiny single-threaded server? (Think about what
   browsers normally try to do with HTTP/1.1 Keep-Alive sockets!)
   > *so that other people can access it, if we don't sent tha onlt one page at a time is visible.*
   > **100% RIGHT!** Without it, Keep-Alive holds our single-threaded `accept4()` loop hostage —
   > even the browser's own `/favicon.ico` request or a second tab stalls!
3. Look at `put_exec.py` -> `sweetsh` `cmd_exec()`: while `sweetdash` is running forever serving
   port `8080`, can `sweetsh` accept a *second* `nc 10.0.0.1 1337` connection at the same time?
   > *yeah* — **FUN SURPRISE: NO!** `sweetsh` is single-threaded AND `cmd_exec()` blocks inside
   > **`m_wait4()`** until `sweetdash` exits! So we're putting a clean **`/stop`** button right on
   > the webpage so you can exit `sweetdash` cleanly and get `peakos>` right back!

### (d) Skeleton Ready — `school/phase-04-usb-gadget-configfs/sweetdash.c` (`http://10.0.0.1:8080`!)
Zero `libc`, zero JS, dark-mode monospace auto-refreshing every **1s**! Upload via `put_exec.py` —
**no reboot required!** 3 tiny TODOs: `read_small()`, `send_json()`, and the 3-way route dispatch!

### (a) Real-World Problem & Context FIRST — Never Wait 40s for `fastboot boot` Again!
We can `ping 10.0.0.1` — **which means Linux's ENTIRE TCP/IP stack is already alive on `sweetin`!**
Right now, every code change still costs a 40-second `mkcpio -> mkbootimg -> fastboot boot` cycle.
By adding a **~200-line pure-C TCP server (`sweetsh`) on port `1337`** right inside SweetOS PID 1,
you can run **`nc 10.0.0.1 1337`** from your Arch laptop and get an **instant live shell** — plus
**`put <path> <len>` + `exec <path>`**, dropping your code->run loop to **under 1 second**!

### (b) Plain Step-by-Step Walkthrough — The 5 Classic TCP Server Syscalls!
Every web server, SSH daemon, and database on Earth uses this exact 5-step sequence:
```text
  1. lfd = socket(AF_INET, SOCK_STREAM, 0)     -> creates a TCP socket fd (`SOCK_STREAM = 1`)
  2. setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR) -> lets us rebind `:1337` instantly on reconnect
  3. bind(lfd, {AF_INET, htons(1337), 0.0.0.0})-> claims port 1337 on ALL interfaces (inc. usb0!)
  4. listen(lfd, 4)                            -> marks `lfd` passive (queue up to 4 clients)
  5. loop forever:
       cfd = accept4(lfd, NULL, NULL, 0)       -> blocks until `nc 10.0.0.1 1337` connects!
       write(cfd, "sweetos> ", 9)              -> read line -> run command -> reply on `cfd`!
       close(cfd)                              -> loop back to wait for next `nc`!
```
- **Why `htons(1337)`?** Remember network byte order (big-endian)! `1337 = 0x0539`: on little-endian
  ARM64, plain `1337` sits in RAM as `[0x39, 0x05]` (which means port **`14597`** on the wire!).
  `htons(1337)` swaps the two bytes -> `[0x05, 0x39]` = real port **`1337`**!
- **Bonus superpower — `dmesg` command inside `sweetsh`!**
  `SYS_syslog(116)` with `action=3` (`SYSLOG_ACTION_READ_ALL`) dumps the kernel's *entire* live
  `printk` ring buffer straight over USB-C — **we just beat `PM6150` wiping `ramoops` forever!!**
- **Bonus superpower — `put <path> <len>` + `exec <path>`!**
  Send exact raw bytes of any newly compiled ARM64 binary over TCP -> write to `/tmp/app` (`0755`)
  -> `m_clone` + `m_execve` with child's `stdout`/`stderr` piped back onto `cfd` via **`dup3(24)`**!

### (c) Prediction Box `[VERIFIED!]`
1. What happens when we run **`dup3(cfd, 1, 0)`** and **`dup3(cfd, 2, 0)`** inside the child right
   before `m_execve("/tmp/devscan", ...)`? (Remember: `devscan` just calls `m_printf(1, ...)`!)
   > *the output will go to our tcp server.*
   > **100% RIGHT!** Even cleaner: fd `1` (`stdout`) and fd `2` (`stderr`) point straight to the
   > **connected client socket `cfd`**, so `devscan`'s output streams right into your laptop's `nc`!
2. Why does **`sweetsh`** bind to `0.0.0.0` (`INADDR_ANY`) instead of `127.0.0.1` (`localhost`)?
   > *cause we wanna connect it from other addresses not just localhost.*
   > **100% RIGHT!** `127.0.0.1` only accepts `lo`; `0.0.0.0` accepts on `usb0` (`10.0.0.1`) too!
3. When `sweetsh` runs a child program via `exec /tmp/devscan`, why MUST `sweetsh` call
   **`m_clone()` first** (instead of calling `m_execve()` directly inside PID 1)?
   > *execve replaces the program which called it that means loosing our PID1's memory and code meaning kernel panic*
   > **100% BULLSEYE!** Cloning keeps PID 1 alive as supervisor while the child runs & gets reaped!

### (d) Skeleton Ready — `school/phase-04-usb-gadget-configfs/sweetsh.c` (`PEAK OS v0.3`!)
Reuse `usb_ncm` + `help`/`uname`/`ls`/`cat`/`write`/`ps`/`put`/`reboot`/`poweroff`/`panic` built
in! Just **4 crisp TODOs**: `htons16()`, `start_tcp_server()`, `cmd_dmesg()`, and `cmd_exec()`!

## Q&A (Confusions Cleared Up)

- **Q: What are `ACM` (USB Serial), `CDC-NCM`, and `cdc_ncm`?**
  **A:** A USB-C cable is just wires — your phone picks a **USB "costume" (class)** so the laptop
  knows what kind of device just plugged in!
  - **`ACM` (USB Serial):** pretends to be an old serial cable (`/dev/ttyACM0`). Just **one plain
    text pipe** (no browser, no `ping`, one connection at a time) — **AND** disabled in `sweetin`'s
    prebuilt `4.14` kernel (`CONFIG_USB_CONFIGFS_ACM=n`)!
  - **`CDC-NCM` (USB Ethernet):** standard USB-IF costume that pretends the USB-C cable is a **real
    Ethernet cable!** Gives your phone `usb0` (`10.0.0.1`) and your laptop a network card
    (`10.0.0.2`), unlocking `ping`, `nc`, `ssh`, HTTP dashboards, and internet sharing! Enabled in
    `sweetin` (`CONFIG_USB_CONFIGFS_NCM=y`)!
  - **`cdc_ncm` (Arch laptop side):** Both ends must speak the same costume! Arch Linux ships with
    the standard **`cdc_ncm`** kernel driver already included — zero extra installs needed!
- **Q: What does "Once `UDC` is written" mean?**
  **A:** **`UDC`** = **USB Device Controller** — the physical Snapdragon chip (`a600000.dwc3`)
  wired to the USB-C port! All our `mkdir`/`write`/`symlink` calls only draft a blueprint in RAM.
  Writing `"a600000.dwc3\n"` into the `UDC` file tells `libcomposite` to plug that blueprint into
  the real hardware chip, flipping on USB signaling ("hey laptop, I just plugged in!"). Writing
  `"\n"` (empty!) electrically *unplugs* it without touching the cable!
- **Q: What is `ioctl()`, why open a dummy UDP socket, and how does `struct ifreq_k` work?**
  **A:** `ioctl` = **"I/O control"** (`SYS_ioctl = 29`) — Linux's catch-all command syscall for
  operations that don't fit plain `read()`/`write()`: `ioctl(fd, COMMAND_CODE, &data_struct)`.
  - **Why a dummy UDP socket?** Network cards (`usb0`, `wlan0`) have **no `/dev/usb0` file**! Linux
    needs *any* `AF_INET` socket fd just as your **ticket/handle** into the kernel's IPv4 stack
    (we never send a UDP packet — `m_close(s)` right after keeps the settings live!).
  - **`struct ifreq_k` (40-byte form):** `ifr_name` = `"usb0"` ("which card?"), plus `union ifr_u`
    reused for 3 commands: `SIOCSIFADDR` (`10.0.0.1`), `SIOCSIFNETMASK` (`255.255.255.0`), and
    `SIOCSIFFLAGS` (`IFF_UP | IFF_RUNNING` = turn it ON!).
  - *(You'll reuse `ioctl()` for OLED DRM in Phase 8, `/dev/sweetring` in Phase 11, and Binder in
    Phase 14!)*

## Key Takeaways (Updated as Phase 4 Progresses)
*(Will distill each lab's proof right here!)*
