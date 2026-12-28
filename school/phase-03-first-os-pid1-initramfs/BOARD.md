# Phase 3 — Building Your First Custom OS: Pure-C PID 1 & `initramfs` (BOARD)

> **Status:** In Progress · **Current Lab:** Lab 3.1 (`mkcpio.py` + `init_v1.c` + `test-boot-v1.img`!) ·
> **Updated:** 2026-12-28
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
Linux's `init/initramfs.c` does **NOT** understand `.zip` or `.tar`! It unpacks **`cpio -H newc`**
(compressed with `gzip`), which is literally the simplest archive format ever invented — just a
flat stream of **ASCII headers + filenames + raw bytes**, all padded to **4-byte boundaries**:

```text
  [ 110-byte ASCII header starting with "070701" ]
  [ filename + '\x00' ]   (padded with '\x00' so 110 + len(name)+1 is multiple of 4!)
  [ file bytes ]          (padded with '\x00' so len(data) is multiple of 4!)
  ... repeat for every file ...
  [ sentinel entry named "TRAILER!!!" with filesize = 0 ]  (padded to 512 bytes!)
```
Each 110-byte header is `"070701"` followed by **13 fields of 8 uppercase hex chars** (`13*8 =
104`; `6 + 104 = 110`!):
```text
  ino, mode, uid, gid, nlink, mtime, filesize, devmajor, devminor, rdevmajor, rdevminor,
  namesize (includes trailing '\0'!), check (always 0)
```
*(In `mode`: regular executable `/init` = `0o100755` (`S_IFREG | 0755`)!)*

### (b) Prediction Box `[PENDING]`
1. Compared to Android 16's **`3,461,152`-byte** `/init` (Lab 2.2), roughly how many **bytes / KiB**
   will our pure-C `init_v1` binary be?
2. Inside `mkcpio.py`, why must `namesize` equal **`len(name_bytes) + 1`**, and why do we pad
   **`110 + namesize`** (NOT just `namesize`!) up to a multiple of `4`?
3. When `init_v1` calls `m_mknodat` to create `/dev/kmsg` (major `1`, minor `11`), what happens if
   we forget to mount `/sys` or forget `mknod` on `sweetin` (`CONFIG_DEVTMPFS=n`)?

### (c) Next Step — Write `mkcpio.py` + `init_v1.c` Together!
Once you drop your 3 predictions above, tell me if you want **clean TODO skeletons** for `mkcpio.py`
and `init_v1.c` (using our own **Phase 1 `minilib.h`**!). Then we pack `test-boot-v1.img` with
`mkbootimg` using our exact verified Phase 2 header v2 numbers (`page_size=4096`,
`kernel_offset=0x8000`, `ramdisk_offset=0x1000000`, `tags_offset=0x100`, `dtb_offset=0x1f00000`)!

---

## Live Discoveries & Gotchas
*(Will record our FIRST SweetOS boot logs and `ramoops` panic test right here!)*

## Q&A (Confusions Cleared Up)
*(Will grow as questions come up!)*

## Key Takeaways (Updated as Phase 3 Progresses)
*(Will distill each lab's proof right here!)*
