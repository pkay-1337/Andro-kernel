# Sweet OS Engineering — Progress Tracker

> **Student Profile:** Comfortable in C · Beginner to OS/Kernel internals · Learning by experimenting
> **Device:** Redmi Note 10 Pro Max (`sweetin` / `M2101K6P`, serial `6e8b3405`, Snapdragon 732G)
> **Host:** Arch Linux · i3-1115G4 (2C/4T) · 7.5 GiB RAM (+4 GiB swap) · ~84 GiB free disk
> **Syllabus:** [SWEET_OS_SYLLABUS.md](SWEET_OS_SYLLABUS.md) (2,923 lines — Phases 0–16 + `X.B` Universal Topics + Appendices A–G)
> **AI Tutor Brief:** [TUTOR.md](TUTOR.md) (includes `BOARD.md` living whiteboard protocol!)
> **Phase Work & Whiteboards:** `school/<phase-folder>/` (each phase has its own `BOARD.md`!)
> **Started:** 2026-12-22
> **Last Updated:** 2027-01-01

---

## Live Resume State (Update at the End of Every Session!)

- **Current Phase:** `Phase 5 — Memory Management & ARM64 39-Bit Virtual Memory Internals` (`5/14` — `5.B` + Labs 5.1–5.4 DONE Jan 1!)
- **Next Action:** **Lab 5.5 (`sweetalloc.c` — `malloc()`/`free()` from `mmap()`, unlocks `[sweetalloc repo]`!)** — 3 predictions waiting in `phase-05-virtual-memory/BOARD.md`! *(Then Labs 5.6–5.8 -> wrap Phase 5!)*
- **Active Kernel on Phone:** `4.14.357-openela-dvstrg-kns-g7a173ea96171` (prebuilt LineageOS 23.2 / KernelSU Next)
- **Custom Kernel Built Yet?:** `No` (planned in Phase 10, target **Feb 9–18**)
- **Pace Status (Target: Mar 31, 2027):** **`AHEAD`!!** (**Still ahead of schedule!** Measured real Kryo 470 silicon cache hierarchy on Jan 1! **2 free holiday days left: Sat Jan 2 & Sun Jan 3!**)
- **Total Logged Hours:** `~34.0 hrs` (Sessions 1–17) / `~200 hrs` target
- **Open Questions / Blockers:** **Replacement Vol+ / Vol- keys ordered (arriving Jan 2!)** — keep strict RAM-only `fastboot boot` rule until both buttons are installed & tested! Note: `PEAK OS` drains battery idle (no suspend-to-RAM / `cont-splash` ON / `DWC3` active).
- **Last Completed Lab:** **Lab 5.4 (`cache_probe.c` — Silver `32K`/`128K` vs Gold `64K`/`256K`, shared `1 MiB` L3, `163–166 ns` DRAM, `64 B` cache line!)**

---

## Target Pace Tracker (Goal: Job-Ready + Capstone by **2027-03-31**)

> **Rules:** ~5–6 focused hrs/day during **holiday through Sun Jan 3** (office starts **Mon Jan 4, 2027**!), then **~1.5–2 hrs/day avg** with office (**Jan 4–Mar 31**, ~130–175 hrs). Tutor checks **today's date vs Target End** at every session start/end (`AHEAD` / `ON PACE` / `SLIGHTLY BEHIND` / `BEHIND — adjust!`). Zero guilt — adjust honestly if office gets busy!

| Window | Target Phase(s) | Est. Hours | Actual Hours | Completed? | Pace Note |
|---|---|---|---|---|---|
| **Dec 22–24** *(pre-sprint)* | Phase 0 + Phase 1 (Labs 1.1–1.4) | ~4 | ~3.5 | `[~]` | Setup + Phase 0 done, Phase 1 `5/13` |
| **Dec 25–26** *(chhuti D1–D2)* | Phase 1 finish + **Phase 1B** (`bitops.h`, C gauntlet) + **Phase 1.5** (ARM64 asm!) + **Phase 2** | ~16 | ~10.5 | `[x]` | **ALL 4 DONE + `minilib` LIVE by Dec 28 PM!** |
| **Dec 27–28** *(chhuti D3–D4)* | **Phase 3** (Pure-C PID 1 booted on `sweetin`!) | ~10 | ~6.5 | `[x]` | **DONE Dec 29 PM!** (SOS + `devscan` + `procs_lab` + `sysinfo`!) |
| **Dec 29–31** *(chhuti D5–D7)* | **Phase 4** (USB-C NCM shell, HTTP, `musl`/BusyBox) | ~14 | ~9.0 | `[x]` | **CORE `12/14` DONE Dec 30 PM — FULL DAY AHEAD!** |
| **Jan 1–3** *(chhuti D8–D10, incl. Sun!)* | **Phase 5** (VM/CoW/`pagemap`/caches/`sweetalloc` — + buffer / Alpine trophy!) | ~12 | ~4.5 | `[~]` | **`5.B` + Labs 5.1–5.4 DONE Jan 1 — STILL AHEAD!** |
| **Jan 4–12** *(office)* | **Phase 6** (Sched, IRQs/GICv3, barriers, futex) | ~14 | — | `[ ]` | |
| **Jan 13–21** *(office)* | **Phase 7** (VFS, `ext4`, `epoll`, **Alpine Lab 16.3!**) | ~14 | — | `[ ]` | |
| **Jan 22–31** *(office)* | **Phase 8** (120 Hz OLED DRM, VT100, touch, haptics) | ~16 | — | `[ ]` | |
| **Feb 1–8** *(office)* | **Phase 9** (Net, Netlink, IPC, **WLAN `my_iw.c`**) | ~12 | — | `[ ]` | |
| **Feb 9–18** *(office)* | **Phase 10** (Build custom **`sweet` 4.14 kernel**!) | ~16 | — | `[ ]` | Big milestone! |
| **Feb 19–28** *(office)* | **Phase 11** (`.ko` `/dev/sweetring` + **`sweetwifi.ko`**!) | ~18 | — | `[ ]` | Job-ready threshold! |
| **Mar 1–10** *(office)* | **Phase 12** (`tracefs`, `kprobes`, **raw eBPF**, `perf`) | ~14 | — | `[ ]` | |
| **Mar 11–18** *(office)* | **Phase 13** (`sweetbox`, `seccomp`, SELinux, `pKVM`) | ~12 | — | `[ ]` | |
| **Mar 19–24** *(office)* | **Phase 14** (Android internals + raw C **Binder**) | ~10 | — | `[ ]` | |
| **Mar 25–31** *(office)* | **Phase 15** (1 polished Capstone + **ATS resume bullets**) | ~16 | — | `[ ]` | Apply to roles! |
| **April+ (bonus)** | Remaining Phase 16 distros + Appendices G & H | optional | — | `[ ]` | |

> **Slippage rule:** If behind by `> 4 days`, skip `[OPTIONAL]` labs first (Labs 4.8, 8.8, 12.6, bonus gadgets) — never skip core labs!

---

## Overall Phase Dashboard

| Phase | Title | Status | Checkboxes Done |
|---|---|---|---|
| **0** | Lab Setup, Safety Architecture & Hardware Reconnaissance | `[x]` Done | 9 / 9 |
| **1** | Freestanding C, ELF Internals & Raw ARM64 Syscalls | `[x]` Done | 13 / 13 |
| **1B** | Embedded C & Bitwise Gauntlet (Systems & Driver Prep) | `[x]` Done | 9 / 9 |
| **1.5** | ARM64 Assembly Crash Course (`x86-64` -> `AArch64` Bridge) | `[x]` Done | 7 / 7 |
| **2** | Boot Chain Forensics, `boot.img` v2, Device Trees & `ramoops` | `[x]` Done | 11 / 11 |
| **3** | Building Your First Custom OS: Pure-C PID 1 & `initramfs` | `[x]` Done | 9 / 10 |
| **4** | USB-C Gadget Engineering (`configfs`, NCM, FunctionFS, HID, Storage) | `[x]` Done | 12 / 14 |
| **5** | Memory Management & ARM64 39-Bit Virtual Memory Internals | `[~]` In Progress | 5 / 14 |
| **6** | Scheduling, Interrupts, Concurrency & ARM64 Multicore Architecture | `[ ]` Not Started | 0 / 14 |
| **7** | Filesystems, Block I/O, UFS Storage & Persistent Rootfs | `[ ]` Not Started | 0 / 13 |
| **8** | Bare-Metal Display, Graphics, Input & Haptics (No Android, No X11) | `[ ]` Not Started | 0 / 13 |
| **9** | Linux Networking Stack, Raw Sockets, Netlink & Qualcomm Radio | `[ ]` Not Started | 0 / 13 |
| **10** | Building Your Own `sweet` Linux Kernel (`4.14.x`) From Source | `[ ]` Not Started | 0 / 13 |
| **11** | Writing Real Linux Kernel Modules & Hardware Drivers | `[ ]` Not Started | 0 / 14 |
| **12** | Tracing, Profiling, Kernel Debugging & Raw eBPF on `4.14` | `[ ]` Not Started | 0 / 13 |
| **13** | Containers, Namespaces, Security, Mitigations & Verified Boot | `[ ]` Not Started | 0 / 10 |
| **14** | Bridging Back to Android OS Internals (With Kernel Eyes) | `[ ]` Not Started | 0 / 9 |
| **15** | Expert Capstones, Mainline Linux `6.x` & Upstream Engineering | `[ ]` Not Started | 0 / 8 |
| **16** | Real Linux Distros, Multi-Booting & Pocket Server | `[ ]` Not Started | 0 / 14 |
| **G** | Future Exploration Backlog (Optional Tracks) | `[ ]` Parked | 0 / 26 |

---

## Portfolio Repos & LinkedIn Flaunt Board (Spin Out When Completed!)

> **Rule:** Keep `Andro-kernel` as your learning notebook + lab log, and **spin out each finished project below into its own clean PUBLIC GitHub repo** with a sharp README, ASCII architecture diagram, real measured numbers, and a short demo clip/screenshot on LinkedIn! *(Never include `backups/`, `modemst1/2`, `persist`, or phone serial `6e8b3405` in public repos!)*

