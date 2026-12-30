# Phase 4 — USB-C Gadget Engineering (`configfs`, NCM Shell, FunctionFS, HID, Storage) (BOARD)

> **Status:** `DONE` (`12/14` core COMPLETE Dec 30 — **full day ahead!** `[ADVANCED]` 4.7 & `[OPTIONAL]` 4.8 parked) ·
> **Completed:** Labs 4.1–4.6 + `4.B` + `4.C` + all 4 mastery checkpoints! ·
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

## Lab 4.4 — Static `musl` + `BusyBox` Inside `PEAK OS`! `[DONE!]`

### (a) Real-World Problem & Context FIRST — Why Add `musl` + `BusyBox`?
Up to now, every `PEAK OS` tool (`usb_ncm`, `sweetsh`, `sweetdash`, `devscan`) used our tiny
hand-rolled **`minilib.h`** — awesome for understanding every raw `svc #0` syscall!
Wait: once we hit **Phases 5–16** (caches, `pthread`s, `epoll`, `nl80211`, raw eBPF, containers),
writing `malloc`, `pthread_create`, `fopen`, `getopt`, and `printf("%f")` by hand every time would
slow us down!

Enter two legends of embedded Linux:
1. **`musl libc`:** A tiny, clean, standards-compliant C library specifically engineered for
   **static linking** (unlike `glibc`, which hates static linking and drags in megabytes!). Gives
   us full C (`printf`, `malloc`, `pthread`, `fopen`, `socket`, `getaddrinfo`) in tiny standalone
   binaries that run on **any** ARM64 Linux kernel!
2. **`BusyBox`:** The Swiss Army Knife of embedded Linux — **hundreds of Unix commands** (`sh`, `ls`,
   `vi`, `top`, `cat`, `mount`, `ip`, `nc`, `hexdump`, `ps`, `httpd`, `telnetd`!) compiled into
   **ONE single ~1–1.5 MiB static binary!**

### (b) Plain Step-by-Step Walkthrough — The `argv[0]` Multi-Call Trick!
How can *one* file (`/bin/busybox`) pretend to be `ls`, `vi`, `sh`, `cat`, AND `mount`?!
```text
  /bin/ls    ---> symlink ---> /bin/busybox
  /bin/cat   ---> symlink ---> /bin/busybox
  /bin/sh    ---> symlink ---> /bin/busybox
  /bin/vi    ---> symlink ---> /bin/busybox
```
When you run `ls`, the kernel executes `/bin/busybox` — **passing `"ls"` as `argv[0]`!**
Inside `BusyBox`'s `main()`, it literally checks `if (strcmp(basename(argv[0]), "ls") == 0)` and
jumps straight to `ls_main(argc, argv)`! (And **we still keep our own `PEAK OS` binary as PID 1**,
spawning BusyBox `sh` or `telnetd` as children!)

*(Toolchain reality check verified on this laptop: Arch doesn't have `aarch64` `compiler-rt` or
`aarch64-linux-gnu-gcc` installed yet. Installing **`aarch64-linux-gnu-gcc`** gives us `libgcc.a`
so we can cross-compile **real `musl` + real `BusyBox`** cleanly from source!)*

### (c) Prediction Box `[VERIFIED!]`
1. Rank these 3 versions of a tiny `"hello world"` ARM64 binary from **smallest to largest**:
   - **(A)** freestanding `minilib.h` (`hello_raw`)
   - **(B)** statically linked **`musl`** `printf("hello\n")`
   - **(C)** statically linked **`glibc`** `printf("hello\n")`
   > `A B C` — **100% RIGHT! Exact measured sizes on `sweetin` host:**
   > - `hello_raw` (`minilib.h`): **`1,304` B (`1.3K`)**
   > - `hello_musl` (`musl-1.2.6`): **`67,008` B (`66K`)** (**`51.4×` `minilib`**!)
   > - `hello_glibc` (`glibc-2.44`): **`532,368` B (`520K`)** (**`7.9×` `musl`**, **`408×` `minilib`**!)
2. Roughly how big will our static ARM64 **`BusyBox`** binary (with `sh`, `ls`, `vi`, `top`, `ip`,
   `cat`, `mount`, `nc`, `hexdump`, ...) be? (`~50 KiB`, `~1.5 MiB`, or `~30 MiB`?)
   > *you already told me ~1.5 MB* — **Exact measured size: `1.4M` stripped static ARM64!**
