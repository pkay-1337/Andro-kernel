# Phase 3 — Building Your First Custom OS: Pure-C PID 1 & `initramfs` (BOARD)

> **Status:** DONE (`6/6` Labs + `3.B`! `devscan --apply` goes live inside Phase 4 PID 1!) ·
> **Next Chapter:** Phase 4 (`school/phase-04-usb-gadget-configfs/BOARD.md`) ·
> **Updated:** 2026-12-29
> **CRITICAL SAFETY:** Broken physical Volume Up/Down keys -> **STRICTLY `fastboot boot` (RAM-only)!**
> **NEVER** run `fastboot flash boot` or `fastboot flash recovery`! Keeping LineageOS untouched on
> flash guarantees `PANIC_TIMEOUT=5` / 10s Power hold always brings Android back safely!

---

## Phase 3 Roadmap (5 Labs + `3.B` Zoom-Out = 10 Checkboxes)

| Step | What You'll Build / Prove |
|---|---|
| **3.B** | Zoom out: `initrd` vs `initramfs`, `SysVinit`/`OpenRC`/`runit`/`systemd`/`launchd`/Android `init` |
| **Lab 3.1** | Write pure-Python `mkcpio.py` (`newc` format!) + `init_v1.c` + pack `test-boot-v1.img` |
| **Lab 3.2** | **FIRST BOOT** of SweetOS PID 1 via `fastboot boot`! *(Portfolio milestone: `sweetos`!)* |
| **Lab 3.3** | Write `devscan.c` — mini `udevd` scanning `/sys` and calling `mknod()` (no `devtmpfs`!) |
| **Lab 3.4** | Processes, `clone()`, `execve()`, orphans, zombies & `SIGCHLD` inside PID 1 |
| **Lab 3.5** | Mini boot-time hardware probe (`sysinfo` dump straight to `/dev/kmsg`) |

---

## Big Picture — Replacing ALL of Android With ONE Tiny C Binary!

In **Phase 2**, we saw Android 16's stage-1 `ramdisk.cpio.gz` only had `3` files (`3.30 MiB` static
`/init` + 2 `fstab`s) and 7 empty dirs. Today we **throw away all 1.5 GiB of Android** (Java, ART,
Binder, Zygote, SurfaceFlinger, SELinux policy!) and pack **ONE ~10 KiB freestanding C binary**
written by YOU as `/init` (**PID 1**)!

```text
  fastboot boot test-boot-v1.img      (loaded into DRAM over USB — UFS flash UNTOUCHED!)
         |
         v
  ABL parses ANDROID! v2 header -> starts prebuilt 4.14.357 kernel (`head.S`, x0 = DTB)
         |
         v
  Linux unpacks OUR initramfs.cpio.gz into root tmpfs -> runs OUR /init (PID 1 in EL0!)
         |-- mkdir /proc /sys /dev /tmp  ->  mount proc, sysfs, tmpfs
         |-- mknod /dev/null (1:3), /dev/zero (1:5), /dev/kmsg (1:11)  [NO devtmpfs!]
         |-- write "<0>SWEETOS: HELLO FROM PURE-C PID 1!\n" -> /dev/kmsg
         |-- print /proc/cmdline, /proc/meminfo, /proc/version -> /dev/kmsg
         +-- exit_group(0) -> Kernel panic ("Attempted to kill init!") -> panic=5 -> LineageOS!
```

### 4 Rules That Make PID 1 Totally Different From Normal Programs
1. **No parent:** Kernel thread `kernel_init()` starts PID 1 directly.
2. **Unkillable by default signals:** `SIGKILL` (`kill -9 1`) and `SIGSTOP` are *always* ignored!
3. **Adopts every orphan:** If a parent dies leaving children running, Linux hands them to PID 1 —
   so PID 1 must reap them with `wait4(-1, ...)` or zombies pile up!
4. **Exiting = Kernel Panic!** If PID 1 returns, calls `exit_group`, or crashes (`SIGSEGV`), Linux
   immediately panics (`Attempted to kill init!`) and — thanks to `panic=5` — auto-reboots back
   to untouched LineageOS!

> **Lab 2.4 Bonus Experiment:** Remember clean `adb reboot` did a PMIC hard/cold reset wiping
> `ramoops`? Exiting PID 1 triggers a **real kernel panic warm-reset** — so **Lab 3.2** tests
> *live* whether `console-ramoops-0` survives a panic on `sweetin`! (Even if it doesn't, Phase 4
> brings up **USB-C CDC-NCM** immediately for live shell output!)

---

## Current Experiment — Lab 3.1 (`mkcpio.py` + `init_v1.c` + `test-boot-v1.img`) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST — What Is CPIO `newc`?

**Why can't we just hand Linux a `.zip`, a `.tar.gz`, or a folder?**
When Linux finishes turning on the MMU and probing built-in drivers (~`1.47` s on `sweetin`!), it has
**no root filesystem mounted yet** — no `/system`, no `/data`, no `ext4` partition mounted! Yet it
needs to place files like `/init`, `/dev`, `/proc`, `/sys`, and `/tmp` into a brand-new RAM disk
(`rootfs` / `tmpfs`) so it can launch PID 1.