| Standalone GitHub Repo | Trigger Lab(s) | Status | What to Show on LinkedIn |
|---|---|---|---|
| **`minilib`** (`sweet-minilib`) | End of **Phase 1** (`1.3–1.7`) | `[x]` **LIVE!** (`github.com/pkay-1337/minilib`) | *"Built a zero-`libc` ARM64 syscall library + `my_cat`/`my_ls`/`mini_readelf` (1.3 KB static binary, 76 B of code!) running on Snapdragon 732G."* |
| **`sweetos`** *(FLAGSHIP)* | **Phases 2–4**, upgrade in **8 & 16** | `[ ]` | **Video!** Boot pure-C PID 1 on a phone (zero Android!) -> USB-C `nc 10.0.0.1 1337` -> live browser dashboard -> 120 Hz OLED console & `sweetboot`! |
| **`sweetalloc`** | **Phase 5**, Lab 5.5 | `[ ]` | Diagram of coalescing + slab `malloc()` backed only by `mmap()`, with redzones, double-free check & benchmark vs `musl`! |
| **`arm64-silicon-bench`** | **Phases 5–6** (`5.4`, `6.1–6.7`) | `[ ]` | **Plot/chart!** Real Kryo 470 Silver vs Gold L1/L2/L3/DRAM latency cliffs + catching real ARM64 memory reordering (`ldar`/`stlr`) live! |
| **`sweet-kernel-4.14`** | **Phase 10** (`10.1–10.6`, `10.C`) | `[ ]` | Custom Snapdragon `4.14` kernel patches, custom ARM64 syscall, `initcall_debug` boot-time breakdown & `checkpatch.pl`-clean commits! |
| **`sweetring-drv`** *(DRIVER FLAGSHIP)* | **Phase 11** (`11.2–11.7`) | `[ ]` | Full Linux char driver (`/dev/sweetring`) — ring buffer, blocking I/O, `poll`, `ioctl`, `/proc` `seq_file`, `sysfs`, `hrtimer` p99 jitter + oops autopsy! |
| **`sweetwifi-cfg80211`** *(WLAN STANDOUT)* | **Labs 9.7 & 11.8** | `[ ]` | Pure-C `nl80211` `my_iw` + virtual FullMAC Wi-Fi driver (`sweetwifi.ko` advertising `"SweetLab-5G"` in `iw scan`) + `ath10k` notes! |
| **`sweet-ebpf-raw`** | **Phase 12** (`12.3–12.5`) | `[ ]` | Hand-assembled `4.14` eBPF bytecode via `SYS_bpf(280)`, verifier proof, ARM64 JIT dump + `kretprobe` & `perf_event_open` profiler! |
| **`sweetbox`** | **Phase 13** (`13.1–13.2`) | `[ ]` | Minimal C container runtime (`clone` namespaces, `overlayfs`, `pivot_root`, `veth`, cgroup cap + `seccomp-bpf` allowlist)! |
| **`raw-binder-c`** *(bonus)* | **Phase 14**, Lab 14.2 | `[ ]` | Talking raw `BINDER_WRITE_READ` `ioctl` straight to Android 16 `servicemanager` from pure C (zero Java, zero AIDL)! |

---

## Pre-Course Setup (Completed)

- [x] Phone connected over `adb` (`6e8b3405`, `sweetin` / `M2101K6P`)
- [x] Verified KernelSU Next root over `adb shell` (`su` -> `uid=0`, `u:r:ksu:s0`)
- [x] Stay-awake while charging verified (`stay_on_while_plugged_in = 15`, `mStayOn=true`)
- [x] Probed live hardware, `/proc/config.gz`, `boot.img` v2 header, `ramoops`, CPUfreq, DRM, UDC, `mmcblk0p1` (238 GiB exFAT)
- [x] Created `SWEET_OS_SYLLABUS.md` (Phases 0–16 + Appendices A–G, upgraded with `X.B Beyond Your Phone` universal sections across all 17 phases — 2,923 lines)
- [x] Created `PROGRESS.md` and `TUTOR.md` (plus user-added `AGENT.md` starter prompt)
- [x] Created all **18 phase folders** inside `school/` (`phase-00-lab-setup/` .. `phase-16-real-linux-distros-multiboot/` + `appendix-g-backlog/`)
- [x] Updated `TUTOR.md` with `school/` folder rules, **`BOARD.md` living whiteboard protocol**, and universal zoom-out teaching rule

---

## Golden Backups Verification Table (Fill in Lab 0.2!)

| Partition | Block Device | Expected Bytes | Actual Bytes | SHA-256 (first 16 hex) | Backup #2 Safe Copy? |
|---|---|---|---|---|---|
| `boot` | `/dev/block/sde49` | `134217728` | `134217728` | `fc2fb3b806003f07` | `[x]` SD `EA75-F009` |
| `recovery` | `/dev/block/sda30` | `134217728` | `134217728` | `91b1b7bc78d5b749` | `[x]` SD `EA75-F009` |
| `dtbo` | `/dev/block/sde45` | `33554432` | `33554432` | `db670525294c6682` | `[x]` SD `EA75-F009` |
| `vbmeta` | `/dev/block/sde10` | `131072` | `131072` | `9ff66fe5bc7272c2` | `[x]` SD `EA75-F009` |
| `modemst1` | `/dev/block/sdf5` | `8388608` | `8388608` | `9cec358503e2fee1` | `[x]` SD `EA75-F009` **IRREPLACEABLE** |
| `modemst2` | `/dev/block/sdf6` | `8388608` | `8388608` | `6f14518e415a19a7` | `[x]` SD `EA75-F009` **IRREPLACEABLE** |
| `persist` | `/dev/block/sdf7` | `67108864` | `67108864` | `dedb1082ae34d66e` | `[x]` SD `EA75-F009` **IRREPLACEABLE** |

---

## Detailed Phase & Lab Checkboxes

### Phase 0 — Lab Setup, Safety Architecture & Hardware Reconnaissance
> Folder: `school/phase-00-lab-setup/` · Whiteboard: `BOARD.md`
- [x] **0.B** — Beyond Your Phone: compare `MBR/BIOS` vs `GPT/UEFI` vs `A-only`/`A/B`, x86-64/ARM64/RISC-V, PCIe/ACPI vs DT
- [x] **Lab 0.1** — Install only what's missing on Arch Linux & verify host toolchain `[SAFE-RAM]`
- [x] **Lab 0.2** — Create golden backups (`adb exec-out`) + SHA-256 sums + `running.config`/`cmdline`/`iomem` `[CAUTION]`
- [x] **Lab 0.3** — Verify safe fastboot/OrangeFox boot-loop & software rescue (`adb reboot bootloader`; **Vol keys broken — RAM-only rule!**) `[SAFE-RAM]`
- [x] **Lab 0.4** — Baseline device snapshot & `ramoops` check `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [x] Verified SHA-256 backups of `boot`, `dtbo`, `vbmeta`, `recovery`, `modemst1`, `modemst2`, `persist` at exact byte sizes
  - [x] Can enter fastboot & return to LineageOS via `adb`/`fastboot` *(Vol keys broken -> Power 10s / `PANIC_TIMEOUT=5` + untouched flash is our rescue!)*
  - [x] Understand why `fastboot boot` is safe and why `fastboot flash` waits until Phase 10+
  - [x] Initialized `git` at `/home/pk/sweet-flash/` (strict `.gitignore` excluding `backups/`, `*.img`, `*.zip`, `*.apk`, `kernel-src/`, `kernel-out/`)

### Phase 1 — Freestanding C, ELF Internals & Raw ARM64 Syscalls
> Folder: `school/phase-01-freestanding-c-syscalls/` · Whiteboard: `BOARD.md`
- [x] **1.B** — Beyond Your Phone: compare x86-64/ARM64/RISC-V syscall ABIs, LP64 vs LLP64, static vs dynamic linking (`GOT`/`PLT`)
- [x] **Lab 1.1** — Run zero-libc `hello_raw` on real Snapdragon 732G silicon (+ failure modes) `[SAFE-RAM]`
- [x] **Lab 1.2** — Inspect initial kernel-provided stack (`argc`, `argv`, `envp`, `auxv`, `AT_HWCAP`) `[SAFE-RAM]`
- [x] **Lab 1.3** — Write reusable zero-dependency `minilib.h` + `my_ls` / `my_cat` `[SAFE-RAM]`
- [x] **Lab 1.4** — Write custom linker script (`link.ld`) & inspect ELF mapping vs `/proc/self/maps` `[SAFE-RAM]`
- [x] **Lab 1.5** — Measure `char` signedness & struct packing / alignment traps on ARM64 `[SAFE-RAM]`
- [x] **Lab 1.6** — Parse ELF64 headers in C (`mini_readelf`) & match `llvm-readelf` `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweet-minilib]`**
- [x] **Lab 1.7** — *(BSP Career Drill)* Python ELF automation (`elf_summary.py`) `[SAFE-RAM]` *(C drills moved to **Phase 1B**!)*
- **Mastery Checkpoints:**
  - [x] Can explain why `_start` exists and what happens if `_start` returns
  - [x] Can write any ARM64 Linux syscall from scratch using `svc #0`
  - [x] Reusable, warning-free `minilib.h` tested on real `sweetin` hardware
  - [x] Can read `llvm-objdump -d` and `llvm-readelf -h -l` comfortably
  - [x] Understand why `volatile` doesn't sync threads & why `char` is unsigned on ARM64 *(deep `-O2` asm proof next in Lab 1B.1!)*

### Phase 1B — Embedded C & Bitwise Gauntlet (Systems & Driver Interview Prep)
> Folder: `school/phase-01b-embedded-c-gauntlet/` · Whiteboard: `BOARD.md` · Flashcards: `anki/c_tricky_cards.tsv`
- [x] **1B.B** — Beyond Your Phone: translation units & linkage (`nm` symbols), strict aliasing, signed-overflow UB, `restrict` & compiler barriers
- [x] **Lab 1B.1** — Qualifiers & linkage under `llvm-nm` / `llvm-objdump` (`const`, `static`, `extern`, `-O2` `volatile` poll loop) `[SAFE-RAM]`
- [x] **Lab 1B.2** — Tricky declarations (`int (*p)[4]` vs `int *p[4]`) + Linux `file_operations`-style function-pointer dispatch table `[SAFE-RAM]`
- [x] **Lab 1B.3** — Reusable `bitops.h` (`BIT`, `FIELD_GET/SET`, `IS_POW2`, `ALIGN_UP/DOWN`, `~(4096u - 1u)` bug, `bswap32/64`, C bitfield trap) `[SAFE-RAM]`
- [x] **Lab 1B.4** — Zero-`libc` whiteboard trio (overlapping `memmove`, endianness probe, pointer-only `strlen`/`strcmp`) + `container_of` `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [x] Can explain `const`, `static`, `extern`, `volatile` with exact `llvm-nm` / `llvm-objdump` proof (and why `volatile` != thread sync)
  - [x] Can read `int (*p)[4]`, `int *p[4]`, and function-pointer tables fluently without guessing
  - [x] Reusable `bitops.h` free of the `~(4096u - 1u)` 64-bit truncation bug, with `bswap32`/`64` verified
  - [x] Wrote overlapping `memmove`, endianness probe, pointer-only `strlen`/`strcmp`, and `container_of` cleanly with zero `libc`

### Phase 1.5 — ARM64 Assembly Crash Course (`x86-64` -> `AArch64` Bridge)
> Folder: `school/phase-01.5-arm64-asm/` · Whiteboard: `BOARD.md`
- [x] **Lab 1.5A** — Pure ARM64 assembly `hello_asm.S` (zero C, `adrp`/`add`, `svc #0`) `[SAFE-RAM]`
- [x] **Lab 1.5B** — Loop (`1..10 = 55`) + recursive `fact(5) = 120` + break `x30` on purpose (`fib_asm.S`) `[SAFE-RAM]`
- [x] **Lab 1.5C** — Read Clang `-S` (`-O0` vs `-O2`) + spot `mrs`/`msr`/`eret`/`.align 11` in `head.S`/`entry.S` `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [x] Can translate basic `x86-64` snippets (`mov`, `lea`, `push`/`pop`, `call`/`ret`, `cmp`/`je`, `syscall`) to ARM64
  - [x] Wrote, assembled & ran zero-C `.S` programs on `sweetin`
  - [x] Broke `x30` on purpose & understand leaf vs non-leaf functions
  - [x] Read `stp x29, x30`, `adrp`/`add`, `cbz`/`tbnz`, `mrs`/`msr` fluently in `llvm-objdump -d`

### Phase 2 — Boot Chain Forensics, `boot.img` v2, Device Trees & `ramoops`
> Folder: `school/phase-02-boot-chain-dtb-ramoops/` · Whiteboard: `BOARD.md`
- [x] **2.B** — Beyond Your Phone: compare UEFI PC / Android / U-Boot SBC / RISC-V `OpenSBI` boot, ACPI vs DT, Secure Boot + TPM vs AVB
- [x] **Lab 2.1** — Write Python `boot.img` v2 inspector & extractor (`inspect_bootimg.py`) `[SAFE-RAM]`
- [x] **Lab 2.2** — Dissect Android's real `ramdisk.cpio.gz` `[SAFE-RAM]`
- [x] **Lab 2.3** — Split & decompile `dtb.img` / `dtbo.img` with `dtc`, inspect `/proc/device-tree` `[SAFE-RAM]`
- [x] **Lab 2.4** — Test `ramoops` (`pstore`) live across a warm reboot `[SAFE-RAM]`
- [x] **Lab 2.5** — Decode live ARM64 `Image` header (`ARMd`) & ABL-injected `cmdline` `[SAFE-RAM]`
- [x] **Lab 2.6** — *(BSP Career Drill)* TrustZone (`EL3`/`S-EL1`) handoff map + boot-time profiling (`initcall_debug`) `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [x] Can explain all 4 stages (`PBL -> XBL -> ABL -> Linux`) & what ABL passes in `x0`
  - [x] Extracted `kernel`, `ramdisk`, `dtb` from backup `boot.img` & verified sizes match zip
  - [x] Found exact memory addresses/IRQs of `dwc3`, `ufshc`, `kgsl`, `ramoops` in DTS
  - [x] Know firsthand what `/sys/fs/pstore/` shows after a warm reboot on `sweetin`