3. If we delete the symlink `/bin/ls -> /bin/busybox`, does `ls` stop working — and can you STILL
   run it directly by typing `/bin/busybox ls`?
   > *yes we can* — **100% RIGHT!** If `argv[0]` is `"busybox"`, it inspects `argv[1]` (`"ls"`)!

### (d) Build Gotchas Caught & Solved (`GCC 16.2` + `musl-1.2.6` + `BusyBox 1.37.0`)
- **GCC 16.2 `-latomic_asneeded`:** added `-fno-link-libatomic` to `sysroot/bin/aarch64-musl-gcc`!
- **Missing kernel headers in `musl` sysroot:** symlinked `/usr/aarch64-linux-gnu/include/{linux,asm,asm-generic,mtd}` into `sysroot/include/`!
- **BusyBox 1.37.0 `sha1_process_block64_shaNI` bug:** disabled `CONFIG_SHA1_HWACCEL` & `CONFIG_SHA256_HWACCEL` (plus `CONFIG_TC`, `CONFIG_FEATURE_UTMP`, `CONFIG_FEATURE_WTMP`, `-std=gnu11`)!
- **LIVE INSIDE `PEAK OS` (`test-boot-v4.img`):** `init` = `14,592` B `sweetsh`, `bin/busybox` =
  `1,378,192` B (`1.4M`, 24 symlinks via `cpio S_IFLNK`). `peakos> sh` -> `ls` -> `exit` returned
  **`[exit code=0 sig=0]`** FIRST TRY! Verified **`396` applets** (`busybox --list | wc -l`),
  `usb0` `10.0.0.1/24` `LOWER_UP` (`02:11:22:33:44:55`) via `ip addr`, and **`rm /bin/ls` -> `ls: not
  found` -> `/bin/busybox ls` works** (`argv[0]` trick proved live!).

## Lab 4.5 — Composite USB Gadget: `NCM` + `HID` Keyboard (`/dev/hidg0`)! `[DONE — FIRST TRY!!]`

### (a) Real-World Problem & Context FIRST — One Cable, TWO Hardware Devices!
Have you ever wondered how a single USB-C dock or webcam can be a camera + microphone + hub all at
once? That's a **USB Composite Device** — one `idVendor:idProduct` exposing **multiple functions**
inside `configs/c.1/`.

With **`CONFIG_USB_CONFIGFS_F_HID=y`** enabled on `sweetin`, adding **`functions/hid.usb0`** + a
second symlink inside `configs/c.1/` turns **`PEAK OS`** into **BOTH** an Ethernet card (`usb0`)
**AND** a real hardware **USB Keyboard (`/dev/hidg0`)** — simultaneously on the exact same cable!

### (b) Plain Step-by-Step Walkthrough — What Is an 8-Byte USB HID Report?
1. In `configfs`, we create `functions/hid.usb0`:
   - `protocol = "1"` (Keyboard; `2` = Mouse!)
   - `subclass = "1"` (Boot interface — works even in BIOS/UEFI!)
   - `report_length = "8"` (every keypress message is **exactly 8 bytes**!)
   - `report_desc` = standard **63-byte binary schema** telling the laptop *"expect 1 modifier byte,
     1 reserved byte, and 6 simultaneous keycode slots!"*
2. Symlink `functions/hid.usb0 -> configs/c.1/hid.usb0` (right next to `ncm.usb0`!).
3. Because **`CONFIG_DEVTMPFS=n`**, `/dev/hidg0` doesn't auto-appear — we read `MAJOR:MINOR` from
   `/sys/class/hidg/hidg0/dev` (just like `devscan.c`!) and call `mknodat("/dev/hidg0", ...)`.
4. **Writing an 8-byte key report to `/dev/hidg0`:**
   ```text
     Byte 0:   Modifier bits (0x01=LCtrl, 0x02=LShift, 0x04=LAlt, 0x08=LMeta/Super)
     Byte 1:   Reserved      (always 0x00)
     Byte 2..7: Up to 6 USB HID keycodes pressed AT ONCE!
                ('a'=0x04, 'b'=0x05, ..., 'z'=0x1d, '1'=0x1e, Enter=0x28, Space=0x2c)
   ```
   *(Notice `'a'` is **`0x04`**, NOT ASCII `0x61` — USB keyboards send physical key positions!)*
   Each tap sends **two** 8-byte writes:
   - **Key DOWN:** `[mod, 0x00, keycode, 0, 0, 0, 0, 0]`
   - **Key UP:**   `[0,   0,    0,       0, 0, 0, 0, 0]`