Linux could have built a `.zip` parser inside the kernel, OR a `.tar` parser — why did kernel
engineers pick **`cpio -H newc`** (specifically the **SVR4 portable format with no CRC**, wrapped
in `gzip`)?
1. **Tiny kernel parser:** `init/initramfs.c` parses the whole format as a **single streaming state
   machine** byte-by-byte as `gzip` decompresses it — zero seeking backward, zero central directory
   table (unlike `.zip`, whose directory sits at the *end* of the file!).
2. **Every Unix file type fits cleanly:** Regular files, empty directories, symlinks, AND even
   device nodes (`mknod` major/minor!) fit directly inside one flat header — classic `tar` had to
   bolt those on awkwardly over decades!
3. **Pure human-readable ASCII headers (zero endianness bugs!):** Remember how `dtb.img` is
   big-endian (`d0 0d fe ed`) while `boot.img` is little-endian? `cpio newc` stores every header
   number as **8 plain ASCII hex characters** (like `"000081ED"`). Little-endian ARM64, big-endian
   PowerPC, and x86-64 all read the exact same bytes!

**Big Picture — One Entry Laid Out Byte-by-Byte in the Stream:**
There is NO table of contents at the front or back. It is literally a daisy chain of entries sitting
back-to-back, ending with a fake sentinel file named `"TRAILER!!!"`:

```text
  [ Entry 1: "dev" directory (0 bytes of file data) ]
    +-- 110 bytes : ASCII header starting with "070701"
    +--   4 bytes : "dev\0"
    +--   0..3 B  : zero pad bytes (aligns end of header+filename to a 4-byte boundary!)
    +--   0 bytes : (no file data for a directory!)

  [ Entry 2: "init" executable binary (our compiled ARM64 ELF!) ]
    +-- 110 bytes : ASCII header starting with "070701"
    +--   5 bytes : "init\0"
    +--   0..3 B  : zero pad bytes (aligns end of header+filename to a 4-byte boundary!)
    +--   N bytes : raw ELF bytes of our compiled init_v1 binary!
    +--   0..3 B  : zero pad bytes (aligns end of file data to a 4-byte boundary!)

  ... repeat for every file / directory / symlink ...

  [ Final Sentinel Entry: "TRAILER!!!" ]
    +-- 110 bytes : ASCII header with filesize = 00000000
    +--  11 bytes : "TRAILER!!!\0"
    +--   3 bytes : zero pad bytes (110 + 11 = 121 -> 124!)
    +--  0..511 B : zero pad so total archive length is a multiple of 512 bytes (tape block!)
```

*(Once that whole flat byte stream is ready, we run `gzip -9` on it -> `initramfs.cpio.gz`! Remember
`CONFIG_RD_GZIP=y` from our Phase 0 `/proc/config.gz` check? That tells Linux how to decompress it!)*

**Zooming In — All 14 Pieces of the 110-Byte ASCII Header (`"070701"` + 13 × 8 hex chars):**
Notice `6 + (13 * 8) = 6 + 104 = 110` bytes total! Every numeric field is an **unsigned 32-bit
integer formatted as 8 uppercase hex chars (`f"{val:08X}"`)**:

| Offset | Len | Field | Plain-English Meaning (What We Put In `mkcpio.py`!) |
|---|---|---|---|
| `0` | `6` | `magic` | Always literal ASCII **`"070701"`** (`newc` = SVR4 portable, no CRC!). *(Magic `"070702"` adds a checksum; Linux `initramfs` uses `"070701"`.)* |
| `6` | `8` | `ino` | Fake unique inode number (`1`, `2`, `3`, ... — just increment per entry so Linux knows files aren't hardlinks to each other!) |
| `14` | `8` | `mode` | File **type** + **rwx permissions** packed together! See the 3 examples below! |
| `22` | `8` | `uid` | Owner user ID (`00000000` = `root`!) |
| `30` | `8` | `gid` | Owner group ID (`00000000` = `root`!) |
| `38` | `8` | `nlink` | Link count (`1` for a regular file, `2` for a directory!) |
| `46` | `8` | `mtime` | Modification Unix timestamp (`00000000` keeps builds deterministic/reproducible!) |
| `54` | `8` | `filesize` | Exact byte length of the **raw file payload** (`0` for dirs & `"TRAILER!!!"`!) |
| `62` | `8` | `devmajor` | Filesystem device major where the file *came from* (`00000000` is fine) |
| `70` | `8` | `devminor` | Filesystem device minor where the file *came from* (`00000000` is fine) |
| `78` | `8` | `rdevmajor` | **Only for device nodes** (`S_IFCHR`/`S_IFBLK`, like `/dev/kmsg` -> `1`)! Otherwise `0` |
| `86` | `8` | `rdevminor` | **Only for device nodes** (like `/dev/kmsg` -> `11` = `0x0B`)! Otherwise `0` |
| `94` | `8` | `namesize` | Byte length of the filename **including its trailing `'\0'` byte!** |
| `102` | `8` | `check` | Always **`00000000`** (`newc` has no CRC — `"070702"` would use this!) |

**Decoding `mode` (Just Like Phase 1B Bitfields — Octal Style!):**
In Unix, `mode` mixes the **file type** (upper bits) and **permissions** (bottom 9 bits = `rwx` for
owner/group/other):
- Regular executable (`/init`): `S_IFREG | 0o755` = `0o100000 | 0o755` = `0o100755` = **`"000081ED"`**
- Directory (`dev`, `proc`, `sys`): `S_IFDIR | 0o755` = `0o040000 | 0o755` = `0o040755` = **`"000041ED"`**
- Char device (`/dev/null`, `0666`): `S_IFCHR | 0o666` = `0o020000 | 0o666` = `0o020666` = **`"000021B6"`**

**Why does `0o100755` turn into `"000081ED"`? (Same 16 bits, just grouped in 3s vs 4s!)**
`mode` is a **16-bit number** packing **4 tiny fields** side by side:
- Bits `15..12` (4 bits) = **file type** (`1000`=file, `0100`=dir, `0010`=char dev)
- Bits `11..9`  (3 bits) = special flags (`setuid`/`setgid`/`sticky`, all `000` here)
- Bits `8..0`   (9 bits) = **permissions**: 3 bits each for **Owner / Group / Others**
  (`r=4`, `w=2`, `x=1`, so `7=111=rwx`, `5=101=r-x`, `6=110=rw-`)

In **octal (`0o...`)**, each digit is **3 bits** (great for `rwx`!). In **hex (`0x...`)** — which
`cpio newc` requires! — each digit is **4 bits**. Look at the *exact same 16 bits* for `/init`:
```text
  Grouped by 3 (octal):  1   000   000   111   101   101
  Octal digits:          1    0     0     7     5     5    ->  0o100755
                        \___/ \__/ \___________________/
                        type  spec   rwx   r-x   r-x

  EXACT same 16 bits, regrouped by 4 (hex for cpio!):
                         1000   0001   1110   1101
  Hex digits:              8      1      E      D          ->  0x81ED -> "000081ED"
```
Same exact trick for the other two:
```text
  dir (/dev):  0100 0001 1110 1101  ->  0x41ED  ->  "000041ED"  (only top 4 bits changed: 8->4!)
  char (null): 0010 0001 1011 0110  ->  0x21B6  ->  "000021B6"  (0o020000 | 0o666 = rw-rw-rw-!)
```
*(In Python, you don't convert by hand! You just write `f"{0o100755:08X}"` and Python prints
`"000081ED"` automatically!)*

*(Important `cpio` filename rule: store **relative** paths like `"init"`, `"dev"`, `"proc"` — NO
leading slash `"/init"`! Linux unpacks relative to the fresh root `/`!)*

*(Bonus insight — `"TRAILER!!!"` isn't a real file on your phone! As `init/initramfs.c` walks the
stream, seeing the name `"TRAILER!!!"` tells the kernel: "Stop! Archive is completely unpacked —
you can now hand off to `/init` as PID 1!")*

*(Why pad to 512 bytes at the very end? Classic 1970s magnetic tape drives read in 512-byte blocks;
padding the tail keeps tools like GNU `cpio -t` and `file` completely happy!)*

*(Note: in the `"TRAILER!!!"` entry, `nlink` is `1`, `ino`/`mode`/everything else is `0`, `namesize`
is `len(b"TRAILER!!!") + 1 = 11` = `"0000000B"`, and `filesize` is `0`.)*

*(Watch how closely this connects to Phase 2: Android 16's own `ramdisk.cpio.gz` that you unpacked
in Lab 2.2 used this **exact** `"070701"` format — we're writing the same container format Google
uses, just with our own ~60-line Python script!)*

### (b) Prediction Box `[VERIFIED!]`
1. Compared to Android 16's **`3,461,152`-byte** `/init` (Lab 2.2), roughly how many **bytes / KiB**
   will our pure-C `init_v1` binary be?
   > *idk you said our's will be around 10 kb*
   > **Fair call (we'll measure the exact byte count right after compiling!).** Watch the effect of
   > `-Wl,-z,max-page-size=4096` too — remember Lab 1.4!
2. Inside `mkcpio.py`, why must `namesize` equal **`len(name_bytes) + 1`**, and why do we pad
   **`110 + namesize`** (NOT just `namesize`!) up to a multiple of `4`?
   > *'\0' takes 1 byte in the name, it's not necessarily for any perticular reason i guess, probably some historical reason*
   > **`'\0'` -> NAILED IT!** **Padding -> AWESOME SURPRISE!** Look at `110 % 4`:
   > `110 = 4 * 27 + 2` (**remainder `2`!**). For `"dev\0"` (`namesize = 4`): padding only
   > `namesize` gives `0` pad bytes, so the next field lands at byte **`114` (MISALIGNED!)**.
   > Padding **`110 + namesize` (`114 -> 116`, `2` pad bytes!)** keeps every payload & next `"070701"`
   > header cleanly 4-byte aligned!
3. When `init_v1` calls `m_mknodat` to create `/dev/kmsg` (major `1`, minor `11`), what happens if
   we forget to mount `/sys` or forget `mknod` on `sweetin` (`CONFIG_DEVTMPFS=n`)?
   > *we won't be able to real our panic message*
   > **Sharp nuance!** Forgetting `mknod("/dev/kmsg")` breaks **our** `klog()` writes (`openat`
   > returns `-ENOENT = -2`!), **NOT** the kernel's own panic banner — Linux writes `Attempted to
   > kill init!` straight to `printk`/`ramoops` from kernel memory! And forgetting `/sys` still
   > lets hardcoded `mknod(1, 11)` work in `init_v1` — `/sys` becomes critical in **Lab 3.3
   > (`devscan.c`)** to discover all major:minor pairs dynamically!

### (c) Next Step — Fill In TODO Skeletons & Build `test-boot-v1.img`!
Skeletons created in `school/phase-03-first-os-pid1-initramfs/`:
- `mkcpio.py` — pure-Python `cpio newc` + `gzip -9` packer (`init`, `dev`, `proc`, `sys`, `tmp`)
- `init_v1.c` — pure-C PID 1 using our own Phase 1 `minilib.h` (`sys*`/`m_*` helpers!)
Once filled in, we compile `init_v1`, inspect `initramfs.cpio.gz` with `cpio -tv`, and pack
`test-boot-v1.img` with `mkbootimg` using our verified Phase 2 header v2 numbers!

---

## Lab 3.3 — `devscan.c`: Build Your Own Mini `udevd`! `[IN PROGRESS]`

### (a) Real-World Problem & Context FIRST — Why Is `/dev` Empty on `sweetin`?
On your Arch laptop, when Linux finishes probing drivers, `/dev/null`, `/dev/nvme0n1`, and
`/dev/dri/card0` magically exist before PID 1 runs because modern desktop kernels enable
**`CONFIG_DEVTMPFS=y`** (the kernel itself auto-creates `/dev/*` nodes!).

On `sweetin`'s prebuilt `4.14.357` kernel, **`CONFIG_DEVTMPFS` is OFF**! So when our pure-C PID 1
wakes up, `/dev` is **100% empty** — not even `/dev/null`, `/dev/dri/card0` (OLED display!),
`/dev/input/event4` (touchscreen!), or `/dev/block/mmcblk0p1` (238 GiB SD card!) exists yet!
That means **if you want to paint pixels in Phase 8 or mount your SD card in Phase 7/16, YOUR PID 1
has to build `/dev/*` itself!**

That exact job is what **`udevd`** (Arch Linux), **`mdev`** (Alpine/BusyBox), and **`ueventd`**
(Android!) do at boot — and in this lab, you're going to write your own tiny version in ~120 lines
of pure C (reusing `minilib.h`!).

### (b) Plain Step-by-Step Walkthrough — How Kernel Exposes Every Device in `/sys`
Whenever a built-in driver probes a hardware device that needs a `/dev` node (e.g., `goodix_ts`,
`msm_drm`, `ufshc`, `mem`), the kernel creates a folder inside **`/sys/devices/...`** containing
two tiny virtual ASCII files:
- **`dev`** — literally `"MAJOR:MINOR\n"`, for example `"226:0\n"` (`card0`) or `"1:11\n"` (`kmsg`)!
- **`uevent`** — key-value metadata lines like:
  ```text
  MAJOR=226
  MINOR=0
  DEVNAME=dri/card0
  ```

So our `devscan.c` algorithm is one clean recursive walk over `/sys/devices`:
```text
  walk("/sys/devices"):
    openat(dir) -> loop getdents64():
      skip "." and ".."
      if entry is a subdirectory (DT_DIR):
          recurse into subdir!
      if entry is a file named "dev":
          1. read "MAJOR:MINOR" from "<dir>/dev"
          2. read "DEVNAME=..." from "<dir>/uevent" (if present!)
          3. char vs block? check if path contains "/block/" -> S_IFBLK, else S_IFCHR!
          4. mkdir_p parent folder under "/dev/" (e.g., "/dev/dri", "/dev/input", "/dev/block")
          5. mknodat(AT_FDCWD, "/dev/<DEVNAME>", type | 0600, makedev_new(maj, min))
```
*(Because `ramoops` wipes on cold reset, we'll run `devscan` first in **`--dry-run` mode** over
`adb` on Android — printing every `/dev/... c/b MAJOR:MINOR` it finds without touching Android's
real `/dev`! — and later drop `devscan` straight into SweetOS PID 1!)*

### (c) Prediction Box `[VERIFIED!]`
1. Roughly how many `dev` nodes (`MAJOR:MINOR` files) do you think live under `/sys/devices` on
   `sweetin` right now (`~50`, `~300`, or `~2,000`)?
   > *around 300* — **Awesome guess! We'll measure the exact live count with `devscan --dry-run`!**
2. Why does our walker scan **`/sys/devices`** using only **`DT_DIR`** (never following `DT_LNK`
   symlinks), instead of recursively following every entry in `/sys/class`?
   > *we only care about them* — **Close, AND a huge trap!** `sysfs` is packed with **circular
   > symlinks** (`device -> ../../...`, `subsystem -> ../../../class/...`)! Following `DT_LNK`
   > triggers **infinite loops & duplicate nodes**; walking real `DT_DIR` dirs inside `/sys/devices`
   > visits every hardware device **exactly once**!
3. Why do we read **`DEVNAME=...`** from `uevent` instead of just naming every node
   `/dev/<foldername>`?
   > *they can be diffrent probably* — **NAILED IT!** Folder `card0` -> `DEVNAME=dri/card0`
   > (`/dev/dri/card0`), folder `event4` -> `DEVNAME=input/event4` (`/dev/input/event4`)!

### (d) Skeleton Created — `school/phase-03-first-os-pid1-initramfs/devscan.c`
Dry-run by default (safe over `adb` — pass `--apply` inside SweetOS PID 1 to call `m_mknodat`!).
5 small TODOs: `parse_maj_min`, `parse_devname`, `contains_str`, `mkdir_parents`, `handle_device`
(plus `walk_sys`!).

---

## Lab 3.5 — `sysinfo_probe.c`: Mini Boot-Time Hardware Probe! `[DONE!]`

### (a) Real-World Problem & Context FIRST
Tomorrow in **Phase 4**, when SweetOS boots with zero Android, it needs a quick self-check at startup:
*"Which CPU cores woke up? Where is physical RAM? How full/warm is the battery? Is the OLED panel
connected at 120 Hz? What USB gadget controller (`UDC`) should I bind `configfs` to?"*
All of that lives as tiny virtual ASCII files under `/proc` and `/sys` — zero special drivers or
`libc` needed!

### (b) Plain Step-by-Step Walkthrough
- **Why loop `m_read()` instead of calling it once?** Remember `init_v1.c` read only `511` bytes
  once (fine for `/proc/uptime`!). Files like **`/proc/cpuinfo`** and **`/proc/iomem`** are
  several kilobytes — **loop `while ((n = m_read(fd, buf, sizeof(buf))) > 0)`** and write `n` bytes
  straight to `fd=1`! *(No `'\0'` needed when calling `m_write(1, buf, (usize)n)` directly!)*
- **Security twist on `/proc/iomem`:** Run **once without `su`** and **once with `su`!** Watch how
  Linux hides real physical DRAM addresses from unprivileged `EL0` users!

### (c) Prediction Box `[PENDING]`
1. Inside `/sys/class/power_supply/battery/`, what **units** are `voltage_now` (Volts? mV? **µV**?)
   and `temp` (°C? **tenths of °C**?)?
2. Inside `/proc/cpuinfo`, what **`CPU part`** hex codes distinguish your 6 Silver cores from your
   2 Gold cores?
3. When you read `/proc/self/maps` of your tiny `~3 KiB` `sysinfo_probe`, roughly how many lines
   will it have (compared to a normal dynamic app like `/system/bin/ls`)?

---

## 3.B Beyond Your Phone — Universal Init Systems & Early Userspace

### 1. `initrd` vs `initramfs`
- **`initrd` (old):** fixed-size pretend block device in RAM (required a real filesystem driver
  like `ext2` inside the kernel + double caching!).
- **`initramfs` (modern — what we built in `mkcpio.py`!):** gzipped `cpio newc` unpacked straight
  into in-RAM `rootfs` (`tmpfs`/`ramfs`). Zero fake disk, grows/shrinks dynamically, tiny kernel
  parser!

### 2. The PID 1 Family Compared
| Init System | Used By | Style / Key Idea |
|---|---|---|
| **`SysVinit`** | Classic Unix / old Debian | Sequential shell scripts (`/etc/rc.d/`), runlevels `0..6` |
| **`OpenRC` / `runit` / `s6`** | Alpine, Void, postmarketOS | Lightweight, modular service supervision (great for `4.14`!) |
| **`systemd`** | Arch, Debian, Fedora, Ubuntu | Parallel deps + socket activation + cgroups + `journald` + `udevd` |
| **Android `init`** | Android / LineageOS | Declarative `.rc` triggers + property service + SELinux transitions |
| **macOS `launchd`** | macOS / iOS | Unified daemon supervisor + Mach IPC socket activation |
| **SweetOS `init_v1`** | **`sweetin` (by YOU!)** | **2.8 KiB pure-C PID 1 (`svc #0`, zero `libc`!)** |

### 3. Unix Job Control (Prepping Phase 4's USB Shell!)
- **Session (`setsid`):** owns a controlling terminal (TTY).
- **Process group (`setpgid`):** lets Ctrl+C (`SIGINT`) hit the *whole foreground pipeline* (e.g.,
  `cat | grep`), not just one process!
- **Signals:** `SIGHUP` (terminal closed), `SIGINT` (Ctrl+C), `SIGTTOU`/`SIGTTIN` (background job
  tried to touch the TTY).

### Quick 2-Question Check to Wrap Phase 3 (`DONE!`) `[VERIFIED!]`
1. Why is **Alpine Linux (OpenRC)** able to boot cleanly on our prebuilt `4.14` kernel while
   **Arch Linux ARM (`systemd`)** waits for our Phase 10 custom kernel?
   > *they need some kernel feature which were not activated when the kernel was compiled*
   > **100% RIGHT!** Prebuilt `4.14` disabled `DEVTMPFS`, `CGROUP_PIDS`, `FHANDLE`, `AUTOFS4_FS`,
   > `FANOTIFY`, `POSIX_MQUEUE`, `PID_NS`/`IPC_NS`/`USER_NS` — Alpine (`OpenRC` + `musl`) doesn't
   > need them; `systemd` does! (Unlocked in **Phase 10**!)
2. Why did `sysinfo_probe` get **`-13` (`-EACCES`)** on `/proc/iomem` and `/sys/class/...` before
   running as root?
   > *only root has access to them, they are critical files and shouldn't be messed with hence protected?*
   > **100% RIGHT!** Protected by DAC permissions (`root`-only) + Android SELinux (`Enforcing`) —
   > hiding physical RAM addresses (KASLR!) and hardware knobs from normal `EL0` apps!
---

## Live Discoveries & Gotchas
- **Lab 3.4 (`procs_lab.c` — `clone()`, orphans, zombies, `SIGCHLD`, crash!) `[DONE!]`:**
  - `rt_sigaction(SIGCHLD)` returned **`0`** using ARM64 vDSO `sigtramp` (`sa_flags=0`,
    `sa_restorer=NULL`); `g_sigchld_count=1` fired cleanly! (Caught `sig++` vs `g_sigchld_count++`!)
  - **Demo A (orphan):** caught live multicore race + stale cached `my_ppid` snapshot! After adding
    `sleep_ms(100)` + re-calling `sys0(SYS_getppid)`, watched **`ppid: 4321 -> New ppid: 1`**!
    (`child2` exited `code=11`, `raw status=0xb00`.)
  - **Demo B (zombie `'Z'`):** `state=Z` **both before AND after `kill -9`**! `/proc/4339/stat`
    proved **`vsize=0, rss=0`** and final `exit_code = 10752` (`0x2a00` = `42 << 8`)! After
    `wait4()`: `gone (already reaped!)`.
  - **Demo C (child `NULL` deref):** `pid=4352` died **`KILLED by sig=11 core=0 (raw status=0xb)`**
    while parent survived cleanly! (`core=0` because default `RLIMIT_CORE=0` on Android.)
- **Lab 3.3 (`devscan.c` — mini `udevd`, zero `libc`!) `[DONE!]`:**
  - Verified live on `sweetin` (dry-run over `adb`, zero writes to `/dev`!):
    **`total=525` (`char=324`, `block=201`)**! (Right next to `~300` guess — literally nailed
    `char=324`!)
  - Spotted real SoC devices: `/dev/lirc0` (`246:0`, IR blaster!), `/dev/subsys_cdsp` (`237:1`),
    `/dev/subsys_npu` (`237:4`), `/dev/gpiochip0` (`254:0`), `/dev/i2c-3` (`89:3`),
    `/dev/video32..34` (`81:32..34`), `/dev/media0` (`247:0`), `/dev/iceufs` (`503:0`).
  - **Key device nodes confirmed!** `sde49` (`b 259:52`, boot!), `mmcblk0p1` (`b 179:1`, 238 GiB
    SD card!), `dri/card0` (`c 226:0`, 120 Hz OLED!), `dri/renderD128` (`c 226:128`), `kmsg`
    (`c 1:11`), `input/event4` (`c 13:68`, `goodix_ts` touch!).
  - **Linux vs Android `/dev` quirk:** `uevent` gives standard Linux `DEVNAME=sde49` /
    `mmcblk0p1` — Android's `ueventd` deliberately prepends `/dev/block/`!
  - Bugs squashed: `||` -> `&&`, `u32`/`u16` `< 0` unsigned trap -> `i64`, `dir_len` ->
    `sizeof(path)`, `tmp[i] = '\0'` + `for` loop in `mkdir_parents`, checking `parse_*` returns!

## Lab 3.4 — Processes, `clone()`, Orphans, Zombies & `SIGCHLD`! `[DONE!]`

### (a) Real-World Problem & Context FIRST — Why PID 1 Is a Babysitter!
In **Phase 4** (tomorrow!), our SweetOS PID 1 will spawn child processes: a USB-C shell (`sweetsh`),
an HTTP dashboard, and eventually **Alpine Linux**! In Unix/Linux, **every process comes from a
parent splitting itself in two** — and **every dead process leaves behind a tiny kernel record**
(its PID + exit code) until its parent collects ("reaps") it with `wait4()`.

If a program forgets to reap dead children, **zombies (`Z` state)** pile up forever until the PID
table runs dry. And if a *parent* dies while its own children are still running, those **orphans**
need a new foster parent — so Linux hands them to **PID 1** (or the nearest subreaper)!

### (b) Plain Step-by-Step Walkthrough — 3 States & No `fork()` on ARM64!
- **ARM64 trap:** Unlike classic x86 tutorials, ARM64 Linux has **NO `fork()` syscall**! Instead,
  we call **`clone(SIGCHLD, 0, 0, 0, 0)`** (`SYS_clone = 220`, `SIGCHLD = 17`!).
  - In the **parent**, `m_clone()` returns the **new child's PID** (`> 0`).
  - In the **child**, `m_clone()` returns **`0`** (exact same fork magic — copy-on-write!).
- **Anatomy of a child's life (and death!):**
  ```text
    Parent: clone(SIGCHLD, 0, 0, 0, 0)
         |
         +--> Child runs (returns 0) -> calls m_exit(11) [or crashes SIGSEGV=11!]
         |                                  |
         |                          kernel frees RAM & fds,
         |                          keeps task_struct + exit_code!
         |                          state in /proc/<pid>/stat = 'Z' (ZOMBIE!)
         |                          sends SIGCHLD (17) to Parent!
         v
    Parent calls wait4(pid, &status, 0, NULL)
         |
         +--> reads `status` (exit code in bits 15..8! signal in bits 6..0!)
         +--> kernel frees the zombie's task_struct & PID!
  ```
- **Decoding `wait4`'s packed `int status` (Phase 1B bitfields again!):**
  - If exited normally (`(status & 0x7f) == 0`): exit code = **`(status >> 8) & 0xff`**!
  - If killed by signal (`(status & 0x7f) != 0`): signal number = **`status & 0x7f`** (e.g., `11`
    = `SIGSEGV`!).
- **Watch it live over `adb`!** (We can run `procs_lab` right on `sweetin` — PIDs, states,
  orphans, zombies, `SIGCHLD`, and intentional child `SIGSEGV` crash vs survival!)

### (c) Prediction Box `[VERIFIED!]`
1. Suppose Child 2 spawns a **grandchild** (which sleeps 2s), and **Child 2 exits immediately**
   while the grandchild is still asleep. When the grandchild wakes up and calls `getppid()`, who
   will its parent PID be? *(Wait: on Android `adb shell`, could it be `1` or something else?)*
   > *1* — **Right idea!** PID `1` unless a closer parent enabled `PR_SET_CHILD_SUBREAPER` — we'll
   > verify live on LineageOS!
2. When Child 3 calls `m_exit(42)` while the parent intentionally **sleeps 2 seconds before calling
   `wait4()`**, does Child 3 still consume **RAM** (its heap/stack), or only a tiny **kernel PID
   slot**? And what happens if you try `kill -9` on a zombie `Z`?
   > *i don't think it consumes ram. Zombies are already dead no dyine again. stays zombies until PID1 takes it.*
   > **100% BULLSEYE (and best quote ever)!** Only a tiny kernel `task_struct` PID/exit slot remains;
   > `kill -9` does nothing! (Tiny sharpen: its *direct* parent reaps it first — PID 1 inherits it
   > only if its parent dies too!)
3. If we deliberately dereference `NULL` (`*(volatile int *)0 = 1;`) inside a **child process**,
   does the parent keep running (and what `status` integer does `wait4()` return)? Compare that to
   dereferencing `NULL` inside **PID 1**!
   > *Ofc parent keeps running, If it's pid 1, We crash*
   > **100% BULLSEYE!** Parent keeps running and reads signal **`11` (`SIGSEGV`)** from `status`!
   > Inside PID 1 -> instant kernel panic!

### (d) Skeleton Ready — `school/phase-03-first-os-pid1-initramfs/procs_lab.c`
4 tiny TODOs (`on_sigchld`, orphan grandchild, zombie `'Z'` + `kill -9` test, child `NULL` crash!).
Runs safely live over `adb` — zero kernel panic since parent is NOT PID 1!
- **Lab 3.1 (`mkcpio.py` + `init_v1` + `test-boot-v1.img`) `[DONE!]`:**
  - `init_v1` compiled to **`2,888` bytes** (**`1,198×` smaller** than Android 16's `3,461,152`-byte
    `/init`!). Caught Clang's harmless `-no-pie` unused-flag warning (dropped from compile line!).
  - `mkcpio.py` bugs caught & fixed: `b"0"` (`0x30`) -> `b"\x00"`, and `4 - (l)` -> `(4 - l) % 4`!
  - `initramfs.cpio` = **`4,096` B** (`8 blocks`, verified cleanly by GNU `cpio -tv`!),
    `initramfs.cpio.gz` = **`1,450` B** (**`1,076×` smaller** than LineageOS's `1,560,897`-byte
    ramdisk!). `test-boot-v1.img` = **`18M`** — header matched backup `boot.img` byte-for-byte
    (`ver=2`, `hdr_sz=1660`, `os=0x200001ac`, `k_addr=0x8000`, `r_addr=0x1000000`, `dtb=0x1f00000`).
- **Lab 3.2 (FIRST SweetOS Boot on Snapdragon 732G!) `[DONE!]`:**
  - **FIRST `fastboot boot test-boot-v1.img` (RAM-only!):** booted SweetOS PID 1, exited `77`, and
    `panic=5` auto-rebooted cleanly back to untouched LineageOS!
  - **`ramoops` panic finding (incl. `reboot=w` test!):** `/sys/fs/pstore/` came up **EMPTY** even
    after a real kernel panic **AND** even with **`reboot=w`** added to `--cmdline`! `dmesg` caught
    exact PMIC lines: `ramoops: attached 0x400000@0xb0000000`, `Power-off reason: PS_HOLD`,
    `Power-on reason: Triggered from Hard Reset and 'cold' boot`! (Case closed: Qualcomm's
    `PM6150`/ABL forces a cold reset regardless — Phase 4's USB-C shell gives live output!)
  - **UNDENIABLE PHYSICAL PROOF (Morse code SOS!):** Wrote ASCII `"80"` / `"1"` / `"0"` straight
    to `/sys/class/leds/led:torch_0/brightness` & `led:switch_0/brightness` from pure-C PID 1 ->
    **REAL `sweetin` camera torch blinked SOS (`• • • — — — • • •`, `100×` loop!) with ZERO Android
    running!!** (Final SOS build: `init_v1` = **`3,560` B**, `initramfs.cpio` = `4,608` B,
    `initramfs.cpio.gz` = **`1,704` B**, `test-boot-v1.img` = `18,796,544` B!)

## Q&A (Confusions Cleared Up)

- **Q: What is the MMU?**
  **A:** **Memory Management Unit** — a real piece of **hardware inside the CPU** that sits
  between your CPU core and physical RAM, intercepting *every* instruction fetch, `ldr`, and `str`:
  1. **Translates Virtual -> Physical addresses:** Every program gets its own private fake address
     space (via page tables pointed to by `TTBR0_EL1` for `EL0` apps, `TTBR1_EL1` for `EL1` Linux).
     Two apps can both use `0x400000` without ever overwriting each other!
  2. **Enforces permissions in hardware:** Each 4 KiB page carries `r`/`w`/`x`/`EL0` flags. You saw
     this live in **Lab 1.4**: writing `42` to `.rodata` (`r--p`) made the MMU fire a hardware
     Data Abort -> Linux delivered **`SIGSEGV`**!
  *(At boot, `ABL` hands control to `head.S` with the **MMU OFF** — raw physical RAM! `head.S` builds
  initial page tables, flips the MMU ON, runs `isb`, and only then launches your PID 1!)*
- **Q: What is a "RAM disk" (`rootfs` / `tmpfs`)?**
  **A:** A **filesystem that lives completely inside RAM (volatile memory)** instead of on UFS
  flash, an SSD, or an SD card! You can `mkdir`, `open`, `read`, `write`, and execute `/init` just
  like on a real disk — blazing fast, and completely gone the instant power turns off!
  - **Why Linux uses one at boot:** Early on, your real encrypted `/data` or `/system` partitions
    aren't mounted yet (sometimes the storage driver isn't even ready!). So Linux mounts an empty
    in-RAM filesystem as `/` (called **`rootfs`**, powered by **`tmpfs`**/`ramfs`), unpacks
    `initramfs.cpio.gz` into it, and runs `/init` right out of RAM!
  - **Classic `initrd` vs modern `initramfs` (`3.B` preview):** Old `initrd` faked an entire
    fixed-size hard drive in RAM (needing an `ext2` driver + block layer). Modern `initramfs`
    skips the fake drive completely — files sit straight in Linux's in-RAM file cache (`tmpfs`/
    `ramfs`) and shrink/grow dynamically!

- **Q: When did `/sys/class/leds/...` and `/proc/meminfo` get created if `init_v1` didn't create them?**
  **A:** They are **not real files** on disk or in `cpio`!
  - During the **`1.47` s** *before* PID 1 even launches (Lab 2.6!), Linux reads `dtb.img` and runs
    every built-in driver's `probe()` (e.g., `pm6150l` LED driver, `dwc3`, `ufshc`). Each driver
    registers its live C structs (`kobject`s) inside the kernel's memory in `EL1`.
  - Calling **`mount("sysfs", "/sys", ...)`** or **`mount("proc", "/proc", ...)`** doesn't create
    or copy files — it just **opens a live window** into those existing kernel structs! When you
    `read("/proc/meminfo")`, Linux formats the ASCII text *on the fly* right that microsecond!
  - *(Why `/dev` is special: `CONFIG_DEVTMPFS=n` means `/dev` stays empty until **we** scan `/sys`
    and call `mknod()` in Lab 3.3 `devscan.c`!)*

- **Lab 3.5 (`sysinfo_probe.c`, `7,136` B, zero `libc`!) `[DONE!]`:**
  - Caught non-root **`-13` (`-EACCES`)** across `/proc/iomem`, battery, OLED, and `/sys/class/udc`
    — running as `su` root cleared every single one!
  - Bugs squashed: `while (n <= 0)` -> `while (n > 0)` in `dump_file`, extra `m_getdents64` before
    `for (;;)` loop in `list_dir` (consumed entire directory before loop ran!), plus `m_close()`.

## Key Takeaways (Updated as Phase 3 Progresses)
- **`cpio newc` (`"070701"`):** pure ASCII hex header (`110` B); `110 % 4 = 2`, so pad
  `110 + namesize` (not `namesize` alone!); `"TRAILER!!!"` + `512`-byte tail; Unix `mode` is 16 bits
  grouped by 3s (octal `0o100755`) vs 4s (hex `"000081ED"`).
- **SweetOS PID 1 booted on real Snapdragon 732G!** `init_v1` = **`2,888` B** base (`1,198×` smaller
  than Android 16's `3.30 MiB` `/init`!), `cpio.gz` = **`1,450` B** (`1,076×` smaller!).
- **`ramoops` case closed:** even on `panic=5` + `reboot=w`, `PM6150` forces a `PS_HOLD` cold/hard
  reset wiping `0xB0000000` -> proved PID 1 live by blinking rear torch SOS (`led:torch_0` +
  `led:switch_0`), moving to **Phase 4 USB-C CDC-NCM** for live interactive logs!
- **`sysfs`/`procfs`:** NOT real files on disk — live `kobject` windows created by built-in drivers
  during the `1.47s` pre-PID 1 probe! `devscan.c` discovered **`525` nodes** (`324` char, `201`
  block); Android `ueventd` prepends `/dev/block/` while raw kernel `uevent` gives `DEVNAME=sde49`.
- **ARM64 processes & signals:** `clone(SIGCHLD, 0, 0, 0, 0)` (no `fork()`!), `rt_sigaction(134)`
  uses vDSO `sigtramp` (`sa_flags=0`, `sa_restorer=NULL`); orphans reparent to PID `1`; zombies
  (`state=Z`) hold `vsize=0, rss=0` and ignore `kill -9` until `wait4()` decodes `status`!
- **Init systems (`3.B`):** `initrd` (fake block device) vs `initramfs` (`cpio` -> `rootfs`);
  Alpine (`OpenRC`) fits prebuilt `4.14`, Arch (`systemd`) waits for Phase 10 custom kernel!