### Phase 3 — Building Your First Custom OS: Pure-C PID 1 & `initramfs`
> Folder: `school/phase-03-first-os-pid1-initramfs/` · Whiteboard: `BOARD.md`
- [x] **3.B** — Beyond Your Phone: compare `initrd` vs `initramfs`, `SysVinit`/`OpenRC`/`runit`/`systemd`/`launchd`/Android `init`, job control
- [x] **Lab 3.1** — Build `initramfs.cpio.gz` (with `cpio` + your own `mkcpio.py`) & `test-boot-v1.img` `[SAFE-RAM]`
- [x] **Lab 3.2** — **FIRST BOOT** into your own SweetOS PID 1 via `fastboot boot` & verify in `ramoops` *(SOS torch proof live; `PM6150` cold-resets on panic!)* `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetos]`**
- [x] **Lab 3.3** — Write tiny `uevent`/`mknod` device populator (`devscan.c`, no `devtmpfs`!) `[SAFE-RAM]`
- [x] **Lab 3.4** — Processes, `clone()`, `execve()`, orphans, zombies & `SIGCHLD` in PID 1 `[SAFE-RAM]`
- [x] **Lab 3.5** — Mini boot-time hardware probe (`sysinfo` dump to `/dev/kmsg`) `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [x] Booted freestanding C PID 1 on `sweetin` *(verified live via torch SOS; `PM6150` cold-resets on panic wiping `ramoops`!)*
  - [ ] `/init` populates `/dev` completely from `/sys` without `devtmpfs` *(dry-run `525` nodes done; `--apply` goes live inside Phase 4 PID 1!)*
  - [x] Observed orphan reparenting, zombie state `Z`, child crash recovery vs PID 1 panic
  - [x] Can explain every field of `mkbootimg` command & CPIO `newc` format

### Phase 4 — USB-C Gadget Engineering (`configfs`, NCM Shell, FunctionFS, HID, Storage)
> Folder: `school/phase-04-usb-gadget-configfs/` · Whiteboard: `BOARD.md`
- [x] **4.B** — Beyond Your Phone: compare `UART`/`I2C`/`SPI`/`PCIe`/`USB` buses & Unix `TTY`/`PTY` line disciplines
- [x] **Lab 4.1** — Live USB CDC-NCM ping between Arch laptop & SweetOS (`a600000.dwc3`) `[SAFE-RAM]`
- [x] **Lab 4.2** — Custom remote TCP shell server in pure C (`sweetsh` + file upload/exec) `[SAFE-RAM]`
- [x] **Lab 4.3** — Live HTTP/1.1 kernel telemetry dashboard (zero libraries, port `8080`) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetos]`**
- [x] **Lab 4.4** — Cross-compile static `musl` + `BusyBox` (and optional `dropbear` SSH) `[SAFE-RAM]`
- [x] **Lab 4.5** — Composite USB gadget: NCM + HID Keyboard/Mouse (`F_HID`, `/dev/hidg0`) `[SAFE-RAM]`
- [x] **Lab 4.6** — Virtual USB flash drive (`F_MASS_STORAGE`) + incoherency failure mode `[SAFE-RAM]`
- [ ] **Lab 4.7** — Miniature `adbd` over FunctionFS (`F_FS`) `[ADVANCED]` `[SAFE-RAM]`
- [ ] **Lab 4.8** — Bonus gadgets (`F_MIDI`, `F_UAC2`, `F_UVC`) `[OPTIONAL]`
- [x] **4.C** — *(BSP Career Drill)* Reading datasheet register maps (RO/RW/W1C/RMW) + `I2C`/`SPI`/`UART` protocol basics
- **Mastery Checkpoints:**
  - [x] Bring up USB CDC-NCM from pure C PID 1 & connect over USB-C
  - [x] `sweetsh` can upload & run new ARM64 binaries in RAM in < 1 second
  - [x] Understand USB descriptors, composite gadgets, `configfs`, and `UDC` binding
  - [x] Built at least one non-Ethernet USB personality (`F_HID`, `F_MASS_STORAGE`, or `F_FS`)

### Phase 5 — Memory Management & ARM64 39-Bit Virtual Memory Internals
> Folder: `school/phase-05-virtual-memory/` · Whiteboard: `BOARD.md`
- [x] **5.B** — Beyond Your Phone: compare 2-/3-/4-/5-level paging (`CR3` vs `TTBR0/1`, PCID/ASID), NUMA, Huge Pages, MGLRU, IOMMU/SMMU
- [x] **Lab 5.1** — Watch demand paging page-by-page (`lazy_mmap.c` + OOM failure mode) `[SAFE-RAM]`
- [x] **Lab 5.2** — Measure Copy-on-Write (`cow_bench.c`) `[SAFE-RAM]`
- [x] **Lab 5.3** — Decode virtual-to-physical mappings via `/proc/self/pagemap` `[SAFE-RAM]`
- [x] **Lab 5.4** — Probe Kryo 470 L1/L2/L3/DRAM cache hierarchy (`cache_probe.c`, Silver vs Gold) `[SAFE-RAM]`
- [ ] **Lab 5.5** — Write `malloc()` / `free()` allocator from scratch (`sweetalloc.c`) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetalloc]`**
- [ ] **Lab 5.6** — Inspect `/proc/buddyinfo`, `/proc/slabinfo`, `/proc/vmstat`, `zram` compression `[SAFE-RAM]`
- [ ] **Lab 5.7** — `mprotect` guard pages & userspace `SIGSEGV` demand pager `[SAFE-RAM]`
- [ ] **Lab 5.8** — *(BSP Career Drill)* Live `CMA`, `reserved-memory` & `SMMU`/`IOMMU` (`kgsl` @ `0x05040000`) `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [ ] Can translate a 39-bit ARM64 VA into `(PGD, PMD, PTE, offset)` indices by hand
  - [x] Proved via `/proc/self/pagemap` that `mmap()` is lazy & `clone()` is Copy-on-Write
  - [x] Measured exact L1/L2/L3/DRAM latency cliffs of Silver vs Gold cores
  - [ ] Built working coalescing + slab `malloc()` backed only by `mmap()`
  - [ ] Built `SIGSEGV` handler that faults in a `PROT_NONE` page & resumes

### Phase 6 — Scheduling, Interrupts, Concurrency & ARM64 Multicore Architecture
> Folder: `school/phase-06-scheduling-concurrency/` · Whiteboard: `BOARD.md`
- [ ] **6.B** — Beyond Your Phone: MLFQ/`O(1)`/`CFS`/`EEVDF` lineage, SMT vs `big.LITTLE`, x86 TSO vs ARM64/RISC-V vs C11, Coffman deadlocks & priority inheritance
- [ ] **Lab 6.1** — Silver vs Gold IPC, frequency scaling & thermal throttling (`cpu_bench.c`) `[SAFE-RAM]`
- [ ] **Lab 6.2** — Watch hardware interrupts & softirqs live (`/proc/interrupts`, `CONFIG_NO_HZ`) `[SAFE-RAM]`
- [ ] **Lab 6.3** — Trigger real ARM64 memory-ordering failures (`litmus_mp.c` -> `ldar`/`stlr`) `[SAFE-RAM]`
- [ ] **Lab 6.4** — Measure false sharing across 64-byte cache lines (`false_share.c`) `[SAFE-RAM]`
- [ ] **Lab 6.5** — Build TAS spinlock, ticket lock & futex mutex (`locks.c`) `[SAFE-RAM]`
- [ ] **Lab 6.6** — Observe CFS `nice`, CPU pinning & `SCHED_FIFO` throttling `[SAFE-RAM]`
- [ ] **Lab 6.7** — Measure syscall & context-switch latency (`lat_bench.c`, same/cluster/cross) `[SAFE-RAM]` **`[PORTFOLIO-REPO: arm64-silicon-bench]`**
- [ ] **6.C** — *(BSP Career Drill)* ISR golden rules (can/cannot run in hard IRQ) + `GICv3` (SGI/PPI/SPI) walkthrough
- **Mastery Checkpoints:**
  - [ ] Can describe EL0–EL3 and name the 4 ARM64 exception vector classes
  - [ ] Caught real memory reordering on Kryo 470 & fixed with `ldar`/`stlr`
  - [ ] Measured false sharing speedup & explained MESI/MOESI cache invalidation
  - [ ] Built working futex mutex & measured advantage over spinlock while blocking
  - [ ] Recorded personal measured latency table for `sweetin` below