### (c) Prediction Box `[VERIFIED!]`
1. What happens on your Arch laptop if you send `[0x00, 0x00, 0x04, 0, 0, 0, 0, 0]` (`'a'` DOWN)
   and **forget** to send the all-zero **Key UP** report right after?
   > *Laptop will think i am longpressing a* — **100% RIGHT!** (`aaaaaaaaaaaaaa...` until unplugged!)
2. To type **capital `'A'`**, what exact 2 non-zero bytes go in the 8-byte Key DOWN report?
   *(Hint: look at Byte 0 + Byte 2!)*
   > `[0x02, 0, 0x04, 0, 0, 0, 0, 0]` — **100% EXACT BYTE-FOR-BYTE!**
3. Since `PEAK OS` has `CONFIG_DEVTMPFS=n`, what happens when our `hid_type` program tries to open
   `/dev/hidg0` if we forget to read `/sys/class/hidg/hidg0/dev` and call `mknodat()` first?
   > *file not found* — **100% RIGHT!** (`-ENOENT = -2`!)

### (d) Wired Composite `NCM` + `HID` Into `sweetsh.c` + Created `hid_type.c` (`musl`!)
- Notice why `report_desc` MUST be written with **`write_bytes(path, desc, 63)`** (NOT `m_strlen`!):
  it contains **`0x00` bytes**, which would silently truncate a C string!
- `hid_type.c` is our **first real `musl` C program** on `PEAK OS` (`<stdio.h>`, `<fcntl.h>`, `<unistd.h>`)!
- **LIVE PROOF (`test-boot-v5.img`, `hid_type` = `67,248` B!):** Phone literally typed
  **`hello from PEAK OS!\n`** straight into Arch `bash` (`bash: hello: command not found`!), proving
  real USB HID keyboard events over `/dev/hidg0` right alongside live `10.0.0.1` CDC-NCM!
- Bugs caught: `*mod` output param (`&& *mod == 0x02` -> assign `*mod = 0x02`), `down[1]` ->
  `down[2]`, and `sleep(20)` -> `usleep(20000)`!
---

## Lab 4.6 — Virtual USB Flash Drive (`F_MASS_STORAGE`) & Why MTP Exists! `[DONE!]`

### (a) Real-World Problem & Context FIRST — Why Did Android Kill USB Flash-Drive Mode?
In early Android (Android 2.x), plugging your phone into a laptop popped up a real USB drive
letter (**USB Mass Storage / UMS**). On modern Android, you only get **MTP** (Media Transfer
Protocol) — slower and annoying! **Why did Google kill UMS?**

With `CONFIG_USB_CONFIGFS_MASS_STORAGE=y` on `sweetin`, we'll build a **real 16 MiB USB flash
drive living in `PEAK OS`'s RAM (`/tmp/disk.img`)** — and intentionally trigger the **exact bug
that forced Android to invent MTP**!

### (b) Plain Step-by-Step Walkthrough — `configfs` `mass_storage.usb0`
```text
  [ Arch Laptop ]  <=== USB-C (SCSI raw 512-byte sectors!) ===>  [ PEAK OS ]
   /dev/sdX (16 MiB)                                             /tmp/disk.img (in tmpfs RAM!)
   owns its OWN page cache!                                      lun.0/file = "/tmp/disk.img"
```
1. Allocate a 16 MiB zeroed file `/tmp/disk.img` in RAM (`tmpfs`, zero flash writes!).
2. In `configfs`, create `functions/mass_storage.usb0` and write `"/tmp/disk.img\n"` into
   **`functions/mass_storage.usb0/lun.0/file`** (`LUN` = Logical Unit Number; a USB card reader
   with SD + microSD slots simply has `lun.0` and `lun.1`!).
3. Symlink `functions/mass_storage.usb0` -> `configs/c.1/mass_storage.usb0` and bind `UDC`.
   *(We'll temporarily disable `start_hid_watcher()` so `hid_party` doesn't hijack your terminal
   while we format `/dev/sdX`!)*