### Phase 7 — Filesystems, Block I/O, UFS Storage & Persistent Dual-Boot Rootfs
> Folder: `school/phase-07-filesystems-ufs-storage/` · Whiteboard: `BOARD.md`
- [ ] **7.B** — Beyond Your Phone: HDD/SATA/NVMe (`blk-mq`)/UFS, journaling vs CoW (`Btrfs`/`ZFS`) vs log-structured (`F2FS`), ACLs/xattrs/LVM/RAID/LUKS
- [ ] **Lab 7.1** — Write `ext4` superblock parser from scratch (`parse_ext4.c`) `[SAFE-RAM]`
- [ ] **Lab 7.2** — Loop-mount + `overlayfs` snapshot sandbox & whiteouts `[SAFE-RAM]`
- [ ] **Lab 7.3** — Benchmark `tmpfs` vs buffered vs `fsync()` vs `O_DIRECT` `[SAFE-RAM]`
- [ ] **Lab 7.4** — Async I/O event loop: `poll` vs `epoll_pwait` (`EPOLLET` trap) `[SAFE-RAM]`
- [ ] **Lab 7.5** — Tiny in-memory `VFS` simulator in pure C `[SAFE-RAM]`
- [ ] **Lab 7.6** — Boot persistent Alpine ARM64 from C PID 1 via `switch_root` (+ Vol+ rescue) `[SAFE-RAM]`
- [ ] **Lab 7.7** — Inspect real UFS queue & Android `dm-verity`/`apex` mounts `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [ ] Parsed an `ext4` superblock byte-for-byte without `libext2fs`/`dumpe2fs`
  - [ ] Observed `overlayfs` `0:0` whiteout deletions
  - [ ] Built working `epoll_pwait` non-blocking server on ARM64
  - [ ] Can explain `tmpfs` vs page cache vs `fsync()` vs `O_DIRECT`
  - [ ] Switched root from C PID 1 into BusyBox or Alpine ARM64 rootfs

### Phase 8 — Bare-Metal Display, Graphics, Input & Haptics (No Android, No X11)
> Folder: `school/phase-08-drm-display-input-haptics/` · Whiteboard: `BOARD.md`
- [ ] **8.B** — Beyond Your Phone: full Linux graphics stack (`X11` vs `Wayland`, Mesa/GBM/`dma-buf`), immediate vs mobile TBDR GPUs, `libinput`
- [ ] **Lab 8.1** — Probe DRM connectors, `panel0-backlight`, & `goodix_ts` ranges `[CAUTION]`
- [ ] **Lab 8.2** — Paint first pixels on 1080×2400 OLED via `/dev/dri/card0` (`drm_hello.c`) `[SAFE-RAM]`
- [ ] **Lab 8.3** — Double-buffered 60 Hz vs 120 Hz VBlank measurement (`drm_flip.c`) `[SAFE-RAM]`
- [ ] **Lab 8.4** — Bitmap font renderer + ANSI VT100 OLED console (`fb_console.c`) `[SAFE-RAM]`
- [ ] **Lab 8.5** — Multitouch paint & Power/Vol visualizer (`touch_lab.c`) `[SAFE-RAM]`
- [ ] **Lab 8.6** — Trigger real linear haptics (`aw8624_haptic`, `event1`) `[SAFE-RAM]`
- [ ] **Lab 8.7** — Build real-time on-device OS monitor (`sweettop`) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetos]`**
- [ ] **Lab 8.8** — Pure-C software 3D / raycaster / Game of Life demo `[OPTIONAL]` `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [ ] Pure-C program draws zero-tear double-buffered frames at 60/120 Hz
  - [ ] Understand `pitch`/stride, `XRGB8888`, CRTC/Plane/Encoder/Connector, VBlank flip
  - [ ] Bitmap font & ANSI console shows SweetOS boot logs directly on OLED
  - [ ] Decoded Type-B multitouch (`ABS_MT_SLOT`) & triggered `aw8624` haptics

### Phase 9 — Linux Networking Stack, Raw Sockets, Netlink & Qualcomm Radio Architecture
> Folder: `school/phase-09-networking-netlink-radio/` · Whiteboard: `BOARD.md`
- [ ] **9.B** — Beyond Your Phone: IPv4/IPv6/CIDR, DNS/DHCP/TLS 1.3, Reno/CUBIC/BBR, HTTP/1->3, `conntrack`/`nftables`, PCIe NICs vs remoteproc
- [ ] **Lab 9.1** — Route real internet over USB-C NAT into SweetOS `[SAFE-RAM]`
- [ ] **Lab 9.2** — Zero-dependency `AF_PACKET` packet sniffer (`sweetdump.c`) `[SAFE-RAM]`
- [ ] **Lab 9.3** — Mini `ip addr` (`NETLINK_ROUTE`) + hotplug `uevent` listener (`AF_NETLINK`) `[SAFE-RAM]`
- [ ] **Lab 9.4** — `AF_UNIX` fd passing (`SCM_RIGHTS`) across sandboxed processes `[SAFE-RAM]`
- [ ] **Lab 9.5** — Measure TCP throughput & congestion over USB-C (`ncm_iperf.c`) `[SAFE-RAM]`
- [ ] **Lab 9.6** — Explore Qualcomm heterogeneous IPC (`Remoteproc`, `RPMSG`, `Glink`, `SMEM`, `QMI`/`QRTR`) `[CAUTION]`
- [ ] **Lab 9.7** — WLAN / Wi-Fi deep dive (`802.11`, `cfg80211`/`mac80211`, pure-C `nl80211` `my_iw.c`, `qca_cld3` vs `ath10k`, Alpine Wi-Fi) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetwifi-cfg80211]`**
- [ ] **Lab 9.8** — Virtual networking playground (`veth`+`bridge` mini-LAN, `dummy0`, `/dev/net/tun` C ICMP responder, `WireGuard` & multi-IF Wi-Fi) `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [ ] Routed real internet from Arch through USB-C NAT into SweetOS
  - [ ] Raw `AF_PACKET` sniffer decoded TCP 3-way handshake without `libpcap`
  - [ ] Queried interfaces & hotplug events over raw Netlink without `libnl`
  - [ ] Passed an open fd across processes with `SCM_RIGHTS`

### Phase 10 — Building Your Own `sweet` Linux Kernel (`4.14.x`) From Source
> Folder: `school/phase-10-custom-kernel-4.14/` · Whiteboard: `BOARD.md`
- [ ] **10.B** — Beyond Your Phone: monolithic vs microkernel (`seL4`/QNX/Zircon) vs hybrid (NT/XNU), Linux ABI stability rules, `Kbuild`/`Kconfig`, `4.14`->`6.x`
- [ ] **Lab 10.1** — Reproducible baseline build (zero edits, Clang 12 `r416183b` + `ccache`) `[SAFE-RAM]`
- [ ] **Lab 10.2** — First kernel source patch (`start_kernel` banner in `init/main.c`) `[SAFE-RAM]`
- [ ] **Lab 10.3** — Add brand-new custom ARM64 syscall (`sys_sweet_info`) + test PAN `[SAFE-RAM]`
- [ ] **Lab 10.4** — Enable superpowers (`kprobes`, `ftrace`, `debugfs`, `ACM`, `PID_NS`/`USER_NS`, `systemd` flags, `DEVTMPFS`/`fbcon`) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweet-kernel-4.14]`**
- [ ] **Lab 10.5** — `git bisect` simulation & intentional boot-break decoding (`llvm-addr2line`) `[SAFE-RAM]`
- [ ] **Lab 10.6** — Compare `4.14` vs mainline `6.x` (`sm7150` / `sweet` delta notes) `[SAFE-RAM]`
- [ ] **10.C** — *(BSP Career Drill)* `checkpatch.pl --strict` & `Gerrit` patch-review workflow (`Change-Id`, `refs/for/`)
- **Mastery Checkpoints:**
  - [ ] Compiled working `4.14` `sweet` kernel locally with `ccache` + Clang 12
  - [ ] `uname -a` confirms custom version string on real hardware
  - [ ] Wrote, compiled & called own custom ARM64 syscall (`svc #0`)
  - [ ] Decoded kernel panic address to `file.c:line` using `vmlinux` + `llvm-addr2line`
  - [ ] Custom kernel has `kprobes`, `ftrace`, `debugfs`, `PID_NS`/`USER_NS` enabled