4. Your Arch laptop sees a **brand-new 16 MiB USB disk (`/dev/sdX`)**! Format it with
   `mkfs.ext4` (already installed — or `mkfs.vfat` if `dosfstools` is installed!), mount it,
   and create files!
5. **The Failure Mode:** Mount `/tmp/disk.img` *at the same time* inside `PEAK OS` (with
   `mount -o loop`) and write from **both** sides without unmounting!

### (c) Prediction Box `[VERIFIED!]`
1. Over USB Mass Storage, does your Arch laptop send **filenames** (like `open("hello.txt")`) or
   **raw 512-byte disk sector numbers** (SCSI `READ`/`WRITE`)?
   > *ig we'll use scsi protocol, because we actually don't have direct access to the storage driver, it's inside PEAK OS.*
   > **100% BULLSEYE!**
2. If your laptop writes `laptop.txt` onto the mounted USB drive while `PEAK OS` already has
   `/tmp/disk.img` loop-mounted, will `PEAK OS` instantly see `laptop.txt` cleanly (no remount)?
   > *it should i think* — **GET READY FOR AN AWESOME SURPRISE!** Both kernels keep **separate RAM
   > page caches** of the same blocks — watch `laptop.txt` vanish / corrupt when both write!
3. Based on #1 and #2, why couldn't Android let both **Android** and **your laptop** mount `/data`
   at the same time over USB Mass Storage (and how does **MTP** solve that)?
   > *I guess some sort of bad race condition* — **100% RIGHT!** **MTP** sends file-level requests
   > to Android (single owner!), so zero dual-mount corruption!

### (d) Triple Composite Wired Into `sweetsh.c` (`NCM` + `HID` + 16 MiB `MASS_STORAGE`!)
- Commented out `start_hid_watcher()` so `hid_party` doesn't hijack your terminal.
- Creates `/tmp/disk.img` (`16 MiB` sparse file via `SYS_ftruncate = 46`) -> `lun.0/file`!
- **LIVE PROOF (`test-boot-v7.img`):** Arch saw **`sda 16M usb File-Stor Gadget`**!
- **HUGE `4.14` vs modern Arch `ext4` catch (Phase 16 lifesaver!):** `mount -t ext4` failed with
  `EXT4-fs (loop0): couldn't mount RDWR because of unsupported optional features (10000)` ->
  `0x10000` = **`orphan_file`** (Linux `5.15+`, default in Arch's `mkfs.ext4`!). Fixed with
  `tune2fs -O ^orphan_file /dev/sda` -> mounted cleanly (`hello from arch!`)!
- **CACHE INCOHERENCY PROVED LIVE!** Arch wrote `second.txt` + `sync`; `PEAK OS`'s already-mounted
  `/tmp/mnt` stayed completely blind to `second.txt` (only `first.txt` visible) — **exact proof of
  why Android killed USB Mass Storage for MTP!**

---

## 4.B & 4.C — Universal Buses, `TTY`/`PTY` & Datasheet Registers `[DONE!]`

### 1. The 5 Hardware Buses (`4.B`) — How Chips Actually Talk Over Copper Wires!
Inside your phone or laptop, chips don't talk wirelessly — they send **voltages (`0V` = `0`, `1.8V`
= `1`)** down tiny copper traces on the motherboard. Different jobs need different wiring styles:

1. **`UART` (Universal Asynchronous Receiver/Transmitter) — 2 wires: `TX` and `RX`:**
   - **No clock wire!** Both chips simply agree ahead of time on the speed (**baud rate**, e.g.
     `115200` bits/sec, `8N1` = 8 data bits, No parity, 1 stop bit).
   - **Pros:** dead simple, only 2 wires, works even before a fancy OS boots!
   - **Cons:** strictly **1-to-1** (two chips only) and fairly slow.
   - **Where you saw it:** `console=ttyMSM0,115200n8` in `sweetin`'s kernel `cmdline`!

2. **`I2C` (Inter-Integrated Circuit) — 2 wires: `SDA` (data) and `SCL` (clock):**
   - **One shared party line!** A single pair of wires connects *many* chips at once — each chip has
     a **7-bit address** (like house numbers `0x28`, `0x5a`, `0x5d`!).
   - Before sending data, the CPU shouts *"Hey `0x5a`!"* Only the chip at `0x5a` replies **`ACK`**
     (pulls `SDA` low for 1 clock tick). No chip there (like `sweetin` India's missing NFC at
     `0x28`)? Nobody pulls `SDA` low (**`NACK`** -> error in `dmesg`!).
   - **Speed:** slow-to-medium (~100 kHz–1 MHz) because wires are **open-drain** (chips pull down,
     resistors gently pull back up!).
   - **Where you saw it:** literally your `ls /sys/bus/i2c/devices/` output below (`gt9896` touch,
     `aw8624_haptic` vibration motor, battery charge pumps, stereo speaker amps!).

3. **`SPI` (Serial Peripheral Interface) — 4 wires: `SCLK`, `MOSI`, `MISO`, `CS`:**
   - `SCLK` = clock, `MOSI` = Master-Out-Slave-In, `MISO` = Master-In-Slave-Out (**full-duplex**:
     both directions talk at the exact same time!).
   - **`CS` (Chip Select):** NO 7-bit address bytes! Instead, each chip gets its **own dedicated
     "pick me!" wire** — pull `CS` low to wake *that* chip (faster, simpler, more wires!).
   - **Speed:** **fast (`10–50+ MHz`)** because drivers actively push both `0` AND `1` (push-pull)!
   - **Where you saw it:** `/dev/lirc0` IR blaster (`spi2/spi2.0`) in your Lab 3.3 `devscan.log`!

4. **`PCIe` (PCI Express) — super-fast packet lanes (GB/s!):**
   - Like a tiny internal network inside a PC/server — devices **self-introduce** (vendor/device IDs)
     and support hotplug (GPUs, NVMe SSDs, Wi-Fi cards). Mobile SoCs usually skip PCIe for internal
     peripherals and use **Device Trees** instead!

5. **`USB` (Universal Serial Bus) — strictly Host-polled tree:**
   - Boss (laptop) -> Workers (phone/mouse/drive). Workers never speak unless polled! That's *why*
     your phone needed **`configfs`** (`PEAK OS`) to describe itself before the laptop would talk.

### 2. Live `sweetin` `I2C` Bus Map (Verified Inside `PEAK OS`!)
Format: `<bus>-<7-bit-I2C-addr>` (remember Phase 2 `sweet.dts` + Lab 3.2 `dmesg`!):
- `i2c-0..3`: `Geni-I2C` (4 separate Qualcomm GENI I2C buses)
- `0-0028`: **`nq-nci`** (Global `sweet` NFC — empty pads on `sweetin` India -> `NACK` in `dmesg`!)
- `1-0038`: **`fts_K6`** (FocalTech touch probe) · `1-005d`: **`gt9896`** (Goodix touchscreen!)
- `2-0028`: `wl2866d` (camera LDO — same `0x28` as NFC, **separate bus avoids collision!**)
- `2-0051` / `2-0066`: `ln8000` / `bq2597x-standalone` (fast-charge pump ICs)
- `2-005a`: **`aw8624_haptic`** (linear motor, Phase 8!)
- `3-0034` / `3-0035`: `aw882xx_smartpa` (stereo speaker amps!)

### 3. Unix `TTY` / `PTY` — Why `ssh` Handles `Ctrl+C` & `vi` While Raw `nc` Doesn't!
When you typed `nc 10.0.0.1 1337`, you got a **naked TCP byte pipe**:
- Hit Backspace? Sends raw byte `0x7f` straight to the program (no line editing!).
- Hit `Ctrl+C`? **Kills your laptop's `nc`**, instead of sending `SIGINT` to the running command on
  the phone!
- Run `vi` or `top`? It doesn't even know how wide/tall your terminal window is!

Real terminals (`ssh`, `tmux`, GNOME Terminal) put a **virtual middleman inside the Linux kernel**
between your keyboard and the shell — called a **`PTY` (Pseudo-Terminal pair: `/dev/ptmx` master +
`/dev/pts/0` slave)** — running a **`termios` line discipline**:
```text
  Your keyboard "Ctrl+C" (byte 0x03)
       -> ssh -> TCP -> sshd -> PTY master (/dev/ptmx)
       -> kernel termios line discipline: "oh! 0x03 = ISIG -> send SIGINT to foreground job!"
       -> PTY slave (/dev/pts/0) -> BusyBox sh / vi / top!
```
*(It also echoes letters back, erases chars on Backspace, and tells `vi`/`top` rows×cols!)*