### Phase 11 — Writing Real Linux Kernel Modules & Hardware Drivers
> Folder: `school/phase-11-kernel-modules-drivers/` · Whiteboard: `BOARD.md`
- [ ] **11.B** — Beyond Your Phone: `char`/`block`/`net_device` classes, PCIe/USB/I2C/SPI drivers, coherent vs streaming DMA, runtime PM
- [ ] **Lab 11.1** — First loadable kernel module (`hello_lkm.ko` + `module_param`) `[SAFE-RAM]`
- [ ] **Lab 11.2** — Char device ring buffer with blocking I/O, `poll`, & `ioctl` (`/dev/sweetring`) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetring-drv]`**
- [ ] **Lab 11.3** — `/proc/sweetstats` (`seq_file`) & `/sys/kernel/sweetlab/` (`kobject`) `[SAFE-RAM]`
- [ ] **Lab 11.4** — `kthread`, workqueues & 1 kHz `hrtimer` jitter histogram `[SAFE-RAM]`
- [ ] **Lab 11.5** — Read-only MMIO / `dma_alloc_coherent` & `platform_driver` DT probe `[CAUTION]`
- [ ] **Lab 11.6** — Trigger NULL deref / sleeping-while-atomic / UAF & decode oops from `ramoops` `[SAFE-RAM]`
- [ ] **Lab 11.7** — Per-CPU (`this_cpu_inc`) vs `atomic64` vs `spin_lock` benchmark in kernel `[SAFE-RAM]`
- [ ] **Lab 11.8** — Write mini virtual FullMAC Wi-Fi driver (`sweetwifi.ko` via `cfg80211_ops`), `mac80211_hwsim` WPA2 lab & `ath10k` walk `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetwifi-cfg80211]`**
- [ ] **11.C** — *(BSP Career Drill)* `PCIe` & `MHI` bus overview + coherent vs streaming DMA (`dma_alloc_coherent` vs `dma_map_single`)
- **Mastery Checkpoints:**
  - [ ] Loaded, used, and cleanly unloaded real `.ko` char device with `read`, `poll`, `ioctl`
  - [ ] Built `/proc` (`seq_file`) & `sysfs` (`kobject`) with zero leaks on `rmmod`
  - [ ] Measured `hrtimer` jitter & compared `spin_lock` vs `atomic64` vs `this_cpu_inc`
  - [ ] Decoded a real kernel oops from `ramoops` straight to C source line

### Phase 12 — Tracing, Profiling, Kernel Debugging & Raw eBPF on `4.14`
> Folder: `school/phase-12-tracing-perf-ebpf/` · Whiteboard: `BOARD.md`
- [ ] **12.B** — Beyond Your Phone: modern eBPF (`BTF`/`CO-RE`/`libbpf`/`ringbuf`/`XDP`/`BPF_LSM`/`bpftrace`), USE/RED, flame graphs, `KGDB`/ASan/UBSan
- [ ] **Lab 12.1** — Trace real activity via `/sys/kernel/tracing` + `trace_marker` `[SAFE-RAM]`
- [ ] **Lab 12.2** — `function_graph` tracer on `vfs_read` / `do_sys_open` `[SAFE-RAM]`
- [ ] **Lab 12.3** — Write `kprobe` + `kretprobe` syscall latency tracer LKM (`kprobe_open.c`) `[SAFE-RAM]`
- [ ] **Lab 12.4** — Hand-assemble raw eBPF bytecode (`SYS_bpf=280`), pass & break verifier, dump ARM64 JIT `[ADVANCED]` `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweet-ebpf-raw]`**
- [ ] **Lab 12.5** — Minimal hardware PMU profiler (`mini_perf.c`, `SYS_perf_event_open=241`) `[SAFE-RAM]`
- [ ] **Lab 12.6** — Hunt intentional AB-BA deadlock with `LOCKDEP` / UAF with `KASAN` `[OPTIONAL]` `[SAFE-RAM]`
- [ ] **12.C** — *(BSP Career Drill)* `crash`/`vmcore` full RAM-dump analysis & `JTAG`/`Lauterbach Trace32` concepts
- **Mastery Checkpoints:**
  - [ ] Can trace any process's syscalls & sched events via `/sys/kernel/tracing`
  - [ ] Wrote `kretprobe` measuring kernel function duration in nanoseconds
  - [ ] Loaded hand-assembled eBPF via `SYS_bpf(280)` & broke verifier on purpose
  - [ ] Dumped ARM64 JIT output (`bpf_jit_enable=2`)
  - [ ] Measured real IPC, branch misses & cache misses via `perf_event_open`

### Phase 13 — Containers, Namespaces, Security, Exploit Defenses & Verified Boot
> Folder: `school/phase-13-containers-security-selinux/` · Whiteboard: `BOARD.md`
- [ ] **13.B** — Beyond Your Phone: DAC vs MAC (`SELinux`/`AppArmor`/`landlock`), `SMAP`/`SMEP` vs `PAN`/`PXN`/`PAC`/`BTI`/`MTE`, containers vs VMs/KVM/Firecracker
- [ ] **Lab 13.1** — Build `sweetbox` container runtime in C (NS + `overlayfs` + `pivot_root` + `veth` + cgroup) `[SAFE-RAM]` **`[PORTFOLIO-REPO: sweetbox]`**
- [ ] **Lab 13.2** — Strict `aarch64` `seccomp-bpf` allowlist sandbox (`sandbox.c`) `[SAFE-RAM]`
- [ ] **Lab 13.3** — Inspect & decode SELinux policies & `avc: denied` audits (`magiskpolicy`) `[CAUTION]`
- [ ] **Lab 13.4** — Defensive audit: stack canary, integer overflow, TOCTOU, KASLR/PAN checks `[SAFE-RAM]`
- [ ] **13.C** — *(BSP Career Drill)* `pKVM` (Android Protected KVM, EL2 Stage-2 isolation) overview
- **Mastery Checkpoints:**
  - [ ] Built `sweetbox` with isolated PID, UTS, mount, net namespaces & cgroup limits
  - [ ] Wrote strict `aarch64` `seccomp-bpf` allowlist sandbox
  - [ ] Can read a real SELinux `avc: denied` line & write its TE rule
  - [ ] Verified KASLR across reboots & understand PAN, PXN, Spectre v2, stack canaries

### Phase 14 — Bridging Back to Android OS Internals (With Kernel Eyes)
> Folder: `school/phase-14-android-internals-binder/` · Whiteboard: `BOARD.md`
- [ ] **14.B** — Beyond Android: compare Desktop Linux vs Android vs iOS (`XNU`/Mach) vs Windows (`NT`)
- [ ] **Lab 14.1** — Dissect Android's real boot (`init.rc`, `dmesg`, `getprop`, `APEX`, `dm-verity`) `[SAFE-RAM]`
- [ ] **Lab 14.2** — Raw **Binder** `ioctl` (`BINDER_WRITE_READ`) to `servicemanager` in pure C `[ADVANCED]` `[SAFE-RAM]` **`[PORTFOLIO-REPO: raw-binder-c]`**
- [ ] **Lab 14.3** — Watch `Zygote` CoW fork, `SurfaceFlinger` VSync, `PSS` vs `RSS` `[SAFE-RAM]`
- [ ] **Lab 14.4** — Reverse-engineer LineageOS 23.2 build anatomy (`BoardConfig.mk`, `super`, `lpdump`) `[SAFE-RAM]`
- [ ] **Lab 14.5** — Package a native C tool as an Android daemon / KernelSU module `[SAFE-RAM]`
- **Mastery Checkpoints:**
  - [ ] Can trace an Android app launch end-to-end (Launcher -> Binder -> `system_server` -> `Zygote` -> `SurfaceFlinger`)
  - [ ] Issued raw `BINDER_WRITE_READ` `ioctl` against `servicemanager` (handle `0`) in pure C
  - [ ] Understand `dm-verity`, dynamic `super`, `APEX`, `Zygote` CoW, `PSS` vs `RSS`

### Phase 15 — Expert Capstones, Mainline Linux `6.x` & Upstream Engineering
> Folder: `school/phase-15-capstones-mainline/` · Whiteboard: `BOARD.md`
- [ ] **15.B** — Cross-platform portability: build & run capstone core code on both x86-64 Arch laptop & ARM64 `sweetin`
- [ ] **Capstone A** — "SweetUnix": Standalone Bare-Metal Pocket Linux OS
- [ ] **Capstone B** — "SweetBox": Zero-Dependency Container Runtime in ~500 Lines of C
- [ ] **Capstone C** — "SweetTrace": Low-Overhead eBPF + `kprobe` Kernel Profiler
- [ ] **Capstone D** — "SweetFS": Custom On-Disk Filesystem + Linux Kernel Driver
- [ ] **Capstone E** — Hardware Appliance Mode (Touch Macro Deck / USB MIDI Synth / Protocol Analyzer)
- [ ] **Capstone F** — Mainline Linux `6.x` Exploration & Bring-Up on `sweet` (`sm7150`) + upstream patch
- [ ] **15.C** — *(BSP Career Drill)* Fill in ATS-ready resume bullets with real measured `sweetin` numbers

### Phase 16 — Real Linux Distros, Multi-Booting & Pocket Server
> Folder: `school/phase-16-real-linux-distros-multiboot/` · Whiteboard: `BOARD.md`
- [ ] **16.B** — Beyond Your Phone: `glibc` vs `musl`, `.deb`/`.rpm`/`pacman`/`apk`/NixOS/OSTree, rolling vs LTS, FHS vs Android mounts
- [ ] **Lab 16.1** — Benchmark `proot` vs `chroot` vs native bare-metal Linux `[SAFE-RAM]`
- [ ] **Lab 16.2** — Prepare safe `sweet-distros/` `.ext4` image folder on `mmcblk0p1` (exFAT, no wipe!) `[CAUTION]`
- [ ] **Lab 16.3** — Boot **Alpine Linux ARM64** natively (OpenRC + `musl` + SSH + `apk`) `[SAFE-RAM]`
- [ ] **Lab 16.4** — Boot **Arch Linux ARM** or **Debian `arm64`** (`systemd` + Phase 10 flags) `[ADVANCED]` `[SAFE-RAM]`
- [ ] **Lab 16.5** — Explore **postmarketOS (`pmbootstrap`)** for `xiaomi-sweet` `[ADVANCED]` `[SAFE-RAM]`
- [ ] **Lab 16.6** — Build `sweetboot` OLED multi-boot menu (Vol+/Vol-/Power/haptic + `kexec` study) `[SAFE-RAM]`
- [ ] **Lab 16.7** — 24/7 low-power WireGuard pocket server (+ battery charge-limit safety) `[SAFE-RAM]`
- [ ] **Lab 16.8** — Graphical Linux desktop (Wayland/Sway/`labwc` or VNC over USB-C) `[ADVANCED]`
- **Mastery Checkpoints:**
  - [ ] Measured syscall overhead difference between `proot`, `chroot`, & bare-metal Alpine
  - [ ] Booted Alpine Linux ARM64 natively from `.ext4` image on 238 GiB exFAT card
  - [ ] Compiled & ran C code natively *on the phone* via `gcc` + `apk` over USB-C NAT
  - [ ] Explored Arch ARM/Debian (`systemd`) and/or postmarketOS (`pmbootstrap`)
  - [ ] Built `sweetboot` OLED picker & understand Li-ion charge-limit safety

---

### Appendix G — Future Exploration Backlog (Optional Tracks — Pick Anytime!)
> Folder: `school/appendix-g-backlog/` · Whiteboard: `BOARD.md`

**Track G.1 — True No-Linux Bare-Metal Unikernel** `[EXPERT]`
- [ ] Startup asm (`CurrentEL`, DAIF mask, `.bss`, stack, `VBAR_EL1`)
- [ ] Direct `ramoops` (`0xB0000000`) bare-metal `printf` + PSCI `smc #0` reboot
- [ ] Own 39-bit page table -> enable MMU + D/I caches (`SCTLR_EL1.M`)
- [ ] Parse `x0` FDT in freestanding C + explore splash framebuffer

**Track G.2 — Compilers, Debuggers, Emulators & Runtimes** `[INTERMEDIATE -> EXPERT]`
- [ ] `sweetdbg` `ptrace` debugger (`brk #0`, single-step, register dump, stack unwind)
- [ ] Tiny ARM64 JIT compiler (hit & fix I-cache/D-cache trap!)
- [ ] Mini dynamic linker (`PT_DYNAMIC` + relocations)
- [ ] 20-line ARM64 cooperative green threads / coroutines
- [ ] Bare-metal emulator (6502 / Chip-8 / Game Boy / RV32I) on OLED
- [ ] Rust `no_std` rewrite of `hello_raw` / `init_v1` (+ optional Rust-for-Linux on `6.x`)

**Track G.3 — Physical-World Hardware Playground** `[INTERMEDIATE -> ADVANCED]`
- [ ] IR blaster control (`/dev/lirc0`, 38 kHz TV/AC remote!)
- [ ] LEDs & camera torch (`/sys/class/leds/{blue,green,led:torch_0,mmc0::}`)
- [ ] USB Host / OTG mode (`a600000.dwc3` -> xHCI Host + `libusb`)
- [ ] Direct ALSA audio synthesizer (`/dev/snd/*`)
- [ ] Camera / V4L2 buffer-queue exploration (`/dev/video0–2, 32–34`)
- [ ] IMU sensor fusion + live 120 Hz 3D OLED horizon
- [ ] Real milliwatt energy profiler (`voltage_now * current_now`)

**Track G.4 — Deeper Networking, Zero-Copy I/O & Graphics** `[ADVANCED]`
- [ ] Pure-C userspace TCP/IP stack over `/dev/net/tun` (`CONFIG_TUN=y`)
- [ ] Zero-copy I/O benchmark (`sendfile`, `splice`, `TPACKET_V3`)
- [ ] Custom software window compositor over touch
- [ ] Pure-C Wayland wire-protocol client (`AF_UNIX` + `memfd` + `SCM_RIGHTS`)
- [ ] Freedreno / Turnip GPU compute on mainline `6.x`