### 4. Datasheet Register Types (`4.C` — Concrete Trace of the Famous `W1C` Trap!)
When a BSP driver engineer writes a C driver, the chip datasheet lists every 32-bit hardware
register with an access type:
- **`RO` (Read-Only):** Hardware writes it, CPU only reads it (e.g., *"is USB cable plugged in?"*).
- **`RW` (Read-Write):** Normal config knobs (speed, baud rate, enable bit). Always use
  **Read-Modify-Write (RMW)** so you don't wipe neighboring settings:
  `reg = (reg & ~FIELD_MASK) | new_val;` *(just like Phase 1B `FIELD_SET`!)*
- **`W1C` (Write-1-to-Clear):** Used for **interrupt status flags**! Each bit means *"an event just
  happened!"* To acknowledge (clear) bit `k` back to `0`, the rule is weird:
  - Write **`1`** to a bit -> hardware **clears it to `0`**!
  - Write **`0`** to a bit -> hardware **leaves it untouched!**

  **Watch the deadly `W1C` bug in binary (4-bit interrupt register!):**
  ```text
    Suppose TWO events fired at once:
      Bit 3 = USB packet arrived (1!)
      Bit 1 = Timer tick fired   (1!)
      irq_reg currently reads:  0b 1010   (BOTH pending!)

    You ONLY want to clear Bit 3 (USB packet):
      RIGHT way:  write(irq_reg, 0b 1000)   (1 clears Bit 3; 0 leaves Bit 1 ALIVE!)
                  hardware becomes: 0b 0010 (Bit 1 STILL pending for timer driver!)

      WRONG way (RMW `reg |= BIT(3)`!):
        1. CPU reads irq_reg     -> gets 0b 1010  (Bit 1 IS ALSO 1!)
        2. CPU ORs with 0b 1000  -> still 0b 1010!
        3. CPU writes 0b 1010    -> 1s in BOTH Bit 3 AND Bit 1!
        4. Hardware clears BOTH  -> 0b 0000  (TIMER INTERRUPT SILENTLY LOST FOREVER!)
  ```
  *That single bug causes real-world hangs in Qualcomm/embedded drivers — and gets asked in nearly
  every kernel driver interview!*

### Quick 3-Question Check to Wrap Core Phase 4 (`12/14`!) `[VERIFIED!]`
1. Why should you **never** Read-Modify-Write (`reg |= BIT(3)`) on a **`W1C`** interrupt register?
   > *because we don't have to zero it, we have to write 1 there then it get's 0 bu hardware.*
   > **RIGHT!** Interview punchline to keep in your pocket: because RMW *reads* the register first,
   > any **other** pending `1` bit (like Bit 1 timer!) gets written back as `1` too — **silently
   > clearing unrelated interrupts forever!** Always write *just* `write(irq_reg, BIT(3))` (`0`s
   > leave other bits untouched).
2. Which bus (**`UART`**, **`I2C`**, or **`SPI`**) has a **`CS`** wire and runs fastest — and which
   uses **7-bit addresses** on `SDA`/`SCL`?
   > *SPI has CS, I2C uses SDA/SLC*
   > **100% RIGHT!** (`SCL` = Serial Clock Line; `SPI` = 4-wire `SCLK`/`MOSI`/`MISO`/`CS`, fastest
   > full-duplex; `I2C` = 2-wire `SDA`/`SCL` open-drain with 7-bit addresses!)
3. Why does **`ssh`** handle `Ctrl+C`, arrow keys, and `vi` cleanly while raw **`nc 10.0.0.1 1337`**
   doesn't?
   > *raw nc takes raw bytes, ssh puts a pty between keyboard and the app, that act's as a sort of filter*
   > **100% RIGHT!** Linux's `termios` line discipline inside the `PTY` turns `0x03` into `SIGINT`,
   > handles echo/Backspace, and tells `vi`/`top` your terminal `rows x cols`!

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
- **Q: Are Device Trees a strict pass/fail check? (Why is `nq-nci` in `sweetin`?)**
  **A:** **No!** A DT node is a *"try probing here"* hint! If `probe()` pokes `i2c-0` `0x28`, gets
  no ACK (India `sweetin` lacks the NFC chip), and returns `-ENODEV`/`-EIO`, Linux logs it and
  keeps booting — letting one shared DT serve Global `sweet` + India `sweetin` (and FocalTech vs
  Goodix touch!). Only critical nodes (RAM, `GICv3`, `ufshc`) halt boot if wrong.

## Key Takeaways (`Phase 4 COMPLETE — 12/14 core!`)
- **`configfs` flips `sysfs` upside down:** userspace creates live kernel USB devices (`idVendor`,
  `strings/0x409`, `functions/*`, `configs/c.1` symlinks, `UDC=a600000.dwc3`). Composite USB gadgets
  (`NCM` + `HID` + `MASS_STORAGE` on one cable!) are just extra `functions/` dirs symlinked into
  `configs/c.1/`.
- **USB networking from zero `libc` (`usb_ncm.c`, `5,208` B):** private unicast MAC starts with
  `02` (`0b0000_0010`), and a dummy `AF_INET` `SOCK_DGRAM` fd + 3 `ioctl()`s (`SIOCSIFADDR`,
  `SIOCSIFNETMASK`, `SIOCSIFFLAGS`) bring `usb0` UP at `10.0.0.1/24` -> **`ping` `2.55–5.82 ms`**!
  *(Arch tip: `sudo nmcli dev set <IFACE> managed no` stops NetworkManager wiping `10.0.0.2/24`!)*
- **`sweetsh.c` (`:1337`) + `put_exec.py` + `sweetdash.c` (`:8080`):** live TCP shell, `dmesg` via
  `SYS_syslog(116)` (defeated `PM6150` wiping `ramoops`!), **`bootloader`** via
  `LINUX_REBOOT_CMD_RESTART2` (`0xa1b2c3d4`, `"bootloader"`), `< 1s` RAM upload/exec, and dark-mode
  HTTP/1.1 telemetry dashboard with zero `libc`/JS! (Squashed `htons16` stack-ptr & `-EPIPE` bugs!)
- **Static `"hello\n"` showdown (`GCC 16.2` + `musl-1.2.6` + `BusyBox 1.37.0`):**
  `hello_raw` **`1,304` B** vs `hello_musl` **`67,008` B** vs `hello_glibc` **`532,368` B**.
  Stripped static `BusyBox` = **`1,378,192` B (`1.4M`)** packing **`396` applets** via `argv[0]`!
  *(GCC 16 fixes: `-fno-link-libatomic`, `-std=gnu11`, kernel headers, `CONFIG_SHA1_HWACCEL=n`.)*
- **`F_HID` keyboard (`/dev/hidg0`):** write 63-byte `report_desc` with `write_bytes` (has `0x00`!),
  send 8-byte Key DOWN + all-zero Key UP reports (`hid_type` typed into `bash`; edge-triggered
  `udc/state == "configured"` auto-ran `hid_party` on plug-in!).
- **`F_MASS_STORAGE` & Phase 16 lifesaver:** 16 MiB `/tmp/disk.img` (`SYS_ftruncate = 46`) exposed
  as `/dev/sda` (`File-Stor Gadget`). Arch's `mkfs.ext4` enables **`orphan_file` (`0x10000`, Linux
  `5.15+`)** — **always pass `-O ^orphan_file`** for `sweetin`'s `4.14` kernel! Simultaneous mount
  proved **RAM page-cache incoherency** (`second.txt` invisible to `PEAK OS`) — why Android uses MTP!
- **Buses, DT, `PTY` & `W1C` (`4.B`/`4.C`):** `UART` (2-wire async), `I2C` (2-wire `SDA`/`SCL`,
  7-bit addr — saw `sweetin` `i2c-0..3`, empty `0-0028 nq-nci` vs `2-0028 wl2866d`!), `SPI` (4-wire
  `CS`, fastest full-duplex), `PCIe`, `USB`. DT = probe hint (not strict check). `PTY`/`termios`
  powers `ssh` `Ctrl+C`/window size. **`W1C` rule:** never RMW — write *only* the bit(s) to clear!
- **Parked (optional/advanced):** `Lab 4.7` (`F_FS` mini-`adbd`) & `Lab 4.8` (`F_MIDI`/`UAC2`/`UVC`).