**Track G.5 — Fuzzing, Virtualization, CI & Firmware Forensics** `[ADVANCED -> EXPERT]`
- [ ] Mutation fuzzer bombarding `/dev/sweetring` (mini-`syzkaller`)
- [ ] EL1 vs EL2 hypervisor study (Gunyah/QHEE vs KVM)
- [ ] Automated reproducible build + `qemu-system-aarch64` smoke-test CI
- [ ] Read-only Qualcomm ELF firmware forensics (`modem`, `dsp`, `abl`)

---

## My Measured Numbers on `sweetin` (Fill In as You Experiment!)

| Metric | Measured Value | Core / Mode | Lab | Notes |
|---|---|---|---|---|
| `cntfrq_el0` timer freq | `19.20` MHz | `52.1 ns/tick` | 5.4 | Confirmed on `sweetin` `PEAK OS`! |
| L1d latency | `1.67` / `1.74` ns | Silver `32K` / Gold `64K` | 5.4 | ~3 cyc @ 1.8 GHz / ~4 cyc @ 2.3 GHz! |
| L2 latency | `3.2–6.0` / `5.05` ns | Silver `128K` / Gold `256K` | 5.4 | Gold L2 is 2x bigger & lower latency! |
| L3 latency | `15.6–17.1` / `14.8–17.1` ns | Shared `1 MiB` | 5.4 | Cliff at `1.5 MiB` (`52.5`/`38.7 ns`)! |
| DRAM latency | `162.9` / `166.1` ns | `64 MiB` (`97.5×`/`95.4×` L1d!) | 5.4 | Converges identically on both cores! |
| Cache line size | `64` B | Silver / Gold stride sweep | 5.4 | Sharp knee at `64 B` (`10.0`/`5.2 ns`)! |
| Raw `getpid()` syscall | — ns | Silver / Gold | 6.7 | |
| `proot` `getpid()` syscall | — ns | — | 16.1 | |
| Same-core `pipe2` ping-pong | — us | — | 6.7 | |
| Cross-cluster `pipe2` ping-pong | — us | `cpu0` <-> `cpu6` | 6.7 | |
| Memory reorder fails / 10M | — | `cpu0` <-> `cpu6` | 6.3 | |
| False sharing speedup | — x | — | 6.4 | |
| `tmpfs` seq write / read | — MiB/s | — | 7.3 | |
| `fsync()` 4 KiB random IOPS | — IOPS | — | 7.3 | |
| `O_DIRECT` 4 KiB read / write | — MiB/s | — | 7.3 | |
| DRM 60 Hz / 120 Hz flip interval | — ms / — ms | `DSI-1` | 8.3 | |
| USB CDC-NCM ping RTT | `2.55–5.82` ms | `10.0.0.1` (`enp0s20f0u1`) | 4.1 | `0%` loss, pure C `usb_ncm` (`5,216` B)! |
| USB CDC-NCM TCP throughput | — MiB/s | — | 9.5 | |
| Full `4.14` kernel clean build | — min | `-j4` | 10.1 | |
| `hrtimer` 1 kHz p99 jitter | — us | idle / loaded | 11.4 | |
| `this_cpu_inc` vs `spin_lock` | — ns / — ns | 8 threads | 11.7 | |
| SweetOS PID 1 RAM used | — MiB | — | 3.2 | |
| Alpine bare-metal RAM used | — MiB | — | 16.3 | |

---

## Session Log (Newest at Top)

### 2027-01-01 — Session 17 (New Year's Day: Lab 5.4 Kryo 470 Cache Cliffs Measured + Dual-Boot/Networking Deep Q&A!)
- **What we did:** Finished **Lab 5.4 (`cache_probe.c`)** (`Phase 5: 5/14` + mastery checkpoint #3!). Even though `/sys/.../cache/index*/size` was blank on `4.14`, measured the full Snapdragon 732G cache hierarchy straight off silicon (`cntfrq_el0 = 19.20 MHz`, `52.1 ns/tick`): **Silver (`cpu0`)** L1d=`32 KiB` (`1.67 ns`), L2=`128 KiB`, shared L3=`1 MiB` (`17.05 ns`), DRAM=`162.87 ns` (`97.5×` L1d!); **Gold (`cpu7`)** L1d=`64 KiB` (`1.74 ns`), L2=`256 KiB` (`5.05 ns`), shared L3=`1 MiB`, DRAM=`166.07 ns` (`95.4×` L1d!); **cache line=`64 B`** (stride knee `5.18->10.01 ns` / `2.74->5.15 ns`, flattening at `128–256 B`). Also nailed concrete literal teaching of `perm[]` cycle, cache-line alignment (`addr & ~0x3FULL`), and stride fetch counting! Earlier Q&A verified `running.config` virtual networking (`NET_NS`, `VETH`, `BRIDGE`, `TUN`, `WIREGUARD`, `NETEM`, `BONDING`, `IP_MULTIPLE_TABLES` all `=y`; added **Lab 9.8** in `71d5525`), `KEXEC=n`, dual-boot `boot`/`recovery` (`128 MiB`) + `switch_root` vs `GPT` split, `PEAK OS` idle power drain, and **Vol+/Vol- replacement keys ordered (arriving Jan 2!)**. Opened **Lab 5.5 (`sweetalloc.c`)** + appended 4 Anki cards (`107` total!).
- **Next:** **Lab 5.5 (`sweetalloc.c` -> `[sweetalloc repo]`)** + Labs 5.6–5.8 -> wrap Phase 5!

### 2026-12-31 — Session 16 (New Year's Eve: Phase 5 `4/14` — `lazy_mmap` OOM + `cow_bench` + `pagemap` Silicon X-Ray!)
- **What we did:** Crushed **`5.B` + Labs 5.1, 5.2, and 5.3 (`4/14`!)** plus 1 mastery checkpoint on Dec 31! Verified `sweetin` `running.config`: `VA_BITS=39`, `4K_PAGES=y`, `SLUB=y`, `CMA=y`, `ZRAM=y`, **`UNMAP_KERNEL_AT_EL0=n`**, **`THP=n`**. Upgraded `put_exec.py` (live output streaming, `120s` timeout, arg forwarding via `sh`, symlinked in `phase-05/`) and symlinked **`aarch64-musl-gcc`** into `~/.local/bin` (`PATH`!). **Lab 5.1 (`lazy_mmap.c`):** fixed `MAP_ANONYMOUS|MAP_ANONYMOUS` -> `MAP_PRIVATE|MAP_ANONYMOUS`; saw `mmap(512 MiB)` -> `VmSize=512, VmRSS=0`, 1 byte/page across `100 MiB` -> **exact `25,600` minor faults + full `100 MiB` `VmRSS`**, `MADV_DONTNEED` `100->50 MiB`, plain `mmap(200 GiB)` -> `ENOMEM`, **`MAP_NORESERVE` -> `0x4d81837000` (`200.5 GiB`!)**, `--oom` killed at `5,120 MiB` (`rc=137`!) with real `dmesg` autopsy (**`10.50 MiB` `pgtables_bytes`**, `order=0`, `__GFP_ZERO`, `CPU: 6`, `oom_reaper` `0.16s`!). Drafted LinkedIn post! **Lab 5.2 (`cow_bench.c`):** `fork()` **`2.297 ms`** (`43×` faster than `99.02 ms` `memset`!), `READ` `10.34 ms` (`+minflt=1`, `sys_MemAvail` flat `5,064 MiB`!), `WRITE` `131.99 ms` (`+minflt=65,537`, `-255 MiB`!). **Lab 5.3 (`pagemap_xray.c`):** fixed `pread == 0`/`return -1` -> `!= 8`/`return 0`; saw global shared **zero page `PFN=0x082ced` (`Bank1`)**, `.text`/`.data` ~4 GiB apart in DRAM, and live `fork()` CoW split at identical `VA=0x007fb5cbe000` (`PFN=0x10a20c -> 0x1ea382`!).
- **Next:** **Lab 5.4 (`cache_probe.c` — Kryo 470 Silver vs Gold L1/L2/L3/DRAM cache cliffs!)** -> **Lab 5.5 (`sweetalloc.c`)**!

### 2026-12-30 — Session 15 (Holiday Day 6 Evening: Phase 4 COMPLETE `12/14`!!)
- **What we did:** Finished **Lab 4.6 (`F_MASS_STORAGE`) + `4.B` + `4.C`**, wrapping **all core Phase 4 (`12/14`!) a FULL DAY AHEAD!** Commented out `start_hid_watcher()` in `sweetsh.c` and added a 3rd USB composite function: 16 MiB sparse `/tmp/disk.img` (`SYS_ftruncate = 46`) -> `mass_storage.usb0/lun.0/file` (`removable=1`). Verified **`sda 16M usb File-Stor Gadget`** on Arch, formatted `ext4`, and caught a **HUGE `4.14` vs modern `e2fsprogs` trap:** Arch enabled **`orphan_file` (`0x10000`, Linux `5.15+`)** -> fixed with `tune2fs -O ^orphan_file` (Phase 16 lifesaver!). Proved **RAM page-cache incoherency live** (`second.txt` written + `sync`ed on Arch stayed invisible to `PEAK OS`'s mounted `/tmp/mnt` — why Android replaced UMS with MTP!). Mapped live `sweetin` `I2C` buses (`i2c-0..3`: empty `0-0028 nq-nci`, `2-0028 wl2866d`, `1-0038 fts_K6`, `1-005d gt9896`, `2-005a aw8624_haptic`, `3-0034`/`3-0035 aw882xx_smartpa`) and nailed `4.B`/`4.C` (`W1C` RMW trap, `SPI` vs `I2C` vs `UART`, `PTY`/`termios`, DT as probe hint). Opened starter `school/phase-05-virtual-memory/BOARD.md` + appended 5 Anki cards (`98` total!).
- **Next:** Dec 31 — spin out flagship **`peakos`/`sweetos`** public repo, start **Phase 5, Lab 5.1 (`lazy_mmap.c`)**, or optional `Lab 4.7` (`F_FS` mini-`adbd`)!

### 2026-12-30 — Session 14 (Holiday Day 6 Afternoon: `musl` + `BusyBox` + `F_HID` Party!!)
- **What we did:** Crushed **Labs 4.4–4.5 + all 4 Phase 4 mastery checkpoints (`9/14`!)**! Cross-compiled **`musl-1.2.6`** (caught GCC 16.2 `-latomic_asneeded` -> `-fno-link-libatomic` in `aarch64-musl-gcc` wrapper + symlinked `/usr/aarch64-linux-gnu/include/{linux,asm,asm-generic,mtd}`!). Measured 3-way `"hello"` showdown: **`minilib` `1,304` B vs `musl` `67,008` B vs `glibc` `532,368` B**! Built static **`BusyBox 1.37.0`** (**`1.4M`**, **`396` applets** — squashed `sha1_process_block64_shaNI` + `CONFIG_TC`!), wrote `mkrootfs.py` (`cpio S_IFLNK` symlinks!), booted `PEAK OS` PID 1 + `BusyBox sh` (`ip addr`, `rm /bin/ls` -> `/bin/busybox ls` proved!). Created `/home/pk/sweet_commands.md` cheat-sheet. Added **composite `NCM` + `HID` keyboard** (`63`-byte `report_desc` via `write_bytes` for `0x00` bytes! + `create_hidg0_node()`!). Wrote first `musl` app **`hid_type.c`** (squashed `*mod` output param, `down[2]`, `usleep(20000)`!) -> typed `hello from PEAK OS!\n` straight into Arch `bash`! Built **`hid_party.c`** + edge-triggered `start_hid_watcher()` polling `/sys/class/udc/a600000.dwc3/state == "configured"` -> **phone auto-typed `"Let's get this party started!"` & cycled `Super+1..9` × 3 on plug-in!** Recorded video for LinkedIn! Appended 6 Anki cards (`93` total).
- **Next:** **Lab 4.6 (`F_MASS_STORAGE`)** + **`4.B`** + **`4.C`** (~45 min!) -> **Phase 4 COMPLETE -> spin out `peakos`/`sweetos` repo -> Phase 5!**

### 2026-12-30 — Session 13 (Holiday Day 6 Morning: `PEAK OS` USB-C + Shell + HTTP `:8080`!!)
- **What we did:** Crushed **Phase 4 Labs 4.1–4.3 (`3/14`)** in one epic morning! Built **`usb_ncm.c`** (`5,216` B, zero `libc`, zero `ip`!) — mounted `configfs`, built `"PEAK OS"` `ncm.usb0` gadget bound to `a600000.dwc3`, configured `usb0` = `10.0.0.1/24` via dummy UDP socket + 3 `ioctl()`s (`SIOCSIFADDR`, `SIOCSIFNETMASK`, `SIOCSIFFLAGS`), and got **`ping -c 10 10.0.0.1` = `2.55–5.82 ms` FIRST TRY**! Caught NetworkManager wiping `10.0.0.2/24` (`nmcli dev set ... managed no`), `configfs` per-attribute files (`-EISDIR`), and `fd <= 0` -> `fd < 0`! Built **`sweetsh.c`** (`14,304` B, `:1337` TCP shell + `dmesg` via `SYS_syslog(116)` + `put`/`exec` + **`bootloader`** `0xa1b2c3d4` straight to `fastboot`!) — squashed `htons16` `(u16)n` stack-pointer bug and hilarious **`cat dev/zero` `-EPIPE` hang**! Built **`put_exec.py`** (`< 1s` upload/exec — ran Phase 3 `sysinfo_probe` inside `PEAK OS`!). Built **`sweetdash.c`** (`9,888` B, dark-mode HTTP/1.1 dashboard at `http://10.0.0.1:8080` + `/api/stats` JSON + `/stop`!) — zero nginx/Python/JS! Appended 6 Anki cards (`87` total).
- **Next:** Spin out flagship **`peakos` / `sweetos`** public repo (ready!) + **Lab 4.4 (`musl` + `BusyBox`)** + **Lab 4.5 (`F_HID` USB keyboard)** + **Lab 4.6** + `4.B`/`4.C`!

### 2026-12-29 — Session 12 (Holiday Day 5 Evening: Phase 3 DONE `9/10` — `sysinfo_probe` + `3.B`!)
- **What we did:** Finished **Lab 3.5 (`sysinfo_probe.c`, `7,136` B, zero `libc`!)** — caught non-root **`-13` (`-EACCES`)** across `/proc/iomem`, battery, OLED, and `/sys/class/udc` (cleared as `su` root!), squashed flipped `while (n <= 0)` -> `while (n > 0)` and extra pre-loop `m_getdents64()`! Crushed **`3.B`** (`initrd` vs `initramfs`, `SysVinit`/`OpenRC`/`systemd`/`launchd`/Android `init`/SweetOS, Unix job control)! Opened **Phase 4** (`school/phase-04-usb-gadget-configfs/BOARD.md` — `configfs` + CDC-NCM `a600000.dwc3` -> `ping 10.0.0.1`!). Appended 4 Anki cards (`81` total).
- **Next:** **Phase 4, Lab 4.1 (`usb_ncm.c` -> `ping 10.0.0.1`!)** -> **Lab 4.2 (`sweetsh` TCP shell)** -> spin out flagship **`sweetos`** repo!

### 2026-12-29 — Session 11 (Holiday Day 5 Afternoon: Phase 3 `6/10` — `devscan.c` & `procs_lab.c`!)
- **What we did:** Closed the `ramoops` mystery definitively (`reboot=w` still triggers `PM6150` `PS_HOLD` hard/cold reset!). Wrote pure-C mini-`udevd` **`devscan.c`** (`8,488` B, zero `libc`!) — squashed `||`/`&&`, `u32`/`u16` `< 0`, `dir_len`/`sizeof`, `mkdir_parents`, and ran dry-run live on `sweetin`: **`total=525` (`char=324`, `block=201`)**! Confirmed `sde49` (`b 259:52`), `mmcblk0p1` (`b 179:1`), `dri/card0` (`c 226:0`), `input/event4` (`c 13:68`), `kmsg` (`c 1:11`), `lirc0` (`246:0`), plus Android `ueventd` prepending `/dev/block/`! Wrote **`procs_lab.c`** (`5,776` B): `rt_sigaction(SIGCHLD)` returned `0` (ARM64 vDSO `sigtramp`, `g_sigchld_count=1`!), watched **orphan reparent `4321 -> 1`** (after catching cached `my_ppid` snapshot + multicore interleaving!), **zombie `state=Z`** both before & after `kill -9` (`vsize=0, rss=0`, `10752 = 0x2a00 = 42 << 8`), and **child `NULL` deref (`KILLED by sig=11 core=0 raw=0xb`)** while parent survived! Appended 5 Anki cards (`77` total).
- **Next:** **Lab 3.5 (`sysinfo_probe.c`)** + **`3.B` zoom-out** (~25–30 min!) -> **Phase 3 COMPLETE -> Phase 4 USB-C CDC-NCM shell!**

### 2026-12-29 — Session 10 (Holiday Day 5 Morning: FIRST SweetOS Boot + SOS Torch!)
- **What we did:** Crushed **Phase 3 Labs 3.1 & 3.2 (`2/10`)**! Built pure-Python `mkcpio.py` (`newc` `"070701"`, caught & fixed `b"0"` vs `b"\x00"` + `(4 - l) % 4` + learned why `110 % 4 = 2` means padding `110 + namesize`!) verified first try by GNU `cpio -tv`. Built zero-`libc` `init_v1.c` using Phase 1 `minilib.h` (**`2,888` B** base -> **`1,198×` smaller** than Android 16's `3.30 MiB` `/init`!; **`1,450` B** `cpio.gz` -> **`1,076×` smaller**!). Packed `test-boot-v1.img` (`18M`, byte-for-byte header match!). **FIRST `fastboot boot` into SweetOS PID 1** -> `return 77` + `panic=5` auto-rebooted cleanly! Caught `PM6150` dropping `PS_HOLD` / cold-resetting even on real kernel panic (wiping `ramoops`). Added `sysfs` torch SOS helper (`led:torch_0=80`, `led:switch_0=1`, `3,560` B / `1,704` B `cpio.gz`) -> **watched `sweetin` blink SOS `100×` with ZERO Android running** (and posted the video reel on LinkedIn!). Cleared up MMU, RAM disk vs `initrd`, Unix `mode` octal-to-hex, and when `/sys`/`/proc` `kobject`s appear (`1.47s` pre-PID 1!). Appended 5 Anki cards (`72` total).
- **Next:** Optional 60s `reboot=w` `ramoops` test -> **Lab 3.3 (`devscan.c` mini `udevd`)** -> **Lab 3.4** (`clone`/orphans/zombies/`SIGCHLD`) -> **Lab 3.5** + **`3.B`** (~2–2.5 hrs left in Phase 3!).

### 2026-12-28 — Session 9 (Holiday Day 4 Afternoon: Phase 2 COMPLETE `11/11`!)
- **What we did:** Crushed **ALL of Phase 2 (`11/11`)**! Built `inspect_bootimg.py` (fixed Python slice + `ramdisk` advance + caught legendary **`+` beats `&` precedence bug**: `26 & 2127 = 10` vs `2026`!), extracted real `kernel` (`46.6 MiB` raw, `ARMd` @ `0x38`), `ramdisk.cpio.gz`, `dtb.img` (`346,902` B FDT v17). Unpacked Android 16 stage-1 ramdisk (**3 files**: `3.30 MiB` static `/init` + 2 `fstab`s + 7 empty dirs). Decompiled `sweet.dts` (**`17,079` lines**, `d0 0d fe ed`, `ufshc@1d84000`, `dwc3@a600000`, `kgsl-3d0@5000000`, `phandle` L2->L3, `/chosen/bootargs`!). **Hot-unplugged cores 1–7 live via `PSCI`** (`nproc = 1`, felt lag!). Tested `ramoops` live -> caught **PMIC `Hard Reset and 'cold' boot`** wiping `0xB0000000` on clean `adb reboot`! Decoded **`ARMd` header** (`code0 = 0x148e0000` -> `b #37224448`, `7.79 MiB` `.bss`/pgtables, `4K` LE anywhere), verified `1.47 s` boot to `Freeing unused kernel memory: 6144K`, nailed `2.6` + `2.B` (`svc #0` vs `smc #0`, ACPI AML vs DT, `S-EL1` isolation)! Appended 6 Anki cards (`67` total).
- **Next:** **PHASE 3 — BUILD & BOOT YOUR VERY OWN PURE-C PID 1 OS ON `sweetin`!!** (`mkcpio.py`, `init_v1.c`, `test-boot-v1.img` via RAM-only `fastboot boot`!)

### 2026-12-28 — Session 8 (Holiday Day 4 Midday: Phase 1.5 COMPLETE `7/7`!)
- **What we did:** Crushed **ALL of Phase 1.5 (`7/7`)**! Built zero-C **`hello_asm`** (**`1,224` B**, `36` B `.text`, `exit=7` — beat Clang's `hello_raw` by >2x and caught `lld` relaxing `adrp`+`add` -> `nop`+`adr`!). Wrote **`fib_asm.S`** from blank skeleton (`sum10` leaf `55` + recursive `fact(5)` `120` = **`exit=175`**, LIFO `ldp` pops, organically hit & fixed missing `ldp` `x30` loop + `fact(10)` `0x375F00` -> `exit=0` 8-bit wrap!). Compared **`my_ls_O0.s` vs `my_ls_O2.s`** (caught `sub sp, sp, #1, lsl #12`, `svc` `3` -> `17` inlining, `stp -96`, `__stack_chk_guard`!), nailed `2048/16/4 = 32` insns per `VBAR_EL1` vector slot, and cleared `SIGILL` vs `SIGKILL`! Appended 6 Anki cards (`61` total).
- **Next:** Launch **Phase 2 (`boot.img` v2, Device Tree `dtb.img`/`dtbo.img`, live `ramoops`)** — cracking open the real Snapdragon bootloader payload!

### 2026-12-28 — Session 7 (Holiday Day 4 Morning: Phase 1B COMPLETE `9/9`!)
- **What we did:** Woke up early (9:15 AM!) and crushed **Lab 1B.4 (`whiteboard.c`)** with a **3/3 prediction sweep** (`"ABABABGH"`, signed vs unsigned `p_strcmp(0x7f, 0x80)` = `-1` vs `+255`, why forgetting `(char *)` subtracts `sizeof(node)*8`!). Cleared up **UB** (`-O2` optimizer contract + `-fsanitize=undefined`), why `*(uint8_t *)&x` detects endianness legally, `MY_OFFSETOF` inside-out + `__builtin_offsetof`, and `while (*p && *p == *q)`! Wrapped **Phase 1B (`9/9`)**, appended 6 Anki cards (`55` total).
- **Next:** Launch **Phase 1.5 — ARM64 Assembly Crash Course** (`hello_asm.S`, `fib_asm.S` + break `x30`, `-S` / `head.S`!).

### 2026-12-27 — Session 6 (Holiday Day 3: Phase 1 DONE, `minilib` LIVE, Phase 1B `3/9`!)
- **What we did:** Created **`Phase 1B — Embedded C & Bitwise Gauntlet`** chapter, finished **Phase 1 (`13/13`)** (`elf_summary.py` across all 8 binaries: `hello_raw` `1,304` B, `layout` `bss=4,096`, `traps_x86` `mach=62` `bss=8` `DYN`), polished & shipped standalone public repo **`github.com/pkay-1337/minilib`** (5 commits preserving real original dates, zero warnings, MIT license, privacy-clean, human-verbose README!). Then crushed **Phase 1B Labs 1B.1–1B.3 (`3/9`)**: `-O0` vs `-O2` `static` constant-folding (`#0x64` = `99+1`), `wait_plain -> ret` (`mustprogress`) vs 3-insn `wait_volatile` loop, LLVM IR overview, 3-Step Inside-Out Rule (nailed `signal()` word-for-word!), arrays-vs-pointers decay, `struct sweet_ops` driver vtable, stacked-binary **`bitops.h`** (caught `0x0000000056789000` bug, `bswap32/64` -> `rev`/`bswapl`, C bitfield `0x1234555a`!). Locked 4-step teaching order (**context -> walkthrough -> prediction -> code**) into `TUTOR.md`; appended 14 Anki cards total today (`49` cards!).
- **Next (tomorrow!):** **Lab 1B.4 (`whiteboard.c`)** + 4 mastery checkpoints -> wrap **Phase 1B** & jump straight into **Phase 1.5 (ARM64 Assembly Crash Course!)**!

### 2026-12-25 — Session 5 (Holiday Day 1 Morning: Labs 1.5 & 1.6 Done!)
- **What we did:** Compared `traps_x86` (Arch `x86-64`) vs `traps` (`sweetin` ARM64): `(int)(char)-1` = `-1` vs **`255`**, `struct padded` = **`24` B** (7 B mid + 7 B tail pad) vs `packed_s` = `10` B, unaligned `u64` load returned `0x8877665544332211` on both (little-endian + Kryo 470 unaligned EL0 allowed!). Student wrote zero-libc **`mini_readelf.c`** (`6,136` B binary!), caught & fixed 4 real C bugs (`envp` arg, missing `return`, `&(eh.e_phoff) + i*56` -> `buf + eh.e_phoff + (u64)i * eh.e_phentsize`, `%ul` -> `%lu`), and matched **`llvm-readelf -h -l layout` byte-for-byte** plus decoded `/system/bin/ls` (`e_type=3` `ET_DYN` + `INTERP: /system/bin/linker64`)! Added 100-char line-wrap rule & **"never delete completed lab materials"** rule to `TUTOR.md`; appended 7 Anki cards.
- **Next (after lunch!):** Complete **Lab 1.7** (`c_drills.c` + Python `elf_summary.py`) + Phase 1 mastery checkpoints -> wrap **Phase 1 (`13/13`)** & spin out **`sweet-minilib`** public repo!

### 2026-12-24 — Session 4 (Planning, Qualcomm BSP Career Drills, WLAN & March Pace Tracker)
- **What we did:** Researched live **Qualcomm Bangalore** kernel/BSP/firmware/associate JDs. Integrated all **Group 1** BSP additions seamlessly into `SWEET_OS_SYLLABUS.md` (Labs `1.7`, `2.6`, `4.C`, `5.8`, `6.C`, expanded `9.6`, `10.C`, `11.C`, `12.C`, `13.C`, `15.C`), parked **Group 2** as **Appendix H**, and added full **WLAN labs (`Lab 9.7` `802.11`/`nl80211`/`qca_cld3` vs `ath10k` + `Lab 11.8` virtual `sweetwifi.ko` FullMAC driver & `mac80211_hwsim`)** — syllabus now **3,112+ lines**, all 18 dashboard counts verified exact! Built **Target Pace Tracker** (Goal: **2027-03-31**, starting 9-day chhuti **Dec 25–Jan 2**) and added tutor pace check-in rule to `TUTOR.md`.
- **Next session (Holiday Day 1 — Dec 25):** Finish **Phase 1** (`Lab 1.5 traps.c` + `Lab 1.6 mini_readelf.c` + `Lab 1.7` C drills)!

### 2026-12-23 — Session 3 (Phase 1 Labs 1.2, 1.3 & 1.4 Done!)
- **What we did:** Crushed **3 full labs** (`Phase 1: 5/12`)! Ran **`show_stack`** (decoded `AT_PAGESZ=0x1000`, `AT_BASE=0`, **`AT_HWCAP=0x119fff`** matching all 16 `/proc/cpuinfo` bits!). Scaffolded **`minilib.h`** (catching ARM64's **`O_DIRECTORY = 1<<14`** trap vs x86's `1<<16`!), student wrote **`my_cat.c`** (`5.0 KB`) & **`my_ls.c`** (`5.4 KB`), caught & fixed 4 real systems-C bugs (`usize n` turning `-EISDIR` into 18 quintillion, `m_close(0)`, `m_memcpy` overflow, missing `while` loop that dropped `316` files in `/system/bin` -> fixed to **`450 == 450`**!). Wrote **`link.ld`** + **`layout.c`**, matched every address to `/proc/self/maps`, caught `lld` 64 KiB padding (`74 KB`), and proved `.rodata` write protection is enforced by the **MMU hardware (`SIGSEGV`)**!
- **Next session:** Complete **Lab 1.5 (`traps.c`)** + **Lab 1.6 (`mini_readelf.c`)** to finish Phase 1!

### 2026-12-22 — Session 2 (Phase 1 Start: `hello_raw` + `svc #0` + `auxv`)
- **What we did:** Opened `school/phase-01-freestanding-c-syscalls/BOARD.md`. Replaced waiter analogy with direct `EL0 -> svc #0 -> EL1` C view (much clearer!). Student compiled & ran zero-libc **`hello_raw`** (`1,304` B total, **`76` B `.text`**, 19 ARM64 instructions!) on Snapdragon 732G. Explained `__asm__ volatile` line by line and why `__builtin_unreachable()` hides the `ret` epilogue. Student ran Failure Mode B (`SYS_write = 9999`) and saw **`exit=218`** (`256 - 38 = -ENOSYS & 0xff`!). Added missing `1.B` topics (LP64 vs LLP64, endianness, `PT_INTERP`/`GOT`/`PLT`), loaded **Lab 1.2 (`show_stack.c`)**, and answered *"what is `auxv`?"*.
- **Key discoveries:** First-time reading of real ARM64 `llvm-objdump -d` prologue/epilogue (`stp q0,q1,[sp,#-0x30]!` / `add sp,sp,#0x30; ret`); `hello_raw` verified working directly on Android 16 without Bionic libc.
- **Next session:** Complete **Lab 1.2 (`show_stack.c`)** predictions + run it on `sweetin`, then start **Lab 1.3 (`minilib.h`)**!

### 2026-12-22 — Session 1 (Class 0: Phase 0 Complete!)
- **What we did:** Finished ALL of **Phase 0 (`9/9`)**! Student took `boot`/`dtbo`/`vbmeta` + `ref/` backups via `adb exec-out` and I pulled `recovery`/`modemst1`/`modemst2`/`persist` — all 7 matched exact byte sizes, magic headers (`ANDROID!`, `0xd7b7ab1e`, `AVB0`, `ext4` `0xef53` @ `0x438`), locked `chmod 400`, hashed in `SHA256SUMS`, and mirrored to `/storage/EA75-F009/sweet-os-backups/` (**83.3 MB/s**, 7/7 SHA-256 `OK`, 157 GiB free). Tested `adb reboot bootloader` -> `fastboot devices` -> `fastboot reboot` cleanly. Verified `ramoops` (`0xB0000000`, 4 MiB) & cleared up `PBL`/`XBL`/`ABL`/`GPT` + warm-reset DRAM retention. Initialized git repo (`main`) with strict `.gitignore` and added auto commit/push rule to `TUTOR.md`.
- **Important hardware discovery:** Physical **Volume Up / Volume Down buttons are broken** (`Power` works) -> locked permanent RAM-only `fastboot boot` rule across `TUTOR.md`/`PROGRESS.md`/`BOARD.md`; use touchscreen (`goodix_ts`) for Phase 8/16 menus!
- **Next session:** Begin **Phase 1, Lab 1.1** (`school/phase-01-freestanding-c-syscalls/`).

### 2026-12-22 — Session 0 (Setup, Syllabus, Folders & Tutor Protocol)
- **What we did:** Probed `sweetin` live over `adb`, verified KernelSU root and stay-awake (`15`), checked host Arch Linux specs (84 GiB free, 7.5 GiB RAM, `clang 23.1.5`, `mkbootimg`, `dtc`). Built `SWEET_OS_SYLLABUS.md` (2,923 lines — Phases 0–16, `X.B Beyond Your Phone` universal context in all 17 phases, Appendices A–G), `PROGRESS.md`, `TUTOR.md`, and all 18 phase folders inside `school/`. Added the **`BOARD.md` living whiteboard protocol** (short chat, rich editable board!) to `TUTOR.md`.
- **Key findings:** `boot.img` v2 (`page_size=4096`), `ramoops` @ `0xB0000000` (4 MiB), `PANIC_TIMEOUT=5`, `VA_BITS=39` (3-level page table), `CONFIG_DEVTMPFS=n`, `a600000.dwc3` CDC-NCM, 238 GiB exFAT microSD already inserted (`mmcblk0p1`, UUID `EA75-F009`), `panel0-backlight`, `CONFIG_WIREGUARD=y`, `/dev/lirc0` IR blaster, running kernel built with Android Clang 12.0.5 (`r416183b`).
- **Next session:** Start **Phase 0, Lab 0.1 & Lab 0.2** — create `school/phase-00-lab-setup/BOARD.md`, verify tools, and capture SHA-256 golden backups into `school/phase-00-lab-setup/backups/` using `adb exec-out`.
