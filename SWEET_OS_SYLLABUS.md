# Sweet OS Engineering Syllabus: Beginner to Expert (Experiment-First)

> **Target Hardware:** Xiaomi Redmi Note 10 Pro Max (`sweetin` / `M2101K6P`, serial `6e8b3405`)
> **SoC:** Qualcomm Snapdragon 732G (`SDMMAGPIE` / `SM7150-AC`) — 6x Kryo 470 Silver (`0x805`) + 2x Kryo 470 Gold (`0x804`), Adreno 618 GPU, ~5.3 GiB usable RAM, UFS storage (`1d84000.ufshc`)
> **Baseline Kernel:** `4.14.357-openela-dvstrg-kns-g7a173ea96171` (OpenELA LTS 4.14 + KernelSU Next, A-only partition layout, built with Android Clang 12.0.5 / LLD 12.0.5)
> **Baseline OS on Disk:** Android 16 / LineageOS `23.2-20261217-NIGHTLY-sweet` (stays **untouched** throughout early phases!)
> **Host Lab Machine:** Arch Linux, Intel i3-1115G4 (2C/4T), 7.5 GiB RAM + 4 GiB swap, ~84 GiB free disk, `clang 23.1.5` (with `aarch64` backend), `lld`, `dtc`, `mkbootimg`, `adb`, `fastboot`
> **Generated:** 2026-12-22
> **Philosophy:** *Learn operating systems and kernels by writing C, running real experiments on real silicon, breaking things safely inside RAM, reading the wreckage from `ramoops`, and fixing them yourself.*

---

## How to Use This Syllabus

You already know C. That means you already know pointers, structs, bitwise operators, arrays, heap vs stack, and compilation. This syllabus bridges the gap from **"I can write C programs on Linux"** to **"I understand every layer from bootloader to scheduler to virtual memory to DRM pixels to USB protocol descriptors to kernel drivers to eBPF to Android internals — and I can build and debug them on an ARM64 phone."**

### The Experiment Loop (Follow This for Every Single Lab)

Every lab in this document follows the scientific method for systems engineering:

1. **Predict (Hypothesis):** Before running anything, write down in one sentence what you expect the hardware or kernel to do.
2. **Build & Run:** Compile the minimal C code or command. Keep each experiment small (50–300 lines of C) so nothing hides behind a framework.
3. **Observe:** Inspect the real output — `dmesg`, `/proc`, `/sys`, `ramoops`, `llvm-objdump`, `strace`, oscilloscope-style timestamps via `cntvct_el0`, or pixels on the OLED.
4. **Break It Intentionally:** Every lab includes a **Failure Mode Experiment**. Real OS intuition comes from seeing *why* a missing barrier, wrong syscall number, unaligned DMA buffer, or dead PID 1 fails.
5. **Explain It Back:** Write 3–5 lines in your own words in your lab log (see Appendix E). If you cannot explain *which register, struct, or kernel function* caused what you saw, re-read the theory section and run it again.

### Notation Used Throughout This Document

- `[BEGINNER]` — Builds core mental models; doable immediately with zero prior kernel knowledge.
- `[INTERMEDIATE]` — Combines multiple subsystems (e.g., C + `ioctl` + `configfs` + ARM64 ABI).
- `[ADVANCED]` — Deep kernel/architecture internals, custom kernel builds, drivers, eBPF, race hunting.
- `[EXPERT]` — Open-ended systems engineering, mainline Linux bring-up, original research/capstones.
- **HOST>** — Run on your Arch Linux laptop.
- **ANDROID>** — Run inside `adb shell` while booted into LineageOS.
- **SWEETOS>** — Run inside your own custom OS (over USB-C NCM shell, USB serial, or OLED terminal).
- **FASTBOOT>** — Run while the phone is in bootloader (`adb reboot bootloader`).
- **SAFETY TAGS:**
  - `[SAFE-RAM]` — Uses `fastboot boot` or userspace; leaves flash storage untouched. Rebooting restores LineageOS.
  - `[CAUTION]` — Reads raw partitions or modifies `/sys`/`/proc` temporarily; double-check exact device paths.
  - `[DANGER-FLASH]` — Writes to flash storage (`fastboot flash`, `dd of=/dev/block/...`). Never run without a verified backup and double-checking partition names!

### Golden Rule of Experimentation on `sweetin`

```
NEVER flash /dev/block/sde49 (boot) while iterating!
ALWAYS use:
    HOST> fastboot boot my-test-boot.img
```

Because `CONFIG_PANIC_TIMEOUT=5` is enabled in the running kernel:
- If your custom `/init` crashes, returns from `main()`, segfaults, or panics the kernel,
- the kernel dumps the log into `ramoops` at physical address `0xB0000000` (4 MiB reserved),
- waits **5 seconds**,
- and **reboots straight back into your untouched LineageOS 23.2**,
- where you run `ANDROID> su -c "cat /sys/fs/pstore/console-ramoops-0"` and read every single line printed by your broken OS!

You literally have an unbrickable hardware flight recorder sitting on your desk.

---

## Complete Learning Roadmap

```
  [Phase 0]  Lab Setup, Safety, Backups, Arch Toolchain, Hardware Map
      |
      v
  [Phase 1]   Freestanding C, ELF, Linker Scripts, ARM64 ABI, Raw svc #0 Syscalls
      |
      v
  [Phase 1.5] ARM64 Assembly Crash Course (x86-64 -> AArch64 Bridge + Pure .S Labs!)
      |
      v
  [Phase 2]  Boot Chain (PBL->XBL->ABL->Kernel), boot.img v2, Device Trees, ramoops
      |
      v
  [Phase 3]  YOUR FIRST OS: Pure-C PID 1, CPIO initramfs, Manual /dev (no devtmpfs!)
      |
      v
  [Phase 4]  USB-C Gadget Engineering (CDC-NCM TCP Shell, HTTP, FunctionFS, HID, Mass Storage)
      |
      +--------------------+--------------------+--------------------+
      |                    |                    |                    |
      v                    v                    v                    v
  [Phase 5]            [Phase 6]            [Phase 7]            [Phase 8]
  Virtual Memory       Scheduling, IRQs,    VFS, Block I/O,      Bare-Metal DRM/KMS
  39-bit ARM64 MMU,    EAS (6+2 Kryo 470),  UFS, ext4/f2fs,      120 Hz OLED, VT100,
  TLB, CoW, SLUB       Atomics, RCU, Futex  Persistent Rootfs    Touch & Haptics
      |                    |                    |                    |
      +--------------------+--------------------+--------------------+
                                     |
                                     v
  [Phase 9]  Linux Networking Stack, Raw AF_PACKET, Netlink, QMI/QRTR SoC Radio Reality
      |
      v
  [Phase 10] Build Your Own sweet Linux 4.14 Kernel (Enable devtmpfs, fbcon, kprobes, ftrace!)
      |
      v
  [Phase 11] Real Kernel Modules & Drivers (char dev, /proc, sysfs, DT platform_driver, IRQ, DMA)
      |
      v
  [Phase 12] Tracing, Profiling, Debugging & Raw eBPF (1188 events, kprobes, perf, BPF JIT)
      |
      v
  [Phase 13] Containers, Namespaces, seccomp-bpf, SELinux, Mitigations, AVB & KernelSU
      |
      v
  [Phase 14] Android OS Internals Through Kernel Eyes (Raw C Binder, Zygote, SurfaceFlinger, APEX)
      |
      v
  [Phase 15] 6 Expert Capstones + Mainline Linux 6.x Porting + Upstream Contribution
      |
      v
  [Phase 16] Real Linux Distros & Multi-Boot (Alpine, Arch ARM, Debian, postmarketOS, OLED Menu)
      |
      v
  [Appendix G] Future Exploration Backlog (No-Linux Bare-Metal, JIT/dbg, IR/USB-Host/Audio, Fuzzing)
```

---

## Table of Contents

- [Phase 0 — Lab Setup, Safety Architecture & Hardware Reconnaissance](#phase-0--lab-setup-safety-architecture--hardware-reconnaissance)
- [Phase 1 — Freestanding C, ELF Internals & Raw ARM64 Syscalls](#phase-1--freestanding-c-elf-internals--raw-arm64-syscalls)
- [Phase 1.5 — ARM64 Assembly Crash Course (`x86-64` -> `AArch64` Bridge)](#phase-15--arm64-assembly-crash-course-x86-64---aarch64-bridge)
- [Phase 2 — Boot Chain Forensics, `boot.img` v2, Device Trees & `ramoops`](#phase-2--boot-chain-forensics-bootimg-v2-device-trees--ramoops)
- [Phase 3 — Building Your First Custom OS: Pure-C PID 1 & `initramfs`](#phase-3--building-your-first-custom-os-pure-c-pid-1--initramfs)
- [Phase 4 — USB-C Gadget Engineering (`configfs`, NCM Shell, FunctionFS, HID, Storage)](#phase-4--usb-c-gadget-engineering-configfs-ncm-shell-functionfs-hid-storage)
- [Phase 5 — Memory Management & ARM64 39-Bit Virtual Memory Internals](#phase-5--memory-management--arm64-39-bit-virtual-memory-internals)
- [Phase 6 — Scheduling, Interrupts, Concurrency & ARM64 Multicore Architecture](#phase-6--scheduling-interrupts-concurrency--arm64-multicore-architecture)
- [Phase 7 — Filesystems, Block I/O, UFS Storage & Persistent Dual-Boot Rootfs](#phase-7--filesystems-block-io-ufs-storage--persistent-dual-boot-rootfs)
- [Phase 8 — Bare-Metal Display, Graphics, Input & Haptics (No Android, No X11)](#phase-8--bare-metal-display-graphics-input--haptics-no-android-no-x11)
- [Phase 9 — Linux Networking Stack, Raw Sockets, Netlink & Qualcomm Radio Architecture](#phase-9--linux-networking-stack-raw-sockets-netlink--qualcomm-radio-architecture)
- [Phase 10 — Building Your Own `sweet` Linux Kernel (`4.14.x`) From Source](#phase-10--building-your-own-sweet-linux-kernel-414x-from-source)
- [Phase 11 — Writing Real Linux Kernel Modules & Hardware Drivers](#phase-11--writing-real-linux-kernel-modules--hardware-drivers)
- [Phase 12 — Tracing, Profiling, Kernel Debugging & Raw eBPF on `4.14`](#phase-12--tracing-profiling-kernel-debugging--raw-ebpf-on-414)
- [Phase 13 — Containers, Namespaces, Security, Exploit Defenses & Verified Boot](#phase-13--containers-namespaces-security-exploit-defenses--verified-boot)
- [Phase 14 — Bridging Back to Android OS Internals (With Kernel Eyes)](#phase-14--bridging-back-to-android-os-internals-with-kernel-eyes)
- [Phase 15 — Expert Capstones, Mainline Linux `6.x` & Upstream Engineering](#phase-15--expert-capstones-mainline-linux-6x--upstream-engineering)
- [Phase 16 — Real Linux Distros, Multi-Booting & Pocket Server](#phase-16--real-linux-distros-multi-booting--pocket-server)
- [Appendix A — Exact Device & Kernel Cheat-Sheet (`sweetin` / `6e8b3405`)](#appendix-a--exact-device--kernel-cheat-sheet-sweetin--6e8b3405)
- [Appendix B — ARM64 (`AArch64`) Quick Reference](#appendix-b--arm64-aarch64-quick-reference)
- [Appendix C — Verified ARM64 Linux Syscall Numbers Table](#appendix-c--verified-arm64-linux-syscall-numbers-table)
- [Appendix D — Troubleshooting, Recovery & Panic-Decoding Playbook](#appendix-d--troubleshooting-recovery--panic-decoding-playbook)
- [Appendix E — Progress Tracker, Lab Log Template & Reading List](#appendix-e--progress-tracker-lab-log-template--reading-list)
- [Appendix F — 52-Week Pacing Schedule (Beginner to Expert)](#appendix-f--52-week-pacing-schedule-beginner-to-expert)
- [Appendix G — Future Exploration Backlog (Optional Deep-Dive Tracks)](#appendix-g--future-exploration-backlog-optional-deep-dive-tracks)
- [Appendix H — Post-Completion Career & Qualcomm BSP Track (Group 2)](#appendix-h--post-completion-career--qualcomm-bsp-track-group-2)

---

## Phase 0 — Lab Setup, Safety Architecture & Hardware Reconnaissance

- **Difficulty:** `[BEGINNER]`
- **Estimated Time:** 1–2 sessions (2–4 hours)
- **Goal:** Organize a clean workspace, back up irreplaceable phone partitions, understand exactly which partitions can never be touched, and assemble a lightweight Arch Linux cross-compilation setup.

### 0.1 Core Concepts

1. **Why phones differ from PCs when learning OS dev**
   - On x86 PCs you have BIOS/UEFI, VGA text buffer at `0xB8000`, PS/2 keyboard, and QEMU/GRUB.
   - On a Snapdragon smartphone you have:
     - **A signed multi-stage bootloader chain** (`PBL` in mask ROM -> `XBL` -> `TZ`/`AOP` -> `ABL` UEFI bootloader)
     - **No VGA text mode and no external UART pins** exposed without opening the phone and soldering to test pads (`ttyMSM0` @ `0x880000`, 115200 8N1)
     - **One super-fast communication pipe:** USB-C (`a600000.dwc3` Dual-Role controller)
     - **A real 1080x2400 120 Hz OLED panel** driven by Qualcomm DPU/MDSS via Linux DRM/KMS (`/dev/dri/card0`)
     - **Rich sensors/actuators** you can actually feel and touch (`goodix_ts`, `aw8624_haptic`, `qpnp_pon`, `gpio-keys`)
     - **Persistent RAM crash ring (`ramoops`)** that acts as your serial console when debugging crashes

2. **A-only vs A/B partition layouts**
   - Your `sweetin` uses an **A-only** layout (`getprop ro.boot.slot_suffix` is empty).
   - There is a single `boot` partition (`/dev/block/sde49`, 128 MiB) and a separate `recovery` partition (`/dev/block/sda30`, 128 MiB).
   - Because recovery is separate and **OrangeFox** is already available in `/home/pk/sweet-flash/OrangeFox-R12.0_2-sweet-recovery.img`, you always have an independent rescue environment even if `boot` ever broke.

3. **Partition safety tiers (MEMORIZE THIS)**

| Tier | Partitions | Rule |
|---|---|---|
| **IRREPLACEABLE (Back up now!)** | `modemst1` (`sdf5`, 8M), `modemst2` (`sdf6`, 8M), `persist` (`sdf7`, 64M), `fsg`, `cdt` | Contains factory IMEI, RF calibration, Wi-Fi/BT MACs, sensor calibration. **NEVER write, erase, or format these.** |
| **BOOTLOADER (Do not touch)** | `xbl`, `xblbak`, `xbl_config`, `abl` (`sde36`, 2M), `ablbak`, `aop`, `tz`, `cmnlib*`, `keymaster` | Hard-brick territory (requires EDL 9008 flashing). Never touch. |
| **BOOT / KERNEL** | `boot` (`sde49`, 128M), `dtbo` (`sde45`, 32M), `vbmeta*` (`sde10/12/13`, 128K each) | Back up cleanly. Use `fastboot boot` in RAM instead of flashing. |
| **RECOVERY** | `recovery` (`sda30`, 128M) | Keep working OrangeFox recovery here as your safety net. |
| **ANDROID OS** | `super` (`sda25`, 8.5G), `userdata` (`sda34`, ~107G), `metadata` (`sda21`, 16M), `cache` (`sda31`, 384M) | Leave intact while using `fastboot boot`. Later (Phase 7), loop-files inside `userdata` or an SD card let you persist your OS cleanly. |

4. **Your laptop's disk budget (84 GiB free)**
   - Phase 0–9 (custom OS, userspace tools, musl, BusyBox, Alpine rootfs): **< 2 GiB total**
   - Phase 10–12 (shallow `sweet` 4.14 kernel source + Clang 12 prebuilt + build dir + ccache): **~8–14 GiB**
   - Phase 15 (optional mainline Linux 6.x shallow clone + build): **~6–10 GiB**
   - Never run a full AOSP sync (`250–350 GiB`) on this 84 GiB drive.

### 0.2 Workspace Directory Layout

Create a clean lab repo (initialize `git` so every experiment is versioned):

```
~/sweet-os/
  ├── backups/        # Read-only backups of boot, dtbo, vbmeta, recovery, EFS/persist (chmod 400!)
  ├── kernel-ref/     # Extracted Image.gz, dtb.img, dtbo.img, config from running phone
  ├── tools/          # Your Python scripts (mkcpio.py, inspect_bootimg.py, parse_elf.py)
  ├── labs/
  │   ├── phase01/    # Freestanding C & svc #0
  │   ├── phase02/    # Boot header & DTB experiments
  │   ├── phase03/    # Custom PID 1 & initramfs
  │   └── ...
  ├── rootfs/         # Staged initramfs trees
  ├── out/            # Built binaries, initramfs.cpio.gz, test-boot.img
  ├── logs/           # Experiment logs & captured ramoops dumps
  └── docs/           # Notes, diagrams, memory maps
```

### 0.B Beyond Your Phone — Universal OS & Systems Context
- **PC/Server vs Phone vs Embedded:** Compare `MBR`/`BIOS` vs `GPT`/`UEFI` (your Arch laptop!) vs Android's partition layouts (`A-only` like `sweetin` vs `A/B` seamless slots with `boot_a`/`boot_b` and rollback protection).
- **CPU Architecture Landscape:** `x86-64` (desktops/servers, CISC-fronted, legacy baggage), `ARM64` (`AArch64`, phones/Apple Silicon/AWS Graviton), `RISC-V` (open ISA, fast-growing embedded/research).
- **Self-Discovering vs Described Hardware:** Why PCs discover devices automatically over **PCIe / ACPI** while ARM/RISC-V SoCs use **Device Trees (`DTB`)**.
- **Bonus Lab Habit:** Whenever a concept feels weird on `sweetin`, compare it right on your **Arch x86-64 laptop** (`/proc/iomem`, `/proc/config.gz` or `/boot`, `lsblk`, `efibootmgr`, `lspci`).

### 0.3 Hands-On Labs

#### Lab 0.1 — Install Only What's Missing on Arch Linux `[SAFE-RAM]`
- **What you already have:** `clang 23.1.5` (with `aarch64` target), `lld`, `llvm-ar`, `llvm-nm`, `llvm-objdump`, `llvm-objcopy`, `llvm-readelf`, `llvm-addr2line`, `cpio`, `gzip`, `xz`, `zstd`, `dtc`, `mkbootimg`, `python3`, `make`, `ninja`, `cmake`, `ccache`, `nc`, `ip`, `strace`, `gdb`, `adb`, `fastboot`.
- **Optional lightweight additions** (install when you reach the phase that needs them):
  - `qemu-user-static` or `qemu-system-aarch64` (test ARM64 binaries/kernels before touching the phone)
  - `aarch64-linux-gnu-gcc` or `aarch64-linux-gnu-binutils` (optional comparison against Clang)
  - `socat`, `tcpdump`, `picocom` (Phase 4 & Phase 9 networking/debugging)
  - `musl` / cross-musl (or build a tiny `musl` for `aarch64` in Phase 4 — only ~3 MiB!)
- **Verify:**
  ```bash
  HOST> clang --print-targets | grep aarch64
  HOST> mkbootimg --help | head -n 10
  HOST> dtc --version
  HOST> adb devices -l
  ```
- **Failure Mode:** Notice what happens if you run `clang -target aarch64-linux-gnu hello.c` right now — it compiles an `.o` object file fine, **but fails at link time** because you don't have an ARM64 `libc` (`crt1.o`, `libc.so`) installed yet! That is *perfect* — Phase 1 starts with `-nostdlib` freestanding C so you understand what `libc` actually does before using one.

#### Lab 0.2 — Create Your Golden Backups `[CAUTION]`
- **Hypothesis:** Reading raw block devices with `dd` produces byte-exact backups matching partition sizes.
- **Action:**
  ```bash
  HOST> mkdir -p ~/sweet-os/backups ~/sweet-os/kernel-ref
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/boot bs=4M 2>/dev/null"' > ~/sweet-os/backups/boot.img
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/dtbo bs=4M 2>/dev/null"' > ~/sweet-os/backups/dtbo.img
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/vbmeta bs=128K 2>/dev/null"' > ~/sweet-os/backups/vbmeta.img
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/recovery bs=4M 2>/dev/null"' > ~/sweet-os/backups/recovery.img
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/modemst1 bs=1M 2>/dev/null"' > ~/sweet-os/backups/modemst1.img
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/modemst2 bs=1M 2>/dev/null"' > ~/sweet-os/backups/modemst2.img
  HOST> adb exec-out 'su -c "dd if=/dev/block/by-name/persist bs=4M 2>/dev/null"' > ~/sweet-os/backups/persist.img
  HOST> adb shell 'zcat /proc/config.gz' > ~/sweet-os/kernel-ref/running.config
  HOST> adb shell 'cat /proc/cmdline' > ~/sweet-os/kernel-ref/running.cmdline
  HOST> adb shell 'su -c "cat /proc/iomem"' > ~/sweet-os/kernel-ref/running.iomem
  HOST> sha256sum ~/sweet-os/backups/*.img > ~/sweet-os/backups/SHA256SUMS
  HOST> chmod 400 ~/sweet-os/backups/*.img
  ```
- **Why `adb exec-out` (not `adb shell`) for `.img` dumps?** `adb exec-out` skips PTY allocation and guarantees raw binary bytes are never mangled with `\r\n` line endings! (Redirecting `dd`'s stderr `2>/dev/null` also prevents `records in/out` text from contaminating the image!)
- **Verify:** Check exact byte sizes!
  - `boot.img` MUST be exactly `134,217,728` bytes (128 MiB)
  - `recovery.img` MUST be exactly `134,217,728` bytes (128 MiB)
  - `dtbo.img` MUST be exactly `33,554,432` bytes (32 MiB)
  - `vbmeta.img` MUST be exactly `131,072` bytes (128 KiB)
  - `modemst1.img` / `modemst2.img` MUST be exactly `8,388,608` bytes (8 MiB)
  - `persist.img` MUST be exactly `67,108,864` bytes (64 MiB)
  - Check `boot.img` starts with ASCII `ANDROID!` (`xxd -l 16 ~/sweet-os/backups/boot.img`).
  - **Best practice:** Copy `modemst1.img`, `modemst2.img`, and `persist.img` to a second safe place (e.g., encrypted USB stick).

#### Lab 0.3 — Verify Safe Boot-Loop & Rescue Muscle Memory `[SAFE-RAM]`
- **Action:**
  1. Test entering bootloader: `HOST> adb reboot bootloader`
  2. Confirm: `FASTBOOT> fastboot devices` shows `6e8b3405 fastboot`.
  3. Test hardware key combo to enter fastboot manually: hold **Power + Volume Down** while powered off.
  4. Test hardware key combo to enter OrangeFox recovery: hold **Power + Volume Up**.
  5. Return to LineageOS: `FASTBOOT> fastboot reboot`.
- **Failure Mode:** What if your laptop doesn't see `fastboot` (permissions)? On Arch Linux check `udev` rules (`android-udev` package) or `lsusb`. Also test a second USB cable if `fastboot` ever drops during transfers.

#### Lab 0.4 — Baseline Device Snapshot & `ramoops` Check `[SAFE-RAM]`
- **Action:**
  ```bash
  ANDROID> uname -a
  ANDROID> cat /proc/version
  ANDROID> cat /proc/meminfo | head -n 15
  ANDROID> su -c "ls -la /sys/fs/pstore"
  ANDROID> su -c "head -n 1 /sys/module/ramoops/parameters/*"
  ANDROID> su -c "cat /sys/class/drm/card0-DSI-1/modes"
  ANDROID> su -c "ls -la /sys/class/udc"
  ```
- **What to notice:**
  - `mem_address = 2952790016` = `0xB0000000`, `mem_size = 4 MiB`, `console_size = 2 MiB`, `pmsg_size = 2 MiB`, `dump_oops = 1`.
  - Notice `adb shell` also stays awake while plugged in (`stay_on_while_plugged_in = 15`).

### 0.4 Mastery Checkpoints
- [ ] You have verified SHA-256 backups of `boot`, `dtbo`, `vbmeta`, `recovery`, `modemst1`, `modemst2`, `persist` at exact byte sizes.
- [ ] You can enter fastboot and return to LineageOS both via `adb` and via hardware buttons.
- [ ] You know why `fastboot boot` is safe and why `fastboot flash` is deferred until Phase 10+.
- [ ] You have initialized `git` inside `~/sweet-os` (excluding `backups/` via `.gitignore`).

---

## Phase 1 — Freestanding C, ELF Internals & Raw ARM64 Syscalls

- **Difficulty:** `[BEGINNER -> INTERMEDIATE]`
- **Estimated Time:** 3–5 sessions (6–10 hours)
- **Goal:** Peel away `libc` completely. Understand what actually executes when the Linux kernel jumps into your program's entry point, how ARM64 registers carry syscall arguments across the EL0 -> EL1 boundary, how ELF binaries are laid out in memory, and how to build static zero-dependency `aarch64` binaries using `clang` + `lld`.

### 1.1 Core Theory

#### 1. What `libc` Normally Hides From You
When you write `int main(void) { printf("hi\n"); return 0; }` on desktop Linux:
1. The kernel does **NOT** call `main()`. It maps the ELF segments, sets up the initial user stack (`argc`, `argv[]`, `envp[]`, `auxv[]`), and jumps to the ELF `e_entry` symbol — normally **`_start`** (supplied by `crt1.o`).
2. `_start` aligns the stack, calls `__libc_start_main`, sets up TLS (Thread-Local Storage via `tpidr_el0`), initializes stdio buffers, runs `.init_array` constructors, and *only then* calls `main()`.
3. When `main()` returns `42`, `_start` passes `42` to the `exit_group` syscall (`__NR_exit_group = 94`).
4. When you call `write()`, `libc` puts arguments in registers and executes a single CPU instruction: **`svc #0`** (Supervisor Call), trapping from **EL0** (unprivileged user mode) into **EL1** (kernel mode).

#### 2. The ARM64 Calling & Syscall Convention (`AAPCS64` vs Linux ABI)

| Purpose | Regular C Function Call | Linux ARM64 Syscall (`svc #0`) |
|---|---|---|
| Syscall number | N/A | **`x8`** |
| Arg 1 | `x0` | `x0` |
| Arg 2 | `x1` | `x1` |
| Arg 3 | `x2` | `x2` |
| Arg 4 | `x3` | `x3` |
| Arg 5 | `x4` | `x4` |
| Arg 6 | `x5` | `x5` |
| Return value | `x0` (and `x1` for 128-bit) | `x0` (negative `-errno` on failure, `-1`..-`4095`!) |
| Clobbered? | Caller-saved `x0..x18` | Only `x0` modified on return (kernel preserves `x1..x30`, `sp`) |
| Link register | `x30` (`lr`) | Saved in `ELR_EL1` by CPU hardware |
| Stack alignment | **16-byte aligned at all times!** | Hardware requirement when using `sp` |

> **Subtle C trap:** On Linux, raw syscalls do **NOT** set `errno`! `libc` checks `if ((unsigned long)ret >= -4095UL) { errno = -ret; return -1; }`. In freestanding C, you inspect `ret < 0` directly (e.g., `-2` is `-ENOENT`, `-13` is `-EACCES`, `-22` is `-EINVAL`).

#### 3. C Pitfalls That Bite OS/Kernel Programmers
- **Strict aliasing & type punning:** Never cast arbitrary `uint8_t *` to `struct header *` if alignment or aliasing matters — use `memcpy()` (the compiler lowers it to a single `ldr`/`str`) or `__attribute__((packed))` carefully.
- **`volatile` is NOT atomic and NOT a memory barrier!** `volatile` only stops the compiler from optimizing out or caching a memory access (used for MMIO registers). It does *not* stop the ARM64 CPU from reordering reads/writes across cores!
- **Signed integer overflow is Undefined Behavior** — use `uint64_t` / `uintptr_t` for address arithmetic.
- **`int` vs `long` vs `size_t`:** On ARM64 Linux (LP64), `int` is 32-bit, `long` and pointers and `size_t` are **64-bit**, `char` is **unsigned** by default on ARM64! (Classic bug: `char c = read_byte(); if (c == -1)` is *always false* on ARM64!)
- **Structure padding:** Compilers align fields to their natural size. Always inspect offsets with `_Static_assert(offsetof(...) == ...)` when matching hardware, protocol, or kernel structs.
- **Stack size:** In custom kernels or early PID 1/threads, stacks can be tiny (8–16 KiB in kernel space!). Avoid giant local arrays like `char buf[65536];` on the stack — use `static` buffers or `mmap()`.

#### 4. The Kernel's View of an ELF64 Binary
- **ELF Header (`Elf64_Ehdr`, 64 bytes):** Magic `\x7fELF`, class `ELF64`, endianness `LSB`, machine `EM_AARCH64 (183)`, type `ET_EXEC` or `ET_DYN`, entry virtual address `e_entry`, offset to Program Headers `e_phoff`.
- **Program Headers (`PT_LOAD`, `PT_INTERP`, `PT_NOTE`, `PT_GNU_STACK`):** These are what the kernel's `fs/binfmt_elf.c` actually reads! Sections (`.text`, `.rodata`, `.data`, `.bss`, `.symtab`) are for linkers and debuggers — **the kernel doesn't even need section headers to run a static ELF!**
- **Virtual Memory Layout:**
  - `.text` (RX — readable, executable)
  - `.rodata` (R — readable only)
  - `.data` (RW — initialized globals)
  - `.bss` (RW — zero-initialized globals; takes **0 bytes on disk** because `p_memsz > p_filesz`!)

### 1.2 Reference Code: Complete Freestanding ARM64 "Hello" (`hello_raw.c`)

Save to `~/sweet-os/labs/phase01/hello_raw.c`:

```c
/* Minimal freestanding ARM64 Linux program — zero libc, zero crt1.o! */
typedef long i64;
typedef unsigned long u64;

#define SYS_write       64
#define SYS_exit_group  94

static inline i64 sys1(i64 nr, i64 a0) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    __asm__ volatile("svc #0"
                     : "+r"(x0)
                     : "r"(x8)
                     : "memory", "cc");
    return x0;
}

static inline i64 sys3(i64 nr, i64 a0, i64 a1, i64 a2) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    register i64 x2 __asm__("x2") = a2;
    __asm__ volatile("svc #0"
                     : "+r"(x0)
                     : "r"(x8), "r"(x1), "r"(x2)
                     : "memory", "cc");
    return x0;
}

static u64 cstr_len(const char *s) {
    u64 n = 0;
    while (s[n]) n++;
    return n;
}

void _start(void) {
    const char msg[] = "Hello from bare EL0 on Snapdragon 732G!\n";
    sys3(SYS_write, 1, (i64)msg, (i64)cstr_len(msg));
    sys1(SYS_exit_group, 42);
    __builtin_unreachable();
}
```

Compile directly on your Arch laptop using `clang` + `lld` (zero extra toolchain needed!):

```bash
HOST> clang -target aarch64-linux-elf \
      -nostdlib -ffreestanding -fno-stack-protector \
      -fno-pie -no-pie -static -O2 -Wall -Wextra \
      -fuse-ld=lld -Wl,-e,_start \
      ~/sweet-os/labs/phase01/hello_raw.c \
      -o ~/sweet-os/labs/phase01/hello_raw
```

> **Note:** Check `-target aarch64-linux-gnu` vs `-target aarch64-linux-elf` and add `-fno-builtin` if Clang ever turns a copy loop into a call to `memcpy` (or write your own tiny `memcpy`/`memset`/`memcmp` right in your helper header — essential in freestanding C!). Also note `lld` defaults to aligning segments properly; if you omit `-no-pie`, relocations may need handling.

### 1.B Beyond Your Phone — Universal ABI & Linking Topics
- **Syscall ABI Comparison Across ISAs:**

| ISA | Trap Instruction | Syscall Nr Reg | Arg Regs | Return Reg | Legacy `open`/`fork`? |
|---|---|---|---|---|---|
| **x86-64** | `syscall` | `rax` | `rdi, rsi, rdx, r10, r8, r9` | `rax` | Yes (plus `*at` / `clone`) |
| **ARM64** | `svc #0` | `x8` | `x0..x5` | `x0` | **No** (generic `*at` / `clone` only!) |
| **RISC-V (RV64)** | `ecall` | `a7` | `a0..a5` | `a0` | **No** (generic `*at` / `clone` only!) |

- **Endianness & Data Models:** Little-endian (`x86-64`, modern `ARM64`) vs big-endian (network byte order, older MIPS/PowerPC); **LP64** (Linux 64-bit: `long` = 64b) vs **LLP64** (Windows 64-bit: `long` = 32b!).
- **Static vs Dynamic Linking:** How `PT_INTERP` invokes `ld-linux-*.so`, **GOT** (Global Offset Table), **PLT** (Procedure Linkage Table — lazy symbol binding!), `RPATH`/`RUNPATH`, `LD_PRELOAD`, and **ASLR/PIE** (`ET_DYN` vs `ET_EXEC`).
- **Compare on Arch Laptop:** Run `readelf -l /bin/ls` on x86-64 next to your static ARM64 `hello_raw` to see `PT_INTERP`, `.got.plt`, and dynamic symbols!

### 1.3 Hands-On Labs

#### Lab 1.1 — Run Your Zero-Libc Binary on Real Silicon `[SAFE-RAM]`
- **Hypothesis:** A ~2–4 KiB static ELF with zero shared libraries runs cleanly on Android 16 without Bionic libc.
- **Action:**
  ```bash
  HOST> ls -lh hello_raw
  HOST> file hello_raw
  HOST> adb push hello_raw /data/local/tmp/hello_raw
  HOST> adb shell 'chmod +x /data/local/tmp/hello_raw; /data/local/tmp/hello_raw; echo "exit=$?"'
  ```
- **Observe:** Output prints AND `exit=42`. Check `llvm-readelf -h -l -S hello_raw` and `llvm-objdump -d hello_raw`.
- **Failure Mode A:** Remove the `sys1(SYS_exit_group, 42)` call and let `_start` return! What signal kills it? (`SIGSEGV`, exit `139` — because `x30` is `0` when the kernel starts `_start`, so `ret` jumps to address `0x0`!)
- **Failure Mode B:** Run with `SYS_write` changed to `9999`. What does `x0` return? (`-38` = `-ENOSYS`!)
- **Verify:** Push a 5-line C check printing `x0` as signed decimal when calling syscall `9999`.

#### Lab 1.2 — Inspect the Initial Kernel-Provided Stack (`argc`, `argv`, `envp`, `auxv`) `[SAFE-RAM]`
- **Goal:** See with your own eyes how Linux passes arguments to a process before `main()` even exists!
- **Theory:** On entry to `_start`, `sp` points to:
  ```
  [sp + 0x00]  argc (u64)
  [sp + 0x08]  argv[0] (char*)
  ...
  [sp + 8*argc] NULL
  envp[0], envp[1], ..., NULL
  auxv[0] (type, val), auxv[1], ..., (AT_NULL=0, 0)
  ```
  Note: Write a tiny `.text` asm stub `_start: mov x0, sp; b c_entry` so the C compiler prologue doesn't move `sp` before reading it!
- **Action:** Print `argc`, every `argv[i]`, every `envp[i]`, and decode `auxv` entries: `AT_PAGESZ (6)` (`4096`), `AT_HWCAP (16)`, `AT_RANDOM (25)`, `AT_SYSINFO_EHDR (33)` (the vDSO!), `AT_EXECFN (31)`.
- **Stretch Challenge:** Decode `AT_HWCAP` bits against ARM64 CPU features (`aes`, `pmull`, `sha1`, `sha2`, `crc32`, `atomics`, `fp`, `asimd`, `cpuid`) and compare against `/proc/cpuinfo` `Features`.

#### Lab 1.3 — Write Your Own Tiny `minilib.h` (Zero Dependencies) `[SAFE-RAM]`
- Implement cleanly in `~/sweet-os/labs/phase01/minilib.h` (you will reuse this header in **Phases 2, 3, 4, 5, 6, 8, 9, and 13**!):
  - `syscall0` .. `syscall6` inline helpers (exact ARM64 `svc #0` ABI)
  - `m_strlen`, `m_strcmp`, `m_strncmp`, `m_memcpy`, `m_memset`, `m_memmove`, `m_memcmp`
  - `m_utoa`, `m_itoa`, `m_hex` (integer -> ASCII in base 10 / 16)
  - `m_printf` (minimal formatter supporting `%s`, `%d`, `%u`, `%ld`, `%lu`, `%lx`, `%p`, `%c`, `%%`) writing to any fd
  - `m_atou64` / `m_parse_hex`
  - Wrappers for `openat`, `close`, `read`, `write`, `lseek`, `fstat`, `getdents64`, `mmap`, `munmap`, `mkdirat`, `mknodat`, `mount`, `umount2`, `symlinkat`, `unlinkat`, `clone`, `execve`, `wait4`, `kill`, `nanosleep`, `ioctl`, `reboot`
- **Notice:** Write `m_memcpy` cleanly so Clang's auto-idiom recognizer doesn't recurse (`-fno-builtin` + `volatile` loop or `__attribute__((no_builtin("memcpy")))` if needed!).
- **Test:** Build a tiny `my_ls` and `my_cat` using only `minilib.h` (`openat`, `getdents64`, `read`, `write`) and compare against `toybox ls` / `toybox cat` on the phone.

#### Lab 1.4 — Write a Custom Linker Script & Inspect ELF Memory Mapping `[SAFE-RAM]`
- Write a minimal `link.ld` placing `.text` at `0x400000`, `.rodata` on its own `4096`-byte page, `.data` on its own page, and `.bss` with exported symbols `__bss_start` and `__bss_end`.
- Print the runtime addresses of a function, a `const char[]`, a global `int g = 7`, a global `int z = 0`, and a local stack variable.
- Compare those addresses with `cat /proc/self/maps`!
- **Failure Mode:** Put a global variable into `.rodata` (`const int ro = 1;`) and cast away `const` to write `* (int *)&ro = 2;`. Observe `SIGSEGV` caused by MMU page-table RX/R permissions — **hardware enforcement**, not C compiler warnings!

#### Lab 1.5 — Measure `char` Signedness & Struct Packing Traps on ARM64 `[SAFE-RAM]`
- Compile a tiny test comparing `sizeof(int)`, `sizeof(long)`, `sizeof(void*)`, `(int)(char)-1`, and `offsetof` on a padded vs `__attribute__((packed))` struct.
- Test an unaligned 64-bit load vs `memcpy`. Check whether EL0 allows unaligned accesses on Kryo 470 (`SCTLR_EL1.A`).

#### Lab 1.6 — Parse ELF64 Headers in C (`mini_readelf`) `[SAFE-RAM]`
- Read `/data/local/tmp/hello_raw` into memory via `openat` + `mmap`, validate `\x7fELF`, print `e_type`, `e_machine`, `e_entry`, and every `PT_LOAD` segment (`p_offset`, `p_vaddr`, `p_filesz`, `p_memsz`, `p_flags`).
- Compare your C output byte-for-byte with `llvm-readelf -h -l hello_raw`.
- **Bonus Kernel Reading:** Browse `fs/binfmt_elf.c` (`load_elf_binary`) in Linux `4.14` online to see how the real kernel does the exact same parsing!

#### Lab 1.7 — Python ELF Automation (`elf_summary.py`) `[SAFE-RAM]`
- Write a ~25-line Python script using `struct.unpack_from` + `pathlib` (no `llvm-readelf` shellout!) scanning every compiled ARM64 binary in `school/phase-01-freestanding-c-syscalls/` and printing a clean table of `file`, `total_bytes`, `e_type`, `e_machine`, `e_entry`, `total_filesz`, `total_memsz`, and `bss_bytes` (`memsz - filesz`).
- *(Note: The embedded C qualifiers, tricky declarations, bitwise toolkit, and zero-`libc` whiteboard drills originally listed here were promoted into their own focused chapter: **Phase 1B** right below!)*

### 1.4 Mastery Checkpoints
- [ ] You can explain why `_start` exists and what happens if `_start` returns.
- [ ] You can write any ARM64 Linux syscall from scratch using `svc #0` without looking up x86 numbers.
- [ ] You have a reusable, warning-free `minilib.h` tested on real `sweetin` hardware.
- [ ] You can read `llvm-objdump -d` and `llvm-readelf -h -l` output comfortably.
- [ ] You understand why `volatile` does not synchronize threads and why `char` is unsigned on ARM64.

---

## Phase 1B — Embedded C & Bitwise Gauntlet (Systems & Driver Interview Prep)

- **Difficulty:** `[INTERMEDIATE]` *(high-signal systems/BSP C — zero fluff!)*
- **Estimated Time:** 1–2 sessions (2–3 hours)
- **Folder:** `school/phase-01b-embedded-c-gauntlet/`
- **Goal:** Lock in every sharp C qualifier, linkage rule, declaration pattern, function-pointer dispatch table, bitwise mask idiom, and zero-`libc` whiteboard routine tested verbatim in Qualcomm/Linux BSP interviews — **with real compiler/disassembly proof** on every concept, producing a reusable `bitops.h` header you'll carry into Phases 2–14!
- **Flashcard Companion:** Pair each lab with matching cards in `anki/c_tricky_cards.tsv` (`197` cards).

### 1B.1 Core Theory (The Mental Models That Kill C Bugs)

#### 1. Qualifiers, Storage Duration & Linkage
| Keyword / Location | Visibility (Linkage) | Lifetime (Storage) | Section in ELF | Real Kernel / Driver Use |
|---|---|---|---|---|
| `const int *p` | normal | normal | depends on var | Read-only buffer/string args (`m_puts_fd`) |
| `int *const p` | normal | normal | depends on var | Fixed MMIO register address (`a600000.dwc3`) |
| `const int *const p` | normal | normal | depends on var | Fixed read-only chip-ID / status register |
| `static` (file scope) | **internal** (this `.c` file only!) | entire program | `.text`/`.data`/`.bss` | Private driver helpers (stops symbol collisions!) |
| `static` (inside fn) | block only | **entire program** (NOT stack!) | `.data` or `.bss` | Persistent counter/state without global pollution |
| `extern` | **external** (defined in another `.o`!) | entire program | undefined (`U`) until link | Sharing globals/APIs across C translation units |
| `volatile` | normal | normal | normal | Forces compiler to emit **real load/store every time** |

> **Golden Warning (`volatile` != Thread Safety!):** `volatile` stops the **compiler** from caching a variable in a register or deleting a repeated read/write (essential for MMIO hardware registers that change outside the CPU's control). It does **NOT** make read-modify-write (`(*reg)++`) atomic, and it does **NOT** stop the **ARM64 CPU** from reordering memory operations across cores! Real multicore sync uses `ldar`/`stlr`, `dmb ish`, and C11 atomics (built & broken live in **Phase 6**!).

#### 2. Reading Any C Declaration Without Panic (Right-to-Left + Precedence!)
- `()` and `[]` bind **tighter** than `*`!
- **`int *p[4]`:** `p` binds to `[4]` first -> *"array of 4 pointers to `int`"* (`sizeof(p) = 32` B on 64-bit, `p + 1` adds `8` B).
- **`int (*p)[4]`:** parentheses force `*` first -> *"pointer to an array of 4 `int`s"* (`sizeof(p) = 8` B on 64-bit, `p + 1` adds **`16` B**!).
- **Function pointer (Linux `file_operations` pattern!):** `int (*read)(void *buf, usize len);` -> pointer to a function taking `(void *, usize)` and returning `int`. In Phase 11, *every* Linux char driver registers a `struct file_operations` full of these!

#### 3. Bit Manipulation & Register-Mask Discipline
- **Why C bitfields (`struct { unsigned a:3; unsigned b:5; };`) are banned for wire/MMIO structs:** The C standard leaves bit ordering (MSB-first vs LSB-first), cross-byte packing, padding, and read-access width **implementation-defined**! Always use fixed-width integers (`u32`/`u64`) + explicit **shifts and masks**!
- **64-bit mask width trap (verified live on Clang!):** Never write `addr &= ~(4096u - 1u);` on a 64-bit address — `4096u - 1u` is **32-bit `unsigned int`** (`0x00000FFF`), so `~` yields **`0xFFFFF000`** (zero-extended to `0x00000000FFFFF000`!), **silently wiping the top 32 bits!** Always use `~(4096ULL - 1ULL)` or `~((u64)align - 1ULL)`.
- **Endianness swap:** Byte-swapping turns big-endian network/DTB headers (remember **Phase 2 DTB is big-endian `0xd00dfeed`!**) into little-endian host integers.

### 1B.B Beyond Your Phone — Universal C & ABI Rules
- **Translation units, linkage & symbol visibility:** How `.c -> .o -> ELF` works identically across GCC/Clang/MSVC on x86-64, ARM64, and RISC-V (`llvm-nm` / `nm` symbol letters: `T`/`t`, `D`/`d`, `B`/`b`, `U`, `R`/`r`!).
- **Strict aliasing & Undefined Behavior:** Why casting arbitrary byte buffers to typed struct pointers can break under `-O2` (use `memcpy()` — Clang lowers it to one `ldr`/`str`!).
- **Integer promotion & signed-overflow UB:** Why `u8` arithmetic promotes to signed `int` (and why `i32` overflow lets optimizers delete safety checks, unlike wraparound `u32`!).
- **`restrict` & compiler barriers:** Previewing `restrict` (no aliasing promise for auto-vectorization) and `__asm__ volatile("" ::: "memory")` (compiler-only barrier, distinct from CPU `dmb`).

### 1B.3 Hands-On Labs

#### Lab 1B.1 — Qualifiers & Linkage Under `llvm-nm` & `llvm-objdump` `[SAFE-RAM]`
- **Part A (`const_test.c`):** Verify all 3 `const` pointer combinations with `clang -fsyntax-only` AND verify that modifying a non-`const` stack variable `a = 9;` directly still compiles (compile-time guardrail vs Lab 1.4's hardware `.rodata` MMU `SIGSEGV`!).
- **Part B (`link_a.c` + `link_b.c`):** Write a 2-file test comparing global vs `static` file-scope functions/variables, `extern`, and a function-local `static int hits = 0;` counter. Compile to `.o` files, inspect with `llvm-nm` (`T` vs `t`, `D` vs `d`, `U`), and prove the function-local `static` lives in `.data`/`.bss` (NOT on the stack — print its address next to a local stack variable!).
- **Part C (`volatile_test.c`):** Write `void wait_flag(int *p) { while (*p == 0) {} }` vs `volatile int *p`. Compile with `-O2` and compare **`llvm-objdump -d`**! Watch Clang turn the non-`volatile` version into a single load + forever spin (ignoring future RAM updates!) while `volatile` re-loads every loop iteration.

#### Lab 1B.2 — Tricky Declarations & Function-Pointer Dispatch Table `[SAFE-RAM]`
- Test `int (*p)[4]` vs `int *p[4]` live: print `sizeof(p)`, `sizeof(*p)`, and `(usize)(p + 1) - (usize)p` on 64-bit Linux!
- Practice reading 3 real kernel-style declarations right-to-left (`void (*signal(int, void (*)(int)))(int)` included!).
- Build a tiny **driver-style `struct sweet_ops` dispatch table** (`read`, `write`, `ioctl` function pointers) with 2 backends (`null_ops` and `echo_ops`) — exact pattern of Linux's `struct file_operations` in Phase 11!

#### Lab 1B.3 — Reusable Bitwise & Register-Mask Toolkit (`bitops.h`) `[SAFE-RAM]`
- Build `/home/pk/sweet-flash/school/phase-01b-embedded-c-gauntlet/bitops.h` (reused in **Phases 2, 4, 5, 11**!):
  - `BIT(k)`, `SET_BIT(x, k)`, `CLR_BIT(x, k)`, `TOG_BIT(x, k)`, `TEST_BIT(x, k)`
  - `FIELD_GET(val, shift, width)` and `FIELD_SET(val, shift, width, newval)` (clear-then-OR!)
  - `IS_POW2(x)` (`(x) && !((x) & ((x) - 1))`)
  - `ALIGN_DOWN(x, a)` and `ALIGN_UP(x, a)` — **break it on purpose first** with `~(4096u - 1u)` on `0x123456789abcULL`, watch the upper 32 bits vanish, then fix with `ULL`!
  - `bswap32` / `bswap64` (tested on `0xdeadbeef` / `0x123456789abcdef0ULL` and compare against Clang's `__builtin_bswap32`!).
- Print `sizeof` and bit placement of a C bitfield struct vs explicit shifts/masks and document why MMIO/wire protocols forbid bitfields.

#### Lab 1B.4 — Zero-`libc` Whiteboard Trio + `container_of` (`whiteboard.c`) `[SAFE-RAM]`
- **Safe `m_memmove_wb`:** Break a naive forward copy first when `dst > src` on `"ABCDEFGH"` (watch it smear `"AAA..."`!), then fix it by copying backward when `dst > src`.
- **Runtime endianness detector:** `u32 x = 1; *(u8 *)&x` (and compare against Lab 1.5's `0x8877665544332211` test!).
- **Pointer-only `p_strlen` & `p_strcmp`:** Zero `[]` indexing, casting to `const u8 *` inside `p_strcmp` (test with `0x7f` vs `0x80` to catch the signed-`char` bug on x86-64!).
- **Linux kernel legend — `container_of(ptr, type, member)`:** Write it from Lab 1.5's `OFFSETOF`, embed a `struct list_node` inside a `struct task`, recover the outer `struct task *` from a pointer to `.node`, and verify exact pointer equality!

### 1B.4 Mastery Checkpoints
- [ ] Can explain `const`, `static`, `extern`, `volatile` with exact `llvm-nm` / `llvm-objdump` proof (and why `volatile` != thread sync).
- [ ] Can read `int (*p)[4]`, `int *p[4]`, and function-pointer tables fluently without guessing.
- [ ] Have a tested `bitops.h` (including `ALIGN_DOWN` free of the `~(4096u - 1u)` truncation bug and `bswap32`/`64`).
- [ ] Wrote overlapping `memmove`, endianness probe, pointer-only `strlen`/`strcmp`, and `container_of` cleanly with zero `libc`.

---

## Phase 1.5 — ARM64 Assembly Crash Course (`x86-64` -> `AArch64` Bridge)

- **Difficulty:** `[BEGINNER -> INTERMEDIATE]` *(super fast if you already know some x86!)*
- **Estimated Time:** 1–2 sessions (2–4 hours)
- **Goal:** Turn your existing x86 assembly intuition into effortless **ARM64 reading & writing** — so `head.S`, `entry.S`, `llvm-objdump -d`, `ldar`/`stlr`, and kernel oops dumps feel like plain English for the rest of the course!

### 1.5.1 Why ARM64 Is Actually *Cleaner* Than x86
1. **Fixed 32-bit instructions:** Every instruction is **always 4 bytes** (x86 ranges from 1 to 15 bytes!).
2. **31 uniform registers (`x0`–`x30`) + zero register (`xzr`/`wzr`):** No weird special-purpose `cx` shift count or `dx:ax` multiply pairs! Reading `xzr` gives `0`; writing `xzr` discards the result.
3. **Strict Load/Store architecture:** You **cannot** do `add [x0], x1` like x86 `add [rax], rbx`! You always: **`ldr`** from memory into a register -> **compute** on registers -> **`str`** back to memory.
4. **64-bit `x0..x30` vs 32-bit `w0..w30`:** Writing to `w0` automatically **zeros** the top 32 bits of `x0` (just like `eax` zeros `rax` on x86-64!).
5. **No `push` / `pop` instructions!** Instead, ARM64 uses **`stp`** (store pair) and **`ldp`** (load pair) with **pre/post-index** stack updates:
   - `stp x29, x30, [sp, #-16]!` = `sp -= 16; store x29, x30` *(notice `!` means "update `sp`!" — two `push`es in one instruction!)*
   - `ldp x29, x30, [sp], #16`   = `load x29, x30; sp += 16` *(two `pop`s in one instruction!)*
   - **`sp` MUST always stay 16-byte aligned!**

### 1.5.2 The `x86-64` -> `ARM64` Rosetta Stone

| Operation | `x86-64` (Intel syntax) | `ARM64` (`AArch64`) | Notes |
|---|---|---|---|
| Move reg/imm | `mov rax, rbx` / `mov eax, 42` | `mov x0, x1` / `mov w0, #42` | `dst` is always **first** (like Intel!) |
| Zero a reg | `xor eax, eax` | `mov x0, xzr` | Hardware zero register! |
| Load / Store RAM | `mov rax, [rbx + 8]` | `ldr x0, [x1, #8]` / `str x0, [x1, #8]` | Also `ldrb`/`ldrh`/`ldp`/`stp` |
| PC-relative addr | `lea rax, [rip + msg]` | `adrp x0, msg` + `add x0, x0, :lo12:msg` | `adrp` loads 4K page, `add` adds offset! |
| Arithmetic | `add rax, rbx` | `add x0, x1, x2` | **3-operand!** `dst = src1 + src2` |
| Compare & branch | `cmp rax, rbx; je label` | `cmp x0, x1; b.eq label` | Also `cbz x0, lbl` / `cbnz` (skip `cmp`!) |
| Test bit & branch | `test eax, 1; jnz lbl` | `tbnz w0, #0, lbl` / `tbz` | Single-instruction bit test + jump! |
| Function call / ret | `call fn` / `ret` | `bl fn` / `ret` | `bl` saves PC+4 in **`x30`** (NOT on stack!) |
| Push / Pop pair | `push rbp; push ...` | `stp x29, x30, [sp, #-16]!` | Reverse with `ldp x29, x30, [sp], #16` |
| Syscall trap | `syscall` (`rax`) | `svc #0` (`x8`) | Args in `x0..x5`, return in `x0` |
| Breakpoint / Idle | `int3` / `hlt` | `brk #0` / `wfi` | Used by debuggers & idle loop! |
| Memory fence | `mfence` | `dmb ish` / `dsb ish` / `isb` | Essential on weakly ordered ARM64! |
| System regs (EL1) | `mov rax, cr3` / `rdmsr` | `mrs x0, ttbr0_el1` / `msr ...` | How kernels touch MMU, timers, `VBAR_EL1`! |
| Return from IRQ/trap | `iretq` | `eret` | Restores `PC = ELR_EL1`, `PSTATE = SPSR_EL1`! |

### 1.5.3 Reading Real ARM64 Prologues & Stack Frames (`x29`/`x30`)
Every normal non-leaf C function starts and ends like this (exact pattern you'll see in `llvm-objdump -d` AND kernel oops traces!):
```asm
foo:
    stp  x29, x30, [sp, #-16]!   // save caller's frame pointer & return address
    mov  x29, sp                 // new frame pointer points to saved pair!
    ...
    bl   bar                     // overwrites x30! (good thing we saved it!)
    ...
    ldp  x29, x30, [sp], #16     // restore both & shrink frame
    ret                          // jump to x30
```
**Why `x29` forms a linked list:** `[x29]` holds caller's `x29`, `[x29 + 8]` holds caller's `x30` (return PC)! That's literally how Linux prints **`Call trace:`** during a panic (`CONFIG_FRAME_POINTER=y`)!

### 1.5.4 Hands-On Labs (Inside `school/phase-01.5-arm64-asm/`)

#### Lab 1.5A — Pure ARM64 Assembly `hello_asm.S` (Zero C!) `[SAFE-RAM]`
- Write a complete `.S` file with `.section .rodata` (`msg: .ascii "..."`), `.text`, `.global _start`, using `adrp`/`add`, `mov`, `svc #0` (`64` write, `94` exit_group).
- Assemble & link directly with Clang (Clang accepts `.S` natively!):
  ```bash
  HOST> clang -target aarch64-linux-elf -nostdlib -static -fuse-ld=lld -Wl,-e,_start hello_asm.S -o hello_asm
  ```
- Push & run on `sweetin`! Check `ls -lh hello_asm` and `llvm-objdump -d hello_asm` — literally **every single byte is yours**!

#### Lab 1.5B — Loops, Recursion & The Classic `x30` Bug (`fib_asm.S`) `[SAFE-RAM]`
- Implement a loop summing `1..10` (`cmp` / `b.le` or `cbnz`) and exit with result `55` (check `echo $?`!).
- Implement a **recursive** function (e.g., `fact(5) = 120`) saving `x29`/`x30` (+ callee-saved `x19`) with `stp`/`ldp`.
- **Failure Mode:** Remove `stp x29, x30` / `ldp x29, x30` from `fact` — watch `bl fact` overwrite `x30` with the address *inside* `fact`, causing an **infinite return loop** (hang or stack overflow)! You'll never forget ARM64's link register again!

#### Lab 1.5C — Read Real Compiler Output (`-S`) & Kernel Entry Syntax `[SAFE-RAM]`
- Compile any C function (e.g. from `my_ls.c`) with `clang -target aarch64-linux-elf -S -O0` vs `-O2` and compare how Clang turns `if`, `for`, array indexing, and `struct` offsets into ARM64 instructions.
- Spot `.align 11` (`2^11 = 2048`-byte vector table alignment!), `mrs`/`msr`, `adrp`, `eret`, and `dmb`/`isb` in Linux's `arch/arm64/kernel/head.S` / `entry.S` (prepares you directly for Phases 2, 6, 11, and Appendix G.1!).

### 1.5.5 Mastery Checkpoints
- [ ] You can translate basic x86-64 snippets (`mov`, `lea`, `push`/`pop`, `call`/`ret`, `cmp`/`je`, `syscall`) to ARM64 from memory.
- [ ] You wrote, assembled, and ran a zero-C `.S` program (`hello_asm.S` + loop/recursion `fib_asm.S`) on `sweetin`.
- [ ] You broke `x30` on purpose and understand why leaf vs non-leaf functions differ.
- [ ] You can read `stp x29, x30, [sp, #-16]!`, `adrp`/`add`, `cbz`/`tbnz`, and `mrs`/`msr` fluently in `llvm-objdump -d`!

---

## Phase 2 — Boot Chain Forensics, `boot.img` v2, Device Trees & `ramoops`

- **Difficulty:** `[BEGINNER -> INTERMEDIATE]`
- **Estimated Time:** 2–3 sessions (4–8 hours)
- **Goal:** Understand every single nanosecond from pressing the Power button until Linux executes PID 1 (`/init`). Dissect the exact `boot.img` v2 header on `sweetin`, decompile Qualcomm's `dtb.img` and `dtbo.img` into readable hardware descriptions, and understand how `ramoops` captures logs across panics.

### 2.1 Core Theory

#### 1. The Snapdragon 732G (`SDMMAGPIE`) Boot Chain

```
  [Power Button Pressed]
           |
           v
  1. PBL  (Primary Boot Loader — burned into SoC Mask ROM, immutable)
           |-- Initializes minimal SRAM, clocks, checks boot mode (normal / EDL 9008)
           |-- Loads & RSA-verifies XBL from UFS LUN (/dev/block/sdb2)
           v
  2. XBL  (eXtensible Boot Loader — UEFI-based SEC/PEI stage)
           |-- Initializes LPDDR4X RAM (~6 GiB), PMIC voltages, UFS controller
           |-- Loads TZ (TrustZone EL3), AOP (Always-On Processor), Hyp (EL2)
           |-- Loads & verifies ABL (Android Boot Loader, /dev/block/sde36)
           v
  3. ABL  (Android Boot Loader — Little Kernel / UEFI DXE)
           |-- Checks Volume keys / misc BCB / bootloader unlock state ("orange")
           |-- Implements `fastboot` protocol over USB (a600000.dwc3)!
           |-- Reads `boot` partition (sde49) OR accepts image over USB (`fastboot boot`)
           |-- Parses ANDROID! header v2 -> loads Image.gz, ramdisk, dtb.img into RAM
           |-- Applies matching DTBO overlay (androidboot.dtbo_idx=0)
           |-- Patches `/chosen` bootargs (appends serialno, hwc=INDIA, panel, etc.)
           |-- Decompresses Image.gz (if compressed) and jumps to Kernel entry (`stext`)
           |   with: x0 = physical address of FDT (Device Tree Blob), MMU off, IRQs off
           v
  4. Linux Kernel (`arch/arm64/kernel/head.S` -> `start_kernel()`)
           |-- Sets up initial page tables (TTBR0/TTBR1), switches to EL1 virtual addrs
           |-- Parses FDT -> discovers CPUs, RAM ranges, GICv3, timers, UART, UFS, USB, DRM
           |-- Initializes scheduler, SLUB, VFS, IRQs, drivers (initcalls 0..7)
           |-- Unpacks gzipped CPIO initramfs into tmpfs rootfs
           |-- Runs `/init` as PID 1 (transitions to EL0!)
```

> **Aha moment:** Notice `fastboot boot my.img` works because **ABL simply receives your `boot.img` into DRAM over USB instead of reading `/dev/block/sde49`**, parses the exact same header, and jumps to your kernel + ramdisk! Nothing on UFS flash is modified!

#### 2. Android `boot.img` Header Version 2 (Verified Exact Layout on `sweetin`)

Your live `/dev/block/by-name/boot` uses **Header Version 2**, **page size = 4096 bytes**, **header size = 1660 bytes**:

```
  Page 0 (4096 bytes): Header v2 (1660 bytes used, zero-padded to 4096)
    0x000 (8B):  magic = "ANDROID!"
    0x008 (4B):  kernel_size      = 18,439,569 B  (matches Image.gz in dvstrg zip!)
    0x00C (4B):  kernel_addr      = 0x00008000    (offset from RAM base 0x80000000)
    0x010 (4B):  ramdisk_size     = 1,560,897 B
    0x014 (4B):  ramdisk_addr     = 0x01000000
    0x018 (4B):  second_size      = 0
    0x01C (4B):  second_addr      = 0x00f00000 (unused)
    0x020 (4B):  tags_addr        = 0x00000100
    0x024 (4B):  page_size        = 4096
    0x028 (4B):  header_version   = 2
    0x02C (4B):  os_version       = 0x200001ac    (packed Android ver + patch level)
    0x030 (16B): name             = ""
    0x040 (512B): cmdline         = "console=ttyMSM0,115200n8 earlycon=..."
    0x240 (32B): id               (SHA digest)
    0x260 (1024B): extra_cmdline
    0x660 (4B):  recovery_dtbo_size   = 0
    0x664 (8B):  recovery_dtbo_offset = 0
    0x66C (4B):  header_size      = 1660
    0x670 (4B):  dtb_size         = 346,902 B     (matches dtb.img in dvstrg zip!)
    0x674 (8B):  dtb_addr         = 0x01f00000

  Page 1 .. N:   kernel   (padded up to 4096-byte boundary)
  Next pages:    ramdisk  (gzipped CPIO newc, padded to 4096-byte boundary)
  Next pages:    second   (0 bytes here)
  Next pages:    recovery_dtbo (0 bytes here)
  Next pages:    dtb      (appended/standalone FDT blob, padded to 4096)
```

Notice how **clean** the kernel address math is on Qualcomm ARM64:
- DDR starts at physical `0x80000000` (check your `/proc/iomem`!).
- Kernel `kernel_addr = 0x8000` is relative to DDR base (`0x80000000 + 0x8000` or relocated per Image header `text_offset` and KASLR).

#### 3. Device Trees (`FDT` / `.dtb` / `.dtbo` / `.dts`)
- On x86 PCs, hardware is discovered dynamically via PCIe/ACPI.
- On ARM SoCs, most peripherals sit at **fixed memory-mapped addresses** on internal buses (`SoC` platform bus) with no self-description.
- The **Device Tree** is a binary tree passed to the kernel at boot describing:
  - CPU cores, topology, OPPs (voltage/frequency tables)
  - Memory banks & `reserved-memory` (TrustZone, modem, DSP, `ramoops`!)
  - Interrupt controller (`interrupt-controller`, GICv3), IRQ numbers
  - Clock controllers, regulators, pinmux (`pinctrl`), GPIOs
  - Every device node: `compatible = "qcom,..."`, `reg = <addr size>`, `interrupts = <...>`, `status = "okay"`
- **`dtb.img` + `dtbo.img`:** Base SoC tree (`sdmmagpie`) + board-specific overlay (`sweet` / `sweetin` panel, cameras, touch, haptics, battery).

#### 4. How `ramoops` (`pstore`) Works
- Normal DRAM loses contents only if power is cut long enough; across a **warm reset** (panic / `reboot`), DRAM retains its bytes!
- Your kernel reserves **`0xB0000000` .. `0xB03FFFFF` (4 MiB)** (`ramoops_memreserve=4M`).
- It splits that region into:
  - `console_size = 2 MiB` -> continuous mirror of every `printk()` (`dmesg`) line
  - `pmsg_size = 2 MiB` -> userspace messages written to `/dev/pmsg0`
- On the *next* boot, `pstore` detects the magic header inside `0xB0000000`, exposes the previous boot's console log as `/sys/fs/pstore/console-ramoops-0`!
- **Note:** `ramoops` is **not** preserved across a *full cold power-off* (holding power 10 seconds to hard-cut power drains/resets DRAM). A software panic (`CONFIG_PANIC_TIMEOUT=5`) does a **warm reset**, so logs survive!

### 2.B Beyond Your Phone — Universal Booting & Firmware Topics
- **Four Major Boot Flows Compared:**
  - **x86 PC (UEFI):** Reset vector -> SPI flash UEFI firmware -> GPT ESP (`/EFI/...`) -> `GRUB`/`systemd-boot` -> `bzImage` + `initramfs` -> **ACPI** tables.
  - **Android Phone (`sweetin`):** Mask ROM (`PBL`) -> `XBL` -> `TZ`/`AOP` -> `ABL` -> `boot.img` v2 -> `Image.gz` + `ramdisk` + **DTB/DTBO**.
  - **ARM SBC (Raspberry Pi / BeagleBone):** ROM -> `U-Boot` (or RPi GPU firmware) -> `extlinux.conf` / FIT image -> Kernel + **DTB**.
  - **RISC-V:** `ZSBL` -> **`OpenSBI`** (M-mode firmware, similar role to ARM EL3!) -> `U-Boot` -> Kernel + **DTB**.
- **ACPI vs Device Tree (DT):** Both describe hardware to the OS — DT is static data, while **ACPI** (used on PCs/servers & ARM servers!) also ships **AML bytecode** executed by the kernel for dynamic power/thermal/hotplug control!
- **Secure Boot & Measured Boot:** UEFI Secure Boot + **TPM 2.0** (PC) vs Qualcomm Root-of-Trust + **AVB** (phones) — same cryptographic chain-of-trust idea!

### 2.2 Hands-On Labs

#### Lab 2.1 — Write a Python `boot.img` v2 Inspector & Extractor (`inspect_bootimg.py`) `[SAFE-RAM]`
- Parse `~/sweet-os/backups/boot.img` using `struct.unpack_from`.
- Decode `os_version` bits:
  - Top 7 bits = major (`A`), next 7 = minor (`B`), next 7 = patch (`C`)
  - Bottom 11 bits = year (`Y + 2000`, 7 bits) + month (`M`, 4 bits)
- Extract `kernel`, `ramdisk.cpio.gz`, and `dtb.img` into `~/sweet-os/kernel-ref/`.
- **Verify:**
  ```bash
  HOST> python3 inspect_bootimg.py ~/sweet-os/backups/boot.img --extract ~/sweet-os/kernel-ref/
  HOST> file ~/sweet-os/kernel-ref/kernel ~/sweet-os/kernel-ref/ramdisk.cpio.gz ~/sweet-os/kernel-ref/dtb.img
  HOST> zcat ~/sweet-os/kernel-ref/kernel | head -c 64 | od -Ax -tx1
  ```
- **Aha moment:** Bytes `56..59` (`0x38..0x3B`) of the decompressed ARM64 `Image` are **`ARMd`** (`0x644d5241`)! That's the official ARM64 Linux kernel Image header magic defined in `Documentation/arm64/booting.txt`.

#### Lab 2.2 — Dissect Android's Real `ramdisk` `[SAFE-RAM]`
- Inspect what LineageOS 23.2 puts inside its own `initramfs`:
  ```bash
  HOST> mkdir -p ~/sweet-os/kernel-ref/android-ramdisk && cd ~/sweet-os/kernel-ref/android-ramdisk
  HOST> zcat ../ramdisk.cpio.gz | cpio -idmv 2>&1 | head -n 40
  HOST> ls -la
  ```
- Notice how shockingly simple Android's first-stage ramdisk is (just `init`, `fstab.*`, `first_stage_ramdisk`, `debug_ramdisk`, KernelSU bits if patched, etc.)! Compare its size (1.5 MiB) to your upcoming C `/init` (~10 KiB!).

#### Lab 2.3 — Decompile `dtb.img` and `dtbo.img` With `dtc` `[SAFE-RAM]`
- Extract `Image.gz`, `dtb.img`, `dtbo.img` from `/home/pk/sweet-flash/sweet-kernel-dvstrg-kns-v23.2-signed.zip`.
- Note: Qualcomm's `dtb.img` may contain **multiple concatenated FDT blobs** (magic `0xd00dfeed` in big-endian)! Write a 15-line Python splitter searching for `b'\xd0\x0d\xfe\xed'`, read each `totalsize` (next 4 big-endian bytes), and dump `dtb_0.dtb`, `dtb_1.dtb`, ...
- Decompile with `dtc`:
  ```bash
  HOST> dtc -I dtb -O dts -o ~/sweet-os/kernel-ref/sweet.dts ~/sweet-os/kernel-ref/dtb_0.dtb
  HOST> grep -n -A 15 "reserved-memory\|ramoops\|dwc3\|goodix\|aw8624\|ufshc@1d84000" ~/sweet-os/kernel-ref/sweet.dts | head -n 120
  ```
- Also inspect the live Device Tree right on the running phone:
  ```bash
  ANDROID> su -c "cat /proc/device-tree/model; echo; cat /proc/device-tree/chosen/bootargs; echo"
  ANDROID> su -c "ls /proc/device-tree/reserved-memory"
  ```
- **Failure Mode:** What happens if a `compatible` string in a DTS changes by 1 character? The Linux driver never probes (`of_match_table` misses) and the hardware silently disappears!

#### Lab 2.4 — Test `ramoops` Live Before Relying On It `[SAFE-RAM]`
- **Hypothesis:** Anything written to `/dev/pmsg0` or `/dev/kmsg` survives a warm `adb reboot` and shows up in `/sys/fs/pstore/`.
- **Action:**
  ```bash
  ANDROID> su -c 'echo "SWEET_RAMOOPS_TEST_12345" > /dev/kmsg'
  ANDROID> su -c 'echo "SWEET_PMSG_TEST_67890" > /dev/pmsg0'
  ANDROID> adb reboot
  # Wait for LineageOS to boot back up
  ANDROID> su -c 'ls -la /sys/fs/pstore'
  ANDROID> su -c 'grep -E "SWEET_RAMOOPS_TEST|SWEET_PMSG_TEST" /sys/fs/pstore/*'
  ```
- **Important lesson:** Check whether `ramoops` only preserves `console-ramoops-0` on *abnormal* reboot (panic/watchdog) vs clean `adb reboot`, and notice `pmsg-ramoops-0`! Verify *how* your exact device behaves so you aren't surprised in Phase 3!

#### Lab 2.5 — Decode the Live `Image` ARM64 Header & `kernel.cmdline` `[SAFE-RAM]`
- Parse the 64-byte ARM64 `Image` header (`code0`, `code1`, `text_offset`, `image_size`, `flags`, `magic="ARMd"`).
- Compare `running.cmdline` with `boot.img`'s cmdline to see **exactly what ABL injected** (`androidboot.serialno`, `androidboot.hwc=INDIA`, `androidboot.product.hardware.sku=std`, `msm_drm.dsi_display0=dsi_k6_38_0c_0a_fhd_dsc_video_display:`, `ramoops_memreserve=4M`, `rcu_nocbs=0-7`, `cgroup_disable=pressure`).

#### Lab 2.6 — TrustZone (`EL3`/`S-EL1`) Handoff & Boot-Time Profiling *(BSP Career Drill)* `[SAFE-RAM]`
- **ARM TrustZone mental model (Secure vs Normal World):**
  ```
    Normal World (NS=1)                     Secure World (NS=0)
    -------------------                     -------------------
    EL0: Android apps / SweetOS             S-EL0: Trusted Apps (Keymaster, Gatekeeper, DRM)
    EL1: Linux kernel                       S-EL1: QSEE / TrustZone OS
    EL2: Hypervisor (QHEE/Gunyah/pKVM)      (no S-EL2 in ARMv8.0–8.3)
                  \                             /
                   +---> EL3: Secure Monitor <--+   (entered via `smc #0`!)
  ```
  - Why Linux can't read Keymaster keys or touch secure RAM banks (notice the gaps in `/proc/iomem`!).
  - Compare Qualcomm's `PSCI` reboot/CPU-on calls (Linux asks EL3 via `smc #0` to power up `cpu1..cpu7` or reboot the SoC!).
- **Boot-time profiling (real BSP daily job!):**
  - Inspect `ANDROID> su -c "dmesg | head -n 40"` and search for slow `initcall` / `probe` gaps by timestamp `[    1.234567]`.
  - Once on your Phase 10 kernel, add **`initcall_debug`** to `boot.img` cmdline and write a quick Python script ranking the **top 10 slowest drivers** by milliseconds!

### 2.3 Mastery Checkpoints
- [ ] You can explain all 4 stages (`PBL -> XBL -> ABL -> Linux`) and what ABL passes in `x0`.
- [ ] You have extracted `kernel`, `ramdisk`, and `dtb` from your backup `boot.img` and verified their sizes match `sweet-kernel-dvstrg-kns-v23.2-signed.zip`.
- [ ] You can find the exact memory address and IRQ of `dwc3`, `ufshc`, `kgsl`, and `ramoops` inside the decompiled DTS.
- [ ] You know firsthand what `/sys/fs/pstore/` shows after a warm reboot on `sweetin`.

---

## Phase 3 — Building Your First Custom OS: Pure-C PID 1 & `initramfs`

- **Difficulty:** `[BEGINNER -> INTERMEDIATE]`
- **Estimated Time:** 3–4 sessions (6–10 hours)
- **Goal:** Replace **all of Android** (1.5+ GiB, thousands of services, Java, ART, Binder, SurfaceFlinger, Zygote, SELinux policy!) with **one single C binary** running as **PID 1** directly on Snapdragon 732G — booted safely in RAM via `fastboot boot`, verified via `ramoops`!

### 3.1 Core Theory

#### 1. What Makes PID 1 Special in Linux
1. **No parent:** PID 1 (`init`) is spawned directly by kernel thread `kernel_init()`.
2. **Unkillable by default signals:** Even `kill -9 1` is ignored unless PID 1 explicitly installs a signal handler for catchable signals (`SIGKILL`/`SIGSTOP` are *always* ignored for PID 1!).
3. **Adopts all orphans:** Whenever a parent process dies while its children still run, the kernel reparents them to PID 1. PID 1 **must** call `waitpid(-1, ..., WNOHANG)` periodically or on `SIGCHLD` so zombies don't exhaust PIDs.
4. **Exiting = Kernel Panic!** If PID 1 returns, calls `exit()`, or crashes with `SIGSEGV`, Linux immediately prints:
   `Kernel panic - not syncing: Attempted to kill init! exitcode=...`
   — and because `CONFIG_PANIC_TIMEOUT=5`, your phone dumps `dmesg` into `ramoops` and reboots to LineageOS in 5 seconds!
5. **No `devtmpfs` on `sweetin`!**
   - Remember our live `/proc/config.gz` check: **`CONFIG_DEVTMPFS` is NOT enabled** in the prebuilt kernel!
   - When the kernel starts your `/init`, `/dev` is basically empty (maybe `/dev/console` created early by `init/main.c`).
   - That means **YOUR PID 1 creates `/dev/*` nodes using `mknod()`!** How?
     - Mount `sysfs` on `/sys`.
     - Every kernel device with a major:minor number publishes `/sys/class/<cls>/<name>/dev` (or `/sys/devices/.../dev`) containing ASCII `"MAJOR:MINOR\n"` (e.g., `"1:3\n"` for `/dev/null`, `"1:11\n"` for `/dev/kmsg`, `"226:0\n"` for `/dev/dri/card0`, `"13:68\n"` for `/dev/input/event4`!).
     - Parse `MAJOR:MINOR` -> call `mknod(path, S_IFCHR | 0600, makedev(major, minor))` (or `S_IFBLK` for block devices)!
     - **You just wrote your own miniature `udevd` / `ueventd` in 80 lines of C!**

#### 2. Writing to Kernel Log (`/dev/kmsg`) From PID 1
- Since you have no monitor yet (Phase 8 turns on the OLED, Phase 4 brings up USB Ethernet!), your first `stdout` is **`/dev/kmsg`** (char device major `1`, minor `11`)!
- Every `write(kmsg_fd, "<6>SWEETOS: hello!\n", len)` enters the kernel `printk` ring buffer AND is mirrored directly into `ramoops` at `0xB0000000`!
- Log level prefixes: `<0>` EMERG, `<2>` CRIT, `<3>` ERR, `<4>` WARN, `<5>` NOTICE, `<6>` INFO, `<7>` DEBUG.

#### 3. CPIO `newc` Archive Format (Linux `initramfs`)
Linux's `init/initramfs.c` accepts an SVR4 portable format without CRC (`newc`, magic `"070701"`):
- Each entry is:
  - 110-byte ASCII header: `"070701"` + 13 fields of 8-hex-digit uppercase values (`ino`, `mode`, `uid`, `gid`, `nlink`, `mtime`, `filesize`, `devmajor`, `devminor`, `rdevmajor`, `rdevminor`, `namesize`, `check`)
  - Filename (NUL-terminated), padded to 4-byte alignment
  - File data, padded to 4-byte alignment
- Terminated by a sentinel entry named `"TRAILER!!!"` with `filesize = 0`, padded to 512-byte boundary.
- Compressed with `gzip -9` (`CONFIG_RD_GZIP=y`).
- You can use `cpio -o -H newc | gzip -9`, **and** in Lab 3.1 you'll write your own 60-line Python `mkcpio.py` so you know the exact bytes inside!

#### 4. Note on `selinux=0` and `boot.img` Cmdline
- When your custom `initramfs` boots the prebuilt LineageOS kernel, there is NO Android SELinux policy loaded (`/sys/fs/selinux` policy isn't loaded until Android's `init` loads it). Because Android's kernel only enters enforcing mode once policy is loaded (or if `enforcing=0`), your PID 1 runs unconfined (`kernel` / `init` domain) — just verify in your logs!
- Keep `ramoops_memreserve=4M` (ABL appends it automatically, and check `dmesg` for `pstore: Registered ramoops`).
- Pass `console=ttyMSM0,115200n8 panic=5` in `boot.img` cmdline.

### 3.2 Starter Code: Your Very First Operating System (`init_v1.c`)

Save to `~/sweet-os/labs/phase03/init_v1.c` (links against your Phase 1 `minilib.h`!):

```c
/* SWEETOS PID 1 v1 — Pure C, zero libc, zero Android! */
#include "../phase01/minilib.h"

#define S_IFCHR      0020000
#define S_IFBLK      0060000
#define S_IFDIR      0040000
#define O_RDWR       2
#define O_RDONLY     0
#define O_WRONLY     1
#define O_CLOEXEC    02000000
#define MS_NOSUID    2
#define MS_NODEV     4
#define MS_NOEXEC    8

#define LINUX_REBOOT_MAGIC1  0xfee1dead
#define LINUX_REBOOT_MAGIC2  672274793
#define LINUX_REBOOT_CMD_RESTART  0x01234567
#define LINUX_REBOOT_CMD_POWER_OFF 0x4321fedc

/* Linux ARM64 dev_t encoding (from include/linux/kdev_t.h / new_encode_dev) */
static inline u64 makedev_new(u64 maj, u64 min) {
    return ((min & 0xff) | ((maj & 0xfff) << 8) |
            ((min & ~0xffULL) << 12) | ((maj & ~0xfffULL) << 32));
}

struct timespec_k { i64 tv_sec; i64 tv_nsec; };

static int g_kmsg = -1;

static void klog(const char *msg) {
    if (g_kmsg >= 0) {
        syscall3(SYS_write, g_kmsg, (i64)msg, (i64)m_strlen(msg));
    }
}

static void klog_file(const char *tag, const char *path) {
    char buf[512];
    i64 fd = syscall4(SYS_openat, AT_FDCWD, (i64)path, O_RDONLY, 0);
    if (fd < 0) return;
    i64 n = syscall3(SYS_read, fd, (i64)buf, sizeof(buf) - 1);
    syscall1(SYS_close, fd);
    if (n > 0) {
        buf[n] = '\0';
        klog("<6>SWEETOS "); klog(tag); klog(": "); klog(buf); klog("\n");
    }
}

static void sleep_sec(i64 s) {
    struct timespec_k ts = { s, 0 };
    syscall2(SYS_nanosleep, (i64)&ts, 0);
}

static void do_reboot(void) {
    klog("<6>SWEETOS: syncing and rebooting cleanly...\n");
    syscall0(SYS_sync);
    sleep_sec(1);
    syscall4(SYS_reboot, LINUX_REBOOT_MAGIC1, LINUX_REBOOT_MAGIC2,
             LINUX_REBOOT_CMD_RESTART, 0);
    for (;;) sleep_sec(10);
}

void _start(void) {
    /* 1. Create essential mount points */
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/proc", 0755);
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/sys",  0755);
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/dev",  0755);
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/tmp",  0777);

    /* 2. Mount virtual filesystems */
    syscall5(SYS_mount, (i64)"proc",  (i64)"/proc", (i64)"proc",
             MS_NOSUID|MS_NODEV|MS_NOEXEC, 0);
    syscall5(SYS_mount, (i64)"sysfs", (i64)"/sys",  (i64)"sysfs",
             MS_NOSUID|MS_NODEV|MS_NOEXEC, 0);
    syscall5(SYS_mount, (i64)"tmpfs", (i64)"/tmp",  (i64)"tmpfs",
             MS_NOSUID|MS_NODEV, 0);

    /* 3. Manually create /dev/null (1:3) and /dev/kmsg (1:11) — no devtmpfs! */
    syscall4(SYS_mknodat, AT_FDCWD, (i64)"/dev/null", S_IFCHR | 0666, (i64)makedev_new(1, 3));
    syscall4(SYS_mknodat, AT_FDCWD, (i64)"/dev/kmsg", S_IFCHR | 0600, (i64)makedev_new(1, 11));
    syscall4(SYS_mknodat, AT_FDCWD, (i64)"/dev/zero", S_IFCHR | 0666, (i64)makedev_new(1, 5));

    g_kmsg = (int)syscall4(SYS_openat, AT_FDCWD, (i64)"/dev/kmsg", O_WRONLY | O_CLOEXEC, 0);

    klog("<0>============================================\n");
    klog("<0>SWEETOS v0.1 ALIVE AS PID 1 ON SNAPDRAGON!\n");
    klog("<0>============================================\n");

    /* 4. Set hostname & inspect the real system */
    syscall2(SYS_sethostname, (i64)"sweetos", 7);
    klog_file("VERSION", "/proc/version");
    klog_file("CMDLINE", "/proc/cmdline");
    klog_file("MEMINFO", "/proc/meminfo");
    klog_file("UPTIME",  "/proc/uptime");
    klog_file("UDC",     "/sys/class/udc/a600000.dwc3/uevent");

    /* 5. Stay alive briefly, then trigger a controlled reboot (or panic to verify ramoops!) */
    klog("<6>SWEETOS: sleeping 5s then rebooting back to LineageOS...\n");
    sleep_sec(5);
    do_reboot();
}
```

### 3.B Beyond Your Phone — Universal Init Systems & Early Userspace
- **`initrd` vs `initramfs`:** Legacy `initrd` was a fixed-size block device image (required a filesystem driver inside the kernel!); modern `initramfs` is a CPIO archive unpacked straight into `tmpfs`/`rootfs`.
- **Why `CONFIG_DEVTMPFS=n` Is Unusual Today:** On desktop/server Linux, `devtmpfs` auto-creates `/dev/*` before PID 1 even starts, and `udev` (`eudev`/`mdev`) handles permissions, symlinks (`/dev/disk/by-uuid/`), and module auto-loading via Netlink `uevent`. Doing `mknod()` manually in Phase 3 teaches you what they automate!
- **The PID 1 Ecosystem Compared:**
  - **`SysVinit`:** Sequential shell scripts in `/etc/rc.d/`, runlevels 0–6 (classic Unix).
  - **`OpenRC` / `runit` / `s6`:** Lightweight, modular service supervision (Alpine, Void, postmarketOS).
  - **`systemd`:** Parallel dependency-based init + socket activation + cgroups + `journald` + `udevd` (Arch, Debian, Fedora, Ubuntu).
  - **Android `init`:** Declarative `.rc` triggers + property service + SELinux transitions.
  - **macOS `launchd`:** Unified daemon/agent supervisor + Mach IPC socket activation.
- **Universal Job Control:** Sessions (`setsid`), process groups (`setpgid`), controlling TTYs (`TIOCSCTTY`), foreground vs background signals (`SIGHUP`, `SIGTTOU`, `SIGTTIN`, `SIGINT`).

### 3.3 Hands-On Labs

#### Lab 3.1 — Build `initramfs` (Both With `cpio` and Your Own `mkcpio.py`) `[SAFE-RAM]`
- Compile `init_v1.c` statically for ARM64 (`-target aarch64-linux-elf -nostdlib -ffreestanding -fno-stack-protector -fno-pie -no-pie -static -fuse-ld=lld -Wl,-e,_start`).
- Build `~/sweet-os/out/initramfs.cpio.gz` containing `/init` (mode `0755`), `/dev`, `/proc`, `/sys`, `/tmp`.
- Build `~/sweet-os/out/test-boot-v1.img` using `mkbootimg` with **exact `sweetin` header v2 parameters**:
  ```bash
  HOST> mkbootimg \
      --header_version 2 \
      --pagesize 4096 \
      --base 0x00000000 \
      --kernel_offset 0x00008000 \
      --ramdisk_offset 0x01000000 \
      --tags_offset 0x00000100 \
      --dtb_offset 0x01f00000 \
      --kernel ~/sweet-os/kernel-ref/Image.gz \
      --ramdisk ~/sweet-os/out/initramfs.cpio.gz \
      --dtb ~/sweet-os/kernel-ref/dtb.img \
      --cmdline "console=ttyMSM0,115200n8 earlycon=msm_geni_serial,0x880000 loop.max_part=7" \
      --output ~/sweet-os/out/test-boot-v1.img
  ```
- **Tip:** First verify your `test-boot-v1.img` header using your Phase 2 `inspect_bootimg.py`! Compare every field side-by-side against `~/sweet-os/backups/boot.img`!
- *(Note on `os_version`: if ABL cares about `--os_version` / `--os_patch_level`, pass matching values from your backup header!)*

#### Lab 3.2 — First Boot Into Your Own Operating System! `[SAFE-RAM]`
- **Hypothesis:** `fastboot boot test-boot-v1.img` runs `SWEETOS v0.1` as PID 1, logs to `ramoops`, and reboots cleanly back to LineageOS.
- **Action:**
  ```bash
  HOST> adb reboot bootloader
  FASTBOOT> fastboot boot ~/sweet-os/out/test-boot-v1.img
  # Wait ~20-40 seconds — phone boots SweetOS, logs, sleeps 5s, reboots to LineageOS!
  # Once LineageOS is back:
  ANDROID> su -c "grep SWEETOS /sys/fs/pstore/console-ramoops-0"
  ```
- **Troubleshooting if `console-ramoops-0` is empty after clean `reboot()`:** Change `do_reboot()` to simply return from `_start` (`SYS_exit_group` with `77`!) — which forces a `Kernel panic - not syncing: Attempted to kill init! exitcode=0x00004d00`, definitely triggers `ramoops` dump, and auto-reboots after `CONFIG_PANIC_TIMEOUT=5` seconds!
- **Celebrate!** You just booted your own C operating system on a 6-billion-transistor Snapdragon 732G smartphone!

#### Lab 3.3 — Write Your Own Tiny `uevent`/`mknod` Device Populator (`devscan.c`) `[SAFE-RAM]`
- Because `CONFIG_DEVTMPFS` is off, recursively walk `/sys/devices` and `/sys/class` using `openat` + `getdents64`!
- Whenever you see a file named `dev`, read `MAJOR:MINOR` (e.g., `226:0`), read `uevent` in the same directory for `DEVNAME=...` (e.g., `DEVNAME=dri/card0` or `DEVNAME=input/event4`), check if the path contains `/block/` (`S_IFBLK`) or not (`S_IFCHR`), `mkdir -p` parent dirs, and call `mknod()`.
- Log every created device node to `/dev/kmsg` (e.g., `mknod /dev/dri/card0 c 226:0`, `mknod /dev/input/event4 c 13:68`, `mknod /dev/block/sde49 b ...`).
- **Verify:** Count how many devices you found and inspect `/sys/fs/pstore/console-ramoops-0`.
- **Bonus Kernel Reading:** Compare your code to `drivers/base/devtmpfs.c` and Android's `system/core/init/devices.cpp`.

#### Lab 3.4 — Processes, `clone()`, `execve()`, Orphans, Zombies & `SIGCHLD` `[SAFE-RAM]`
- Spawn 3 child processes using ARM64 `clone(SIGCHLD, 0, 0, 0, 0)` (remember: no `fork` syscall on ARM64!).
- Child 1: sleeps 1s and exits with `11`.
- Child 2: spawns a grandchild, exits immediately -> **grandchild becomes orphan, gets reparented to PID 1 (`getppid() == 1`)!**
- Child 3: exits immediately while PID 1 intentionally delays calling `wait4` -> inspect `/proc/<pid>/stat` and observe state **`Z` (zombie)**!
- Install a real `SIGCHLD` handler using `rt_sigaction` (remember `SA_RESTORER` / `rt_sigreturn` trampoline on ARM64 — inspect whether `vdso` or your own 2-instruction `mov x8, #139; svc #0` restorer is needed!) and reap every child cleanly.
- **Failure Mode:** Intentionally dereference `NULL` in a child (not PID 1) — verify PID 1 survives and collects `WIFSIGNALED(status) && WTERMSIG(status) == 11`. Then test `NULL` in PID 1 — verify kernel panic + `ramoops` stack trace!

#### Lab 3.5 — Mini Boot-Time Hardware Probe (`sysinfo`) `[SAFE-RAM]`
- From PID 1, read and dump to `/dev/kmsg`:
  - `/proc/cpuinfo` (verify 6x `0x805` + 2x `0x804`)
  - `/proc/iomem` (physical RAM & MMIO map)
  - `/sys/class/power_supply/battery/capacity` & `voltage_now` & `temp`
  - `/sys/class/drm/card0-DSI-1/status` & `modes`
  - `/sys/class/udc/` entries
  - `/proc/self/maps` (your own PID 1 virtual address space!)

### 3.4 Mastery Checkpoints
- [ ] You booted your own freestanding C PID 1 on `sweetin` and saw its messages in `ramoops`.
- [ ] Your `/init` populates `/dev` completely from `/sys` without `devtmpfs`.
- [ ] You observed orphan reparenting, zombie state `Z`, and child crash recovery vs PID 1 panic.
- [ ] You can explain every field of your `mkbootimg` command and your CPIO `newc` archive.

---

## Phase 4 — USB-C Gadget Engineering (`configfs`, NCM Shell, FunctionFS, HID, Storage)

- **Difficulty:** `[INTERMEDIATE]`
- **Estimated Time:** 4–6 sessions (8–14 hours)
- **Goal:** Give your custom OS **a live interactive shell, file transfer, telemetry dashboard, and programmable USB personality** over the exact USB-C cable already plugged into your laptop — without needing Android or `adbd`!

### 4.1 Core Theory

#### 1. USB Host vs USB Device (Gadget) vs Dual-Role (`dwc3`)
- Your Arch laptop is the **USB Host** (controls bus enumeration, polling, power).
- Your phone's **`a600000.dwc3`** (Synopsys DesignWare USB 3.0 controller, MMIO `0x0a60c100-0x0a60ccff`) acts as a **USB Device (Gadget)**.
- During enumeration, the host reads the device's **Descriptors**:
  - Device Descriptor (`idVendor`, `idProduct`, `bcdUSB`, `bDeviceClass`)
  - Configuration Descriptor (power budget, number of interfaces)
  - Interface Descriptors (each "function": NCM Ethernet, HID keyboard, Mass Storage, FunctionFS, MIDI, UAC2, UVC)
  - Endpoint Descriptors (Bulk IN/OUT, Interrupt IN/OUT, Isochronous IN/OUT)
  - String Descriptors (`manufacturer`, `product`, `serialnumber`)

#### 2. Linux `configfs` USB Composite Gadget Framework
- Built directly into `sweetin`'s kernel: `CONFIG_USB_CONFIGFS=y`!
- Mounting `configfs` on `/sys/kernel/config` lets userspace **construct a completely custom USB device just by calling `mkdir()`, `write()`, and `symlink()`!**
- Full directory anatomy:
  ```
  /sys/kernel/config/usb_gadget/sweetos/
    ├── idVendor          ("0x1d6b" — Linux Foundation test VID)
    ├── idProduct         ("0x0104" — Multifunction Composite Gadget)
    ├── bcdDevice         ("0x0100")
    ├── bcdUSB            ("0x0200")
    ├── strings/0x409/
    │     ├── serialnumber ("SWEETOS-0001")
    │     ├── manufacturer ("SweetOS Lab")
    │     └── product      ("Sweetin Custom Kernel OS")
    ├── configs/c.1/
    │     ├── MaxPower     ("250")
    │     ├── strings/0x409/configuration ("NCM")
    │     └── ncm.usb0 -> ../../functions/ncm.usb0   (symlink!)
    ├── functions/ncm.usb0/
    │     ├── dev_addr     ("02:11:22:33:44:55")     (locally administered MAC)
    │     └── host_addr    ("02:11:22:33:44:56")
    └── UDC               ("a600000.dwc3")           <-- WRITING THIS ENUMERATES ON LAPTOP!
  ```
- **Why CDC-NCM (`CONFIG_USB_CONFIGFS_NCM=y`)?**
  - Unlike RNDIS (legacy Windows hack), **CDC-NCM** is standard USB-IF high-speed Ethernet-over-USB, natively supported by Arch Linux (`cdc_ncm` driver built into `linux-lts`), zero extra host drivers needed!
  - Note: `CONFIG_USB_CONFIGFS_ACM` (USB serial `/dev/ttyGS0`) is **OFF** in the prebuilt kernel, so **NCM is your golden path** until Phase 10 enables ACM!

#### 3. Bringing Up `usb0` From Pure C (Without `ip` or `ifconfig`!)
Once `echo a600000.dwc3 > UDC` succeeds, the kernel creates network interface **`usb0`**. In pure C, you configure it with classic `AF_INET` socket `ioctl()` calls (no `iproute2` required!):
- `SIOCSIFFLAGS` (`0x8914`): set `IFF_UP | IFF_RUNNING`
- `SIOCSIFADDR` (`0x8916`): assign `10.0.0.1`
- `SIOCSIFNETMASK` (`0x891C`): assign `255.255.255.0`
- Also bring up `lo` (`127.0.0.1`)!
- On your Arch laptop, the kernel immediately prints a new interface (e.g., `enp0s20f0u1` or `usb0`). Run:
  ```bash
  HOST> sudo ip addr add 10.0.0.2/24 dev <iface>
  HOST> sudo ip link set <iface> up
  HOST> ping 10.0.0.1
  ```

### 4.2 Starter Code: Pure-C CDC-NCM Gadget + `usb0` Bring-Up (`usb_ncm.c`)

```c
/* Minimal helper functions to enable USB CDC-NCM on a600000.dwc3 */
#define AF_INET          2
#define SOCK_DGRAM       2
#define IFF_UP           0x1
#define IFF_RUNNING      0x40
#define SIOCSIFFLAGS     0x8914
#define SIOCSIFADDR      0x8916
#define SIOCSIFNETMASK   0x891c

struct sockaddr_in_k {
    unsigned short sin_family;
    unsigned short sin_port;
    unsigned int   sin_addr;       /* network byte order! */
    unsigned char  sin_zero[8];
};

struct ifreq_k {
    char ifr_name[16];
    union {
        struct sockaddr_in_k addr;
        short flags;
        unsigned char pad[24];
    } ifr_u;
};

static inline unsigned int ip4_be(unsigned char a, unsigned char b,
                                  unsigned char c, unsigned char d) {
    /* Little-endian ARM64 -> network byte order (big-endian) */
    return (unsigned int)a | ((unsigned int)b << 8) |
           ((unsigned int)c << 16) | ((unsigned int)d << 24);
}

static int write_file(const char *path, const char *val) {
    i64 fd = syscall4(SYS_openat, AT_FDCWD, (i64)path, O_WRONLY, 0);
    if (fd < 0) return (int)fd;
    i64 r = syscall3(SYS_write, fd, (i64)val, (i64)m_strlen(val));
    syscall1(SYS_close, fd);
    return (int)r;
}

static void setup_usb_ncm(void) {
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/sys/kernel/config", 0755);
    syscall5(SYS_mount, (i64)"none", (i64)"/sys/kernel/config",
             (i64)"configfs", 0, 0);

    const char *g = "/sys/kernel/config/usb_gadget/sweetos";
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)g, 0755);
    write_file("/sys/kernel/config/usb_gadget/sweetos/idVendor",  "0x1d6b\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/idProduct", "0x0104\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/bcdDevice", "0x0100\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/bcdUSB",    "0x0200\n");

    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/sys/kernel/config/usb_gadget/sweetos/strings/0x409", 0755);
    write_file("/sys/kernel/config/usb_gadget/sweetos/strings/0x409/serialnumber", "SWEETOS-0001\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/strings/0x409/manufacturer", "SweetOS\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/strings/0x409/product",      "Sweetin Minimal OS\n");

    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/sys/kernel/config/usb_gadget/sweetos/functions/ncm.usb0", 0755);
    write_file("/sys/kernel/config/usb_gadget/sweetos/functions/ncm.usb0/dev_addr",  "02:11:22:33:44:55\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/functions/ncm.usb0/host_addr", "02:11:22:33:44:56\n");

    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/sys/kernel/config/usb_gadget/sweetos/configs/c.1", 0755);
    syscall3(SYS_mkdirat, AT_FDCWD, (i64)"/sys/kernel/config/usb_gadget/sweetos/configs/c.1/strings/0x409", 0755);
    write_file("/sys/kernel/config/usb_gadget/sweetos/configs/c.1/strings/0x409/configuration", "NCM\n");
    write_file("/sys/kernel/config/usb_gadget/sweetos/configs/c.1/MaxPower", "250\n");

    syscall3(SYS_symlinkat,
             (i64)"/sys/kernel/config/usb_gadget/sweetos/functions/ncm.usb0",
             AT_FDCWD,
             (i64)"/sys/kernel/config/usb_gadget/sweetos/configs/c.1/ncm.usb0");

    /* Bind to Snapdragon 732G DWC3 UDC — triggers laptop enumeration! */
    write_file("/sys/kernel/config/usb_gadget/sweetos/UDC", "a600000.dwc3\n");
}

static void net_if_config(const char *ifname, unsigned int ip, unsigned int mask) {
    int s = (int)syscall3(SYS_socket, AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return;

    struct ifreq_k ifr;
    m_memset(&ifr, 0, sizeof(ifr));
    m_memcpy(ifr.ifr_name, ifname, m_strlen(ifname));

    ifr.ifr_u.addr.sin_family = AF_INET;
    ifr.ifr_u.addr.sin_addr = ip;
    syscall3(SYS_ioctl, s, SIOCSIFADDR, (i64)&ifr);

    ifr.ifr_u.addr.sin_family = AF_INET;
    ifr.ifr_u.addr.sin_addr = mask;
    syscall3(SYS_ioctl, s, SIOCSIFNETMASK, (i64)&ifr);

    m_memset(&ifr.ifr_u, 0, sizeof(ifr.ifr_u));
    ifr.ifr_u.flags = IFF_UP | IFF_RUNNING;
    syscall3(SYS_ioctl, s, SIOCSIFFLAGS, (i64)&ifr);

    syscall1(SYS_close, s);
}
```

> **Note:** Wait briefly (~500 ms–1 s) or poll `/sys/class/net/usb0` after writing `UDC` before calling `net_if_config("usb0", ip4_be(10,0,0,1), ip4_be(255,255,255,0))`! Also check `usb0` MAC address rules — bit 1 of the first byte MUST be `1` (locally administered) and bit 0 MUST be `0` (unicast); `0x02` satisfies both!

### 4.B Beyond Your Phone — Universal Hardware Buses & Console I/O
- **Low-Level Peripheral Bus Taxonomy (Know Every One!):**
  - **`UART` / RS-232:** Asynchronous TX/RX serial (`115200 8N1`) — simplest hardware debug console on embedded boards & servers (IPMI SOL).
  - **`I2C`:** 2-wire (`SDA`/`SCL`) multi-device bus for sensors, PMICs, touch controllers, EEPROMs.
  - **`SPI`:** Fast 4-wire (`MOSI`/`MISO`/`SCLK`/`CS`) bus for flash chips, small displays, high-rate IMUs.
  - **`PCIe`:** High-speed packet-based lanes for GPUs, NVMe SSDs, NICs, Thunderbolt/USB4 (supports hotplug & self-enumeration!).
  - **`USB`:** Strictly **host-polled** tree topology (`Host -> Hub -> Device -> Configuration -> Interface -> Endpoint`). That's why *device* (gadget) mode needs `configfs`!
- **The Unix `TTY` / `PTY` Subsystem:** Why interactive shells need **pseudo-terminals (`ptmx`/`pts`)** and **line disciplines (`termios`, `ICANON`, `ECHO`, `ISIG` -> Ctrl+C turns into `SIGINT`!)**, unlike a raw TCP socket (`sweetsh`). Compare how `SSH` and `tmux` allocate PTY pairs!

### 4.3 Hands-On Labs

#### Lab 4.1 — Live USB CDC-NCM Ping Between Arch Laptop and SweetOS `[SAFE-RAM]`
- **Hypothesis:** Booting SweetOS with `setup_usb_ncm()` causes `lsusb` on Arch to show `1d6b:0104 SweetOS Sweetin Minimal OS` and `ping 10.0.0.1` replies with < 1 ms RTT.
- **Observe:** Run `dmesg -w` and `lsusb -v -d 1d6b:0104` on your Arch laptop! Read every descriptor your phone sent!
- **Failure Mode:** Write an invalid MAC address like `03:11:22:33:44:55` (multicast bit = 1) or misspell `a600000.dwc3`. Check `ramoops` to see the exact kernel errno returned by `write()`!
- **Verify:** Measure `ping -c 10 10.0.0.1` RTT and packet loss (should be 0%).

#### Lab 4.2 — Write Your Own Custom Remote Shell Server in Pure C (`sweetsh`) `[SAFE-RAM]`
- Bind a TCP socket on `0.0.0.0:1337` inside SweetOS (`socket`, `setsockopt(SO_REUSEADDR)`, `bind`, `listen`, `accept4`).
- Implement built-in commands right inside your C shell (no BusyBox needed yet!):
  - `help`, `uname`, `ps` (scan `/proc/*/comm` + `/proc/*/stat`!), `ls <path>`, `cat <path>`, `write <path> <text>`, `dmesg` (via `SYS_syslog(SYSLOG_ACTION_READ_ALL)`!), `mem`, `cpu`, `temp` (thermal zones!), `peek <path>`, `hexdump <path> <off> <len>`, `exec <bin> [args...]`, `reboot`, `poweroff`, `panic` (writes to `NULL` — tests `ramoops` on demand!).
- Connect from Arch:
  ```bash
  HOST> nc 10.0.0.1 1337
  sweetos> uname
  sweetos> ps
  sweetos> cat /proc/meminfo
  sweetos> dmesg
  ```
- **Stretch Challenge:** Add **file upload/download** commands (`put <path> <len>` / `get <path>`) over the TCP socket so you can push and execute *new* ARM64 C experiments **without even rebooting the phone!** Your iteration loop just dropped from 40 seconds to **0.2 seconds**!

#### Lab 4.3 — Build a Live HTTP/1.1 Kernel Telemetry Dashboard (Zero Libraries) `[SAFE-RAM]`
- Listen on port `8080`. Parse `GET /` and `GET /api/stats`.
- Return JSON (or clean HTML with `<meta http-equiv="refresh" content="1">`) containing: CPU frequencies (`policy0`, `policy6`), battery %, voltage, temperature, free RAM, uptime, live thermal zones, IRQ counts (`/proc/interrupts`).
- Open `http://10.0.0.1:8080` in your laptop browser — served by **your own 15 KiB OS on Snapdragon 732G!**

#### Lab 4.4 — Integrate Static `musl` + `BusyBox` (and Optional `dropbear` SSH) `[SAFE-RAM]`
- Build **musl libc** for `aarch64` right on your laptop (~1 minute build, ~3 MiB install!) — unlocks full standard C (`printf`, `malloc`, `pthread`, `fopen`, `getopt`) for all later userspace labs while keeping binaries tiny and static!
- Cross-compile **BusyBox** statically with musl -> suddenly your `initramfs` (only ~1.5 MiB!) has `sh`, `ls`, `vi`, `top`, `hexdump`, `strace`-like applets, `mount`, `ip`, `nc`, `httpd`, `tftp`, `telnetd`!
- Keep **your own C binary as PID 1**, and spawn `/bin/sh` or `telnetd`/`dropbear` as child processes so you still own boot, signals, USB setup, and supervision!
- **Compare:** Run `ls -lh` on your static `minilib.h` binary vs static `musl` binary vs Bionic dynamic binary. Explain every kilobyte difference!

#### Lab 4.5 — Build a Composite USB Gadget: NCM + HID Keyboard/Mouse (`F_HID`) `[SAFE-RAM]`
- Enabled on `sweetin`: `CONFIG_USB_CONFIGFS_F_HID=y`!
- Add `functions/hid.usb0` (`protocol=1`, `subclass=1`, `report_length=8`, standard 63-byte USB HID keyboard `report_desc`).
- Symlink into `configs/c.1/`, rebind `UDC`.
- `/dev/hidg0` appears — write 8-byte HID reports from C (`[modifier, 0, key1, key2, ...]`) followed by 8 zero bytes (key release)!
- Your phone literally types keystrokes onto your Arch laptop!
- **Phase 8 Combo:** Later, connect `goodix_ts` touchscreen events to `/dev/hidg0` to turn your bare-metal phone into a **programmable macro pad / trackpad**!

#### Lab 4.6 — Expose a Virtual USB Flash Drive (`F_MASS_STORAGE`) `[SAFE-RAM]`
- Enabled: `CONFIG_USB_CONFIGFS_MASS_STORAGE=y`!
- Create a 64 MiB zeroed file in `tmpfs` (or format it FAT32 with `mkfs.vfat` on laptop and embed/upload it).
- Configure `functions/mass_storage.usb0/lun.0/file` -> bind!
- Your laptop sees a real USB mass storage block device!
- **Failure Mode:** Write to the mounted USB drive from your laptop while *simultaneously* reading/writing the backing file from SweetOS without unmounting -> observe **filesystem cache incoherency corruption** firsthand! (Now you understand why MTP exists!)

#### Lab 4.7 — Implement a Miniature `adbd` Over FunctionFS (`F_FS`) `[ADVANCED]` `[SAFE-RAM]`
- Enabled: `CONFIG_USB_CONFIGFS_F_FS=y`!
- Mount `functionfs` on `/dev/usb-ffs/myproto`, open `ep0`, write USB FS descriptors + strings directly from C.
- Once enumerated, open `ep1` (OUT) and `ep2` (IN) and build your own custom framed binary protocol (header magic + cmd + len + CRC32 + payload)!
- Write a matching Python/C host client using `libusb` or `pyusb` (no networking stack needed!).
- **Aha moment:** You now understand *exactly* how Android's `adbd` and `fastbootd` talk over USB!

#### Lab 4.8 — Explore Bonus Gadgets (`F_MIDI`, `F_UAC2`, `F_UVC`) `[OPTIONAL]`
- Turn your phone into a **USB MIDI controller** sending C-major chords into your laptop synth (`aseqdump`), or explore `UAC2` (USB audio class 2) descriptors.

### 4.C Reading Real Datasheet Register Maps & `I2C`/`SPI`/`UART` Basics *(BSP Career Drill)*
- **How BSP engineers turn a chip datasheet into C driver code:**
  - Read a register table (`Base Addr + Offset`, `RO`/`RW`/`W1C` Write-1-to-Clear!, reset value, reserved bits — *always preserve reserved bits with read-modify-write: `reg = (reg & ~MASK) | VAL;`!*).
  - Practice on `a600000.dwc3` / `qupv3` **read-only** docs or register defines inside Linux `drivers/usb/dwc3/core.h`!
- **Three buses asked in every embedded interview (spot them on `sweetin` too!):**
  - **`UART`:** async TX/RX, shared baud rate (`115200 8N1`), start/stop/parity bits, no clock line — used for `ttyMSM0` debug console.
  - **`I2C`:** 2 wires (`SDA`, `SCL`, open-drain + pull-ups!), 7-bit address, ACK/NACK per byte, ~100 kHz–1 MHz — used on phones for `goodix_ts` touch, `aw8624` haptics, PMIC, battery fuel gauge!
  - **`SPI`:** 4 wires (`SCLK`, `MOSI`, `MISO`, `CS`), full-duplex, push-pull (much faster: 10–50+ MHz!), `CPOL`/`CPHA` 4 clock modes — flash, displays, high-rate IMUs.
  - Inspect live `I2C` devices on `sweetin`: `ANDROID> su -c "ls /sys/bus/i2c/devices/"`!

### 4.4 Mastery Checkpoints
- [ ] You can bring up USB CDC-NCM from pure C PID 1 and `nc` / `ssh` into SweetOS over USB-C.
- [ ] Your `sweetsh` server can upload & execute new ARM64 binaries in RAM in < 1 second.
- [ ] You understand USB descriptors, composite gadgets, `configfs`, and `UDC` binding.
- [ ] You have built at least one non-Ethernet USB personality (`F_HID`, `F_MASS_STORAGE`, or `F_FS`).

---

## Phase 5 — Memory Management & ARM64 39-Bit Virtual Memory Internals

- **Difficulty:** `[INTERMEDIATE -> ADVANCED]`
- **Estimated Time:** 4–5 sessions (8–12 hours)
- **Goal:** Understand every single layer of memory on your exact Snapdragon 732G — physical DRAM banks, the **3-level 39-bit ARM64 page table** (specific to `sweetin`!), TLB misses, demand paging, Copy-on-Write, `mmap`, cache hierarchy (L1/L2/L3 across Silver vs Gold cores), SLUB kernel allocator, `zram`, CMA, and the OOM killer.

### 5.1 Core Theory

#### 1. Exact Physical RAM Map of `sweetin` (From `/proc/iomem`)

Your phone has ~6 GiB LPDDR4X, carved up by firmware (TrustZone, modem, DSP, AOP, framebuffer, `ramoops`):

```
  0x008c0000 - 0x008c1fff   QUPv3 SE0 (UART/SPI/I2C)
  0x00ac0000 - 0x00ac1fff   QUPv3 SE1
  0x05000000 - 0x0503ffff   Adreno 618 GPU (kgsl-3d0 MMIO)
  0x05040000 - 0x0504ffff   KGSL SMMU (GPU IOMMU!)
  0x0a60c100 - 0x0a60ccff   DWC3 USB 3.0 controller
  ---------------------------------------------------------
  0x80000000 - 0x856fffff   System RAM Bank 1  (~87 MiB)
    (gap: secure/firmware/modem carves!)
  0x97f17000 - 0x9e3fffff   System RAM Bank 2  (~101 MiB)
    (gap: firmware/DSP/cont-splash carves!)
  0xa1600000 - 0xaeffffff   System RAM Bank 3  (~218 MiB)
    (gap: 0xaf000000 - 0xafffffff!)
  0xb0000000 - 0x1fcbfffff  System RAM Bank 4  (~5,324 MiB)
     ^-- 0xb0000000..0xb03fffff is ramoops_memreserve=4M!
```

*Usable RAM reported by kernel: ~5.3 GiB.*

#### 2. ARM64 39-Bit Virtual Address Space on `sweetin` (`CONFIG_ARM64_VA_BITS=39`, `4K` Pages)

> **Device-specific insight:** Most textbooks show 48-bit 4-level page tables. **Your `sweetin` 4.14 kernel uses 39-bit VAs with 4 KiB pages — a 3-LEVEL page table!**

```
  Virtual Address (64 bits, sign-extended from bit 38):
  [ 63 .............. 39 | 38 ... 30 | 29 ... 21 | 20 ... 12 | 11 ..... 0 ]
    all 0s -> TTBR0_EL1    PGD (9b)    PMD (9b)    PTE (9b)    Offset (12b)
    all 1s -> TTBR1_EL1    512 ents    512 ents    512 ents    4096 bytes

  User Space   (TTBR0_EL1, per-process):  0x0000_0000_0000_0000 .. 0x0000_007f_ffff_ffff (512 GiB)
  Kernel Space (TTBR1_EL1, shared):       0xffff_ff80_0000_0000 .. 0xffff_ffff_ffff_ffff (512 GiB)
```

- **Why two TTBR registers (`TTBR0_EL1` & `TTBR1_EL1`)?** On a context switch between processes, Linux only swaps `TTBR0_EL1` — the kernel's `TTBR1_EL1` mappings stay intact (except with KPTI / `UNMAP_KERNEL_AT_EL0` Meltdown mitigation, which swaps to a tiny trampoline page table on EL0 return!).
- **Huge pages (Section/Block descriptors):** A PMD entry can point directly to a **2 MiB** contiguous block (skipping the PTE level — slashes TLB pressure!).
- **Translation attributes in every PTE:** AP (EL0/EL1 RW/RO permissions), PXN (Privileged Execute Never), UXN (Unprivileged Execute Never), AF (Access Flag), SH (Shareability), AttrIndx (Normal Write-Back Cacheable vs Device-nGnRnE for MMIO!).

#### 3. Virtual Memory Mechanics in Linux `mm/`
- **Demand paging:** `mmap(NULL, 100 MiB, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0)` allocates **0 bytes of physical RAM!** Only a `vm_area_struct` (VMA) is created. Physical frames are allocated *one 4 KiB page at a time* on the first read/write **minor page fault**!
- **Copy-on-Write (CoW):** `clone()` shares parent's physical pages marked read-only. The instant parent or child writes a byte, the CPU raises a permission fault -> kernel copies that 4 KiB page, updates the PTE to RW, and resumes!
- **Anonymous pages vs Page Cache:** File-backed `mmap()` pages share RAM with `read()`/`write()` cache; anonymous pages (heap/stack) have no file backing and go to **`zram` swap** (2 GiB compressed RAM swap on `sweetin`, `CONFIG_ZRAM=y` + `CONFIG_ZSMALLOC=y`).
- **Kernel Allocators:**
  - **Buddy Allocator (`mm/page_alloc.c`):** Hands out `2^order` contiguous 4 KiB pages (viewable in `/proc/buddyinfo`!).
  - **SLUB Allocator (`mm/slub.c`, `CONFIG_SLUB=y`):** Carves buddy pages into fixed-size object caches (`task_struct`, `inode`, `dentry`, `sk_buff`, `kmalloc-64`, `kmalloc-128`, ..., viewable in `/proc/slabinfo`).
  - **vmalloc:** Virtually contiguous, physically scattered pages.
  - **CMA (`CONFIG_CMA=y`, `CONFIG_DMA_CMA=y`):** Contiguous Memory Allocator reserved for camera/DSP/display DMA buffers that can still lend movable pages to user space when idle!

#### 4. Reading Real Nanoseconds on ARM64: `cntvct_el0`
You don't need `syscall(clock_gettime)` to time a 3-nanosecond memory access! Every Kryo core exposes the architectural generic timer directly in EL0:

```c
static inline u64 read_cntfrq(void) {
    u64 f; __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(f)); return f;
}
static inline u64 read_cntvct(void) {
    u64 c;
    __asm__ volatile("isb; mrs %0, cntvct_el0" : "=r"(c) :: "memory");
    return c;
}
```
*(Usually `19.2 MHz` = `52 ns` per tick on Qualcomm SoCs! For finer sub-50ns measurements, loop `N` times or enable `perf_event_open` `PERF_COUNT_HW_CPU_CYCLES`!)*

### 5.B Beyond Your Phone — Universal Virtual Memory & Architecture Topics
- **Paging Levels Across Systems (Never Assume Just One!):**
  - **32-bit x86 / ARM32:** 2-level (or 3-level PAE), 4 GiB VA space.
  - **ARM64 `VA_BITS=39` (`sweetin`!):** 3-level (`PGD -> PMD -> PTE`), 512 GiB user + 512 GiB kernel.
  - **x86-64 / ARM64 `VA_BITS=48` (typical desktop/server):** 4-level (`PGD -> P4D/PUD -> PMD -> PTE`), 128 TiB user / 256 TiB total.
  - **Server x86-64 `5-level paging` (`VA_BITS=57`):** Supports up to 128 PiB VA for massive databases!
  - **x86-64 `CR3` vs ARM64 `TTBR0_EL1` + `TTBR1_EL1`:** One register (x86) vs split user/kernel registers (ARM64), plus **PCID / ASID** tags so switching processes doesn't flush the entire TLB!
- **NUMA (Non-Uniform Memory Access):** Phones are **UMA** (uniform DRAM latency). Multi-socket servers are **NUMA** — accessing RAM attached to the *other* CPU socket costs 2x–3x latency (`numactl`, page placement!).
- **Huge Pages (`2 MiB` / `1 GiB`, THP & `HugeTLB`):** Slashes TLB misses for databases, VMs, and large arrays.
- **Swap, Thrashing & Working Set:** Page replacement intuition (LRU / Clock / Linux **MGLRU** Multi-Gen LRU!), **major vs minor** page faults, and **IOMMU / SMMU** (virtual memory for DMA devices — prevents rogue PCIe/GPU DMA from overwriting kernel RAM!).

### 5.2 Hands-On Labs

#### Lab 5.1 — Watch Demand Paging Happen Page-by-Page (`lazy_mmap.c`) `[SAFE-RAM]`
- Call `mmap()` for **512 MiB** of anonymous RW memory.
- Read `VmSize`, `VmRSS` from `/proc/self/status` and `minflt` (minor faults) from `/proc/self/stat` *before* touching it -> `VmSize` jumped +512 MiB, **`VmRSS` stayed ~0, `minflt` stayed ~0!**
- Touch **1 byte every 4096 bytes** in a loop for 25,600 pages (100 MiB). Print `VmRSS` and `minflt` every 1,000 pages -> watch exact 1:1 growth!
- Call `madvise(p, 50 MiB, MADV_DONTNEED)` -> watch `VmRSS` drop instantaneously!
- **Failure Mode:** `mmap()` 200 GiB with `MAP_ANONYMOUS` on a 5.3 GiB phone — does it succeed? (Depends on `/proc/sys/vm/overcommit_memory`!) Now try touching all of it -> watch the **OOM killer** murder your process (and check `dmesg` for the OOM score dump!).

#### Lab 5.2 — Measure Copy-on-Write (`cow_bench.c`) `[SAFE-RAM]`
- Allocate 256 MiB, fill with `0xAA` (all pages resident).
- `clone()` a child. Measure time of `clone()` (microseconds — NOT copying 256 MiB!).
- Inside child, **read** all 256 MiB -> time it, check `minflt` (~0!).
- Inside child, **write 1 byte per page** -> time it, check `minflt` (~65,536!), watch `VmRSS` double!

#### Lab 5.3 — Decode Your Own Virtual-to-Physical Mappings (`/proc/self/pagemap`) `[SAFE-RAM]`
- As root (SweetOS PID 1 or `su`), open `/proc/self/pagemap`.
- For a stack variable, a `.data` global, a `.text` function, an `mmap` buffer (before and after touching!), seek to `(va / 4096) * 8` and read the 64-bit entry:
  - Bit 63 = present in RAM
  - Bit 62 = swapped
  - Bit 55 = soft-dirty
  - Bits `0..54` = **PFN (Physical Frame Number)** -> physical address = `PFN * 4096 + (va & 0xfff)`!
- **Verify:** Does every physical address land strictly inside one of the 4 System RAM banks from `/proc/iomem`?
- **Aha moment:** Touch a brand-new `MAP_ANONYMOUS` page and watch its PFN transition from `0` (not present!) or the shared **zero page** (on read!) to a brand-new unique physical DRAM frame (on write!).

#### Lab 5.4 — Discover Your Exact L1 / L2 / L3 / DRAM Cache Hierarchy (`cache_probe.c`) `[SAFE-RAM]`
- Implement a **pointer-chasing** benchmark (random permutation linked list of nodes spaced 64 bytes apart — defeats hardware prefetchers!).
- Pin to **Silver Core (`cpu0`, `0x805`)** using `sched_setaffinity`, sweep working set sizes from `4 KiB` -> `16 KiB` -> `32 KiB` -> `64 KiB` -> `128 KiB` -> `256 KiB` -> `512 KiB` -> `1 MiB` -> `2 MiB` -> `4 MiB` -> `16 MiB` -> `64 MiB`.
- Print **nanoseconds per pointer hop** at every size! Plot an ASCII chart (or pipe CSV to Python `matplotlib` on your laptop!).
- Repeat pinned to **Gold Core (`cpu7`, `0x804`)**!
- **Observe:** Sharp latency cliffs reveal exact L1d, private L2, shared L3, and LPDDR4X DRAM latency — **measured straight off the silicon!**
- **Bonus:** Test **sequential stride** vs **random** (watch hardware prefetcher magic!), and **cache-line size** by sweeping strides `1, 2, 4, 8, 16, 32, 64, 128, 256` bytes (expect a jump at **64 bytes**!).

#### Lab 5.5 — Build a `malloc()` / `free()` Allocator From Scratch (`sweetalloc.c`) `[SAFE-RAM]`
- Use **only** `mmap()` and `munmap()` (no `libc` malloc).
- Stage 1: Bump allocator.
- Stage 2: Intrusive free-list with block headers, splitting, and coalescing adjacent free blocks.
- Stage 3: Size-class **slab** bins (`16, 32, 64, 128, 256, 512, 1024, 4096`) + direct `mmap` for large allocations (> 32 KiB) — a mini **SLUB/jemalloc**!
- Stage 4: Add a **redzone** + poison byte (`0xDEADBEEF`) + double-free detection!
- Benchmark against `musl` malloc using a stress workload of random alloc/free sizes.

#### Lab 5.6 — Inspect Live Kernel Memory Allocators (`/proc/buddyinfo`, `/proc/slabinfo`, `/proc/vmstat`, `zram`) `[SAFE-RAM]`
- Read `/proc/buddyinfo` (orders 0..10: `4K, 8K, 16K, ..., 4M`) and `/proc/pagetypeinfo` (Unmovable vs Movable vs Reclaimable vs CMA!).
- Read `/sys/block/zram0/mm_stat` and `/sys/block/zram0/comp_algorithm` (measure real compression ratio!).
- **Experiment:** Write a C program that consumes 2 GiB of all-zeros vs 2 GiB of `getrandom()` random bytes under `zram` — observe why zeros compress 100:1 while random bytes blow out memory and wake `kswapd`/OOM!

#### Lab 5.7 — Memory Protection (`mprotect`), Guard Pages & Userspace Fault Handling `[SAFE-RAM]`
- Allocate 3 pages with `mmap`; mark page 1 `PROT_NONE` (guard page!).
- Install a `SIGSEGV` handler with `SA_SIGINFO` + alternate signal stack (`sigaltstack` — essential if stack itself overflows!).
- Print `siginfo->si_addr` and `ucontext_t` (`fault_address`, `pc`)!
- **Expert Trick:** Dynamically call `mprotect(fault_page, 4096, PROT_READ|PROT_WRITE)` *inside the signal handler* and return — the CPU re-executes the faulting instruction and succeeds! (**You just implemented userspace demand paging!**)

#### Lab 5.8 — Inspect Live `CMA`, `reserved-memory` & `SMMU`/`IOMMU` *(BSP Career Drill)* `[SAFE-RAM]`
- **Why Qualcomm BSP JDs specifically ask about `CMA`, `reserved-memory`, and `SMMU`:**
  - **`reserved-memory`:** Carve-outs locked off for `ramoops` (`0xB0000000`), modem, DSP, TrustZone, and splash screen — read sizes right from `ANDROID> su -c "ls -la /proc/device-tree/reserved-memory"`.
  - **`CMA` (Contiguous Memory Allocator):** Check `CmaTotal` / `CmaFree` in `/proc/meminfo` — lends physically contiguous DMA buffers to camera/video/display when needed, and lends them to normal apps when idle!
  - **`SMMU` / `IOMMU`:** Notice `05040000-0504ffff : /soc/arm,smmu-kgsl@5040000` in your `/proc/iomem`! Just like the CPU's MMU translates CPU virtual -> physical addresses, the **SMMU** sits between a peripheral (Adreno 618 GPU, camera, USB) and DRAM — giving hardware its own sandboxed page tables so a buggy GPU shader can't overwrite the Linux kernel!
  - Inspect: `ANDROID> su -c "ls /sys/kernel/iommu_groups/ /sys/bus/platform/devices/*smmu* 2>/dev/null"` and `grep -i cma /proc/meminfo`.

### 5.3 Mastery Checkpoints
- [ ] You can translate a 39-bit ARM64 virtual address into `(PGD, PMD, PTE, offset)` indices by hand.
- [ ] You proved with `/proc/self/pagemap` that `mmap()` is lazy and `clone()` is Copy-on-Write.
- [ ] You measured the exact L1/L2/L3/DRAM latency cliffs of Kryo 470 Silver vs Gold cores.
- [ ] You wrote a working coalescing + slab `malloc()` backed only by `mmap()`.
- [ ] You built a `SIGSEGV` handler that faults in a `PROT_NONE` page and resumes execution.

---

## Phase 6 — Scheduling, Interrupts, Concurrency & ARM64 Multicore Architecture

- **Difficulty:** `[INTERMEDIATE -> ADVANCED]`
- **Estimated Time:** 4–5 sessions (8–12 hours)
- **Goal:** Understand how Linux multiplexes hundreds of threads across **asymmetric** CPU cores (6x Kryo 470 Silver + 2x Kryo 470 Gold), how hardware interrupts preempt C code at any instruction, why naive lock-free code *actually breaks* on ARM64's weakly ordered memory model (unlike x86!), and how futexes, spinlocks, mutexes, and RCU really work.

### 6.1 Core Theory

#### 1. ARM64 Exception Levels (`EL0` -> `EL3`)
```
  EL0  User Space        (Your C programs, SweetOS PID 1, Android apps)
  EL1  OS Kernel         (Linux 4.14 — manages page tables, IRQs, syscalls)
  EL2  Hypervisor        (Qualcomm Gunyah / QHEE / KVM — if unlocked)
  EL3  Secure Monitor    (Qualcomm TrustZone — Keymaster, DRM, secure boot)
```
Every transition EL0 -> EL1 enters the **Exception Vector Table** pointed to by `VBAR_EL1` (`arch/arm64/kernel/entry.S`) for 4 event types:
- **Synchronous:** `svc #0` syscall, page fault (data/instruction abort), undefined instruction, alignment fault
- **IRQ:** Hardware interrupt from GICv3 (timer tick, touch controller, UFS completion, USB DWC3!)
- **FIQ:** Fast interrupt (typically reserved for EL3 TrustZone)
- **SError:** Asynchronous fatal bus/memory error

#### 2. Heterogeneous `big.LITTLE` Topology on `sweetin`
- **Cluster 0 (`policy0`, CPUs 0–5):** 6x Kryo 470 Silver (`0x805`, Cortex-A55 derived) — **10 OPPs:** `300, 576, 768, 1017.6, 1248, 1324.8, 1497.6, 1612.8, 1708.8, 1804.8 MHz`
- **Cluster 1 (`policy6`, CPUs 6–7):** 2x Kryo 470 Gold (`0x804`, Cortex-A76 derived) — **14 OPPs:** `300, 652.8, 806.4, 979.2, 1094.4, 1209.6, 1324.8, 1555.2, 1708.8, 1843.2, 1939.2, 2169.6, 2208, 2304 MHz`
- **Governors available:** `schedutil` (scheduler-driven DVFS!), `performance`, `powersave`, `userspace`.
- **Linux Scheduler Classes (highest priority first):**
  1. `stop_sched_class` (CPU hotplug / migrations)
  2. `dl_sched_class` (`SCHED_DEADLINE` — EDF real-time!)
  3. `rt_sched_class` (`SCHED_FIFO`, `SCHED_RR` — priorities 1..99)
  4. `fair_sched_class` (**CFS** — Completely Fair Scheduler, `vruntime` red-black tree, `nice -20..+19`)
  5. `idle_sched_class` (runs `wfi` low-power wait-for-interrupt!)
- **Preemption model on `sweetin`:** `CONFIG_PREEMPT=y` (full kernel preemption!), `CONFIG_NO_HZ=y` (tickless idle!).

#### 3. Interrupts, Top Halves, Bottom Halves
- **Top Half (Hard IRQ):** Runs with local IRQs disabled, must finish in microseconds, cannot sleep/allocate sleeping memory.
- **Bottom Half:**
  - **Softirqs** (fixed set of 10 in kernel: `NET_RX`, `NET_TX`, `TIMER`, `RCU`, `SCHED`, `TASKLET`, ...)
  - **Tasklets** (serialized softirq wrapper)
  - **Workqueues** (`kworker/*` kernel threads — *can* sleep!)
  - **Threaded IRQs** (driver IRQ handler runs in a `SCHED_FIFO` kernel thread!)

#### 4. Why ARM64 Concurrency Breaks Naive x86 Code (Weak Memory Ordering!)
- On x86-64 (TSO), stores stay in order relative to other stores, and loads stay in order relative to other loads.
- **On ARM64, the CPU freely reorders Load-Load, Load-Store, Store-Store, AND Store-Load across cores!**
- Example classic bug (Message Passing litmus test!):
  ```c
  // Shared globals: int data = 0, ready = 0;
  // Core 0 (writer):                 // Core 1 (reader):
  data = 42;                          while (!ready);
  ready = 1;                          assert(data == 42);  // CAN FAIL ON ARM64!
  ```
- **ARM64 Hardware Primitives:**
  - `dmb ish` — Data Memory Barrier (Inner Shareable — orders memory accesses across all 8 cores)
  - `dsb ish` — Data Synchronization Barrier (waits until accesses actually complete)
  - `isb` — Instruction Synchronization Barrier (flushes pipeline after system-reg writes!)
  - **Load-Acquire (`ldar`) / Store-Release (`stlr`):** One-way barriers matching C11 `memory_order_acquire` / `memory_order_release`!
  - **LL/SC Atomics (`ldaxr` / `stlxr`) & LSE Atomics** (check `AT_HWCAP` `HWCAP_ATOMICS` from Lab 1.2!): Hardware exclusive monitor loop used for spinlocks, atomic increments, and CAS!
- **Futex (`SYS_futex = 98`):** How Linux `pthread_mutex_t` achieves ~10 ns uncontended lock/unlock (pure userspace atomic!) and only enters the kernel (`FUTEX_WAIT` / `FUTEX_WAKE`) on actual contention!
- **RCU (Read-Copy-Update):** Wait-free, lock-free readers; writers copy, swap a single pointer with release semantics, wait for a grace period (every CPU passed a quiescent state — note `rcu_nocbs=0-7` in `sweetin`'s cmdline!), then free the old copy!

### 6.B Beyond Your Phone — Universal Scheduling, Concurrency & Memory-Model Theory
- **Classic OS Scheduling Algorithms (Know the Lineage!):**
  - `FCFS` / `SJF` / `Round-Robin` -> **MLFQ** (Multi-Level Feedback Queue — why interactive tasks beat batch jobs!) -> Linux **`O(1)`** -> **`CFS`** (your `4.14` phone!) -> **`EEVDF`** (replaced CFS in Linux **6.6** for tighter latency!).
- **Symmetric vs Asymmetric Multiprocessing:**
  - **SMP** (identical cores) vs **SMT / Hyper-Threading** (2 hardware threads sharing 1 core pipeline — like your i3-1115G4 laptop!) vs **Heterogeneous `big.LITTLE` / P+E cores** (`sweetin` 6+2, modern Intel 12th+, Apple Silicon!).
- **Memory Ordering Models Side-by-Side:**
  - **x86-64 (TSO):** Hardware preserves almost all ordering except Store-Load buffering.
  - **ARM64 / RISC-V / POWER (Weak):** Hardware reorders loads & stores freely — *if your concurrent code works on ARM64, it works anywhere!*
  - **C11 / C++11 Memory Model:** `relaxed`, `acquire`, `release`, `acq_rel`, `seq_cst` — portable across every CPU ISA!
- **Deadlock Theory (4 Coffman Conditions):** Mutual Exclusion, Hold & Wait, No Preemption, Circular Wait (break *any one* — e.g., strict lock ordering — to prevent deadlocks!). Plus **Priority Inversion** & **Priority Inheritance** (famous Mars Pathfinder bug — `PTHREAD_PRIO_INHERIT` / `rt_mutex`!).

### 6.2 Hands-On Labs

#### Lab 6.1 — Silver vs Gold IPC, Frequency & Thermal Scaling (`cpu_bench.c`) `[SAFE-RAM]`
- Pin a tight integer/FP loop to `cpu0` (Silver) and measure ops/sec across `300 MHz` vs `1804.8 MHz` (using `userspace` governor under SweetOS or reading `scaling_cur_freq`).
- Repeat on `cpu7` (Gold) up to `2304 MHz`.
- Run all 8 cores simultaneously at 100% for 60 seconds while logging `/sys/class/thermal/thermal_zone*/temp` and `scaling_cur_freq` every 1 second -> **watch real hardware thermal throttling kick in!**
- **Verify:** Observe which core hits peak heat first and when `schedutil`/thermal governor steps down `cpu6/7` frequencies.

#### Lab 6.2 — Watch Hardware Interrupts Live (`/proc/interrupts` & Softirqs) `[SAFE-RAM]`
- Snapshot `/proc/interrupts` before and after:
  1. Doing nothing for 5s (count `arch_timer` ticks per core -> observe `CONFIG_NO_HZ` tickless idle on sleeping cores!).
  2. Tapping the screen 10 times (watch `goodix_ts` IRQ fire on a specific CPU!).
  3. Sending 1000 pings over USB NCM (`a600000.dwc3` / `usb0` IRQ + `NET_RX` in `/proc/softirqs`!).
  4. Generating heavy CPU load on all 8 cores (watch `Rescheduling interrupts` IPIs jump!).

#### Lab 6.3 — Trigger Real ARM64 Memory-Ordering Failures! (`litmus_mp.c`) `[SAFE-RAM]`
- **Hypothesis:** Without barriers, the Message-Passing (`data = 42; ready = 1;`) and Store-Buffering (`x=1; r1=y;` vs `y=1; r2=x;`) litmus tests **genuinely fail** on Kryo 470!
- Pin Writer to `cpu6` (Gold) and Reader to `cpu7` (Gold) — or cross-cluster `cpu0` <-> `cpu6`! (Cross-cluster maximizes observable reordering!)
- Run 10,000,000 iterations with:
  1. Plain `volatile` (BUGGY!) -> count how many times `r == 0` / stale `data` appears!
  2. Full `dmb ish` barrier -> count = **0**!
  3. C11 `atomic_store_explicit(..., memory_order_release)` / `atomic_load_explicit(..., memory_order_acquire)` -> inspect `llvm-objdump -d` to verify Clang emitted `stlr` / `ldar`!
  4. Compare throughput (ops/sec) of plain vs `acquire/release` vs `seq_cst` (`dmb ish`!).
- **Aha moment:** You will literally *catch the Snapdragon CPU reordering your C code* with your own eyes!

#### Lab 6.4 — False Sharing Across 64-Byte Cache Lines (`false_share.c`) `[SAFE-RAM]`
- Allocate a struct with two counters `volatile u64 a; volatile u64 b;` (same 64-byte cache line!).
- Thread 1 on `cpu0` increments `a` 100M times; Thread 2 on `cpu6` increments `b` 100M times.
- Measure wall time. Now add `char pad[64];` between `a` and `b` (or `_Alignas(64)`) and re-run!
- **Observe:** Usually **3x–15x speedup** from eliminating cache-line ping-ponging across the coherency interconnect!

#### Lab 6.5 — Build a Spinlock, Ticket Lock & Futex Mutex From Scratch (`locks.c`) `[SAFE-RAM]`
- Implement 3 locks in pure ARM64 C:
  1. **TAS spinlock** (`__atomic_exchange_n`) — watch fairness starve under 8-thread contention!
  2. **Ticket spinlock** (`ldaxr`/`stlxr` or `__atomic_fetch_add`) — strict FIFO fairness!
  3. **Futex mutex** (userspace atomic 3-state `UNLOCKED/LOCKED/CONTENDED` + `SYS_futex(98)` `FUTEX_WAIT`/`FUTEX_WAKE`) — measure CPU utilization when a thread holds the lock while sleeping 100 ms (spinlock burns 100% CPU; futex burns 0%!).
- **Failure Mode:** Test a classic **priority inversion** or **AB-BA deadlock** between two mutexes and diagnose which threads are stuck using `/proc/<pid>/task/*/wchan` and `stack`!

#### Lab 6.6 — Observe CFS `nice`, CPU Pinning & Real-Time `SCHED_FIFO` Starvation `[SAFE-RAM]`
- Run two CPU-bound workers pinned to the **same** core (`cpu0`), one `nice 0`, one `nice +10`. Measure exact iteration ratio (Linux CFS weight table: ~1024 vs ~110 -> ~9.3:1 ratio!).
- Run a `SCHED_FIFO` priority 50 loop pinned to `cpu5` sleeping 0 ms — observe whether normal tasks on `cpu5` starve (and understand `/proc/sys/kernel/sched_rt_runtime_us = 950000` RT throttling safety net!).

#### Lab 6.7 — Measure Real Syscall & Context-Switch Latency (`lat_bench.c`) `[SAFE-RAM]`
- Measure with `cntvct_el0`:
  - Raw `getpid()` syscall round-trip (EL0 -> EL1 -> EL0)
  - 1-byte `pipe2()` ping-pong between two threads pinned to **same core** vs **same cluster** (`cpu0` & `cpu1`) vs **cross cluster** (`cpu0` & `cpu6`)!
- Build a table of exact nanosecond/microsecond costs on Snapdragon 732G — every real systems engineer keeps these latency numbers in their head!

### 6.C ISR Golden Rules & `GICv3` Interrupt Controller Walkthrough *(BSP Career Drill)*
- **The #1 Qualcomm Interview Question — *"What can and CANNOT run inside an ISR (hard IRQ)?"***
  - **CAN:** Read/clear hardware IRQ status bits, push data into a lock-free ring buffer, increment counters, `spin_lock()`, `kmalloc(..., GFP_ATOMIC)`, wake a wait queue / schedule a bottom half (`workqueue` / `tasklet` / threaded IRQ)!
  - **CANNOT (instant hang/bug!):** Sleep (`msleep`, `mutex_lock`, `semaphore`), `copy_to_user`/`copy_from_user` (may page-fault!), `GFP_KERNEL` allocations, slow `printk`/I2C/SPI waits!
  - **Rule of thumb:** Keep the hard IRQ top-half **< a few microseconds**; defer heavy work to a **threaded IRQ** or **workqueue**.
- **How `GICv3` (Generic Interrupt Controller) routes interrupts across 8 cores:**
  - **SGI** (0–15): Software-Generated Interrupts = **IPIs** (inter-processor rescheduling calls you saw in `/proc/interrupts`!).
  - **PPI** (16–31): Private Peripheral Interrupts (per-core `arch_timer`!).
  - **SPI** (32+): Shared Peripheral Interrupts (touch, UFS, USB `dwc3`, GPU — routed by **Distributor `GICD`** to **Redistributor `GICR`** -> **CPU interface `ICC_*_EL1`**!).
  - **Verify live:** Run `cat /proc/interrupts | head -n 25` and classify each row as `SGI`, `PPI`, or `SPI`!

### 6.3 Mastery Checkpoints
- [ ] You can describe EL0–EL3 and name the 4 ARM64 exception vector classes.
- [ ] You caught real memory reordering on Kryo 470 and fixed it with `ldar`/`stlr` (`acquire`/`release`).
- [ ] You measured false sharing speedup and explained MESI/MOESI cache-line invalidation.
- [ ] You built a working futex mutex and measured its superiority over a spinlock during blocking waits.
- [ ] You have your own measured latency table for `sweetin` (syscall, context switch, cross-cluster pipe, L1/L2/L3/DRAM).

---

## Phase 7 — Filesystems, Block I/O, UFS Storage & Persistent Dual-Boot Rootfs

- **Difficulty:** `[INTERMEDIATE -> ADVANCED]`
- **Estimated Time:** 4–5 sessions (8–12 hours)
- **Goal:** Understand how bytes become files, directories, and persistent storage on UFS flash (`1d84000.ufshc`), inspect real `ext4` and `f2fs` structures, and **give SweetOS persistent storage** (without touching Android's system partitions!) by mounting a loop image or booting a full **Alpine Linux ARM64** environment via `switch_root`/`pivot_root`.

### 7.1 Core Theory

#### 1. The Linux VFS (Virtual File System) Abstraction
Everything looks like a file because VFS defines 4 core kernel objects (`include/linux/fs.h`):
- **`super_block`:** One mounted filesystem instance (`ext4`, `f2fs`, `proc`, `tmpfs`, `sysfs`, `overlayfs`)
- **`inode`:** File metadata (mode, uid, size, timestamps, pointers to data blocks) — **no filename!**
- **`dentry`:** Directory entry mapping `(parent_dentry, "name") -> inode` (cached in the **dcache**!)
- **`file`:** An open file description created by `openat()` (current offset `f_pos`, flags, pointer to `file_operations` vtable)
- *(Bonus: hard links = two dentries pointing to the **same** inode; deleting an open file removes the dentry while data stays alive until `open_count == 0 && nlink == 0`!)*

#### 2. Page Cache, Dirty Writeback & Why `fsync()` Exists
- Normal `write()` copies user bytes into RAM (**Page Cache**) and returns immediately — data is **NOT** on UFS yet!
- Background `flush` / `kworker` threads push dirty pages to the block layer seconds later (`vm.dirty_expire_centisecs`).
- `fsync()` forces dirty pages + filesystem metadata to persistent storage (`FUA`/cache flush command to UFS).
- **`O_DIRECT`:** Bypasses the page cache (requires page/sector-aligned buffers and offsets).

#### 3. Block Layer & UFS (`1d84000.ufshc`) on `sweetin`
- Unlike old spinning disks (single queue, seek times), **UFS 2.2** is flash storage with **SCSI command queuing**, internal FTL (Flash Translation Layer), wear leveling, and multiple LUNs (`sda`, `sdb`, `sdc`, `sdd`, `sde`, `sdf`!).
- Linux multi-queue block layer (`blk-mq`) maps per-CPU software queues -> hardware queues -> UFS controller DMA ring.
- Filesystem trade-offs on flash:
  - **`ext4`:** Classic journaling (`jbd2`), rock-solid, great for loop images and learning superblock/inode/extent layout.
  - **`f2fs`:** Flash-Friendly File System (log-structured, built specifically for NAND/UFS/eMMC — LineageOS uses it on `userdata`!).
  - **`squashfs` / `erofs`:** Read-only compressed images (ideal for immutable base OS!).
  - **`overlayfs` (`CONFIG_OVERLAY_FS=y`):** Stacks writable `tmpfs` (upper) over read-only `squashfs` (lower) — how Docker AND live Linux USBs work!
  - **`tmpfs` / `ramfs`:** RAM-backed (your `initramfs` runs in `rootfs`!).

#### 4. `switch_root` vs `pivot_root`
- `initramfs` lives on `rootfs` (a special `ramfs` that cannot be `pivot_root`ed directly!).
- To transition from your tiny C `initramfs` to a real persistent root filesystem (e.g., **Alpine Linux ARM64** or your own rootfs image):
  1. Mount the real rootfs at `/newroot` (e.g., loop-mounted `sweetos.ext4` or microSD partition `/dev/mmcblk1p1`!).
  2. Move virtual mounts (`mount --move /proc /newroot/proc`, `/sys`, `/dev`).
  3. Clean files in old `initramfs` to reclaim RAM, `chdir("/newroot")`, `mount(".", "/", NULL, MS_MOVE, NULL)`, `chroot(".")`, `execve("/sbin/init", ...)`.
- **Safe persistence without touching Android partitions:**
  - **Option A (Easiest & Safest):** MicroSD card! `sweetin` has a microSD slot — put an `ext4` partition on it (`/dev/mmcblk1p1`), mount it from SweetOS PID 1! Android stays 100% untouched!
  - **Option B:** A dedicated `sweetos.img` (`ext4`) file (e.g., 2 GiB) stored cleanly on `/data` — wait: note `userdata` uses **FBE (File-Based Encryption)** under Android, so raw unencrypted access works easiest on a **microSD card** or a small dedicated image placed somewhere unencrypted (never format `cache` or `userdata` blindly without understanding what LineageOS stores there!). Check `/dev/block/by-name/cache` (`sda31`, 384M) only if you understand recovery's use of it — **microSD is vastly cleaner and zero-risk!**

### 7.B Beyond Your Phone — Universal Storage & Filesystem Landscape
- **Storage Media Physics:**
  - **HDD:** Spinning platters, millisecond seek times (sequential >> random!).
  - **SATA SSD / NVMe:** Flash over AHCI (1 queue) vs **NVMe** over PCIe (up to 64K queues x 64K depth — why Linux invented `blk-mq`!).
  - **eMMC / UFS:** Embedded mobile flash (`sweetin` UFS uses SCSI-style command queuing!).
- **Filesystem Families Compared:**
  - **Journaling (`ext4`, `XFS`, `NTFS`):** Metadata/data WAL journal protects consistency across crashes.
  - **Copy-on-Write / B-Tree (`Btrfs`, `ZFS`, `APFS`):** Never overwrites live blocks — free snapshots, clones, checksums against silent bit-rot!
  - **Log-Structured (`F2FS`, `NILFS2`):** Appends sequentially — ideal for flash erase blocks.
  - **Read-Only / Compressed (`SquashFS`, `EROFS`):** Immutable OS images, containers, Android `system`/`vendor`.
  - **Network / Distributed (`NFS`, `SMB`, `Ceph`, `9P`):** VFS makes remote servers look like local folders!
- **POSIX Semantics & Storage Stacking:** Permissions (`rwx` + `setuid`/`setgid`/sticky bit), POSIX ACLs, extended attributes (`xattr`), advisory locking (`flock`/`fcntl`), **LVM**, **RAID** (0/1/5/6/10), and **full-disk encryption (`dm-crypt` / LUKS)** vs Android's **FBE** (`fscrypt`).

### 7.2 Hands-On Labs

#### Lab 7.1 — Write an `ext4` Superblock Parser From Scratch (`parse_ext4.c`) `[SAFE-RAM]`
- On your laptop (or in SweetOS RAM), create a 16 MiB image: `dd if=/dev/zero of=test.ext4 bs=1M count=16 && mkfs.ext4 test.ext4`.
- Open it raw in C, seek to byte offset **`1024`**, parse `struct ext4_super_block`:
  - Check magic `0xEF53` at offset `0x38`!
  - Decode `s_inodes_count`, `s_blocks_count_lo`, `s_log_block_size` (`block_size = 1024 << val`), `s_blocks_per_group`, `s_inodes_per_group`, `s_volume_name`, `s_feature_incompat` (check `EXT4_FEATURE_INCOMPAT_EXTENTS`).
- Compare every value against `dumpe2fs -h test.ext4`!
- **Stretch Challenge:** Follow Group Descriptor 0 -> inode table -> **Root Directory inode #2** -> read directory entries and list files inside `test.ext4` **without mounting it!**

#### Lab 7.2 — Loop-Mount + `overlayfs` Snapshot Sandbox in SweetOS `[SAFE-RAM]`
- Enabled on `sweetin`: `CONFIG_BLK_DEV_LOOP=y`, `CONFIG_EXT4_FS=y`, `CONFIG_OVERLAY_FS=y`!
- Attach a read-only `ext4` (or `lower/` dir) via `LOOP_SET_FD` (`ioctl` on `/dev/loop-control` -> `/dev/loop0`!).
- Mount `overlayfs` with `lowerdir=/lower,upperdir=/tmp/upper,workdir=/tmp/work` at `/merged`.
- Modify and delete files inside `/merged` -> inspect `/tmp/upper` to discover **whiteout character devices (`0:0`)** that record deletions without touching `lower`!

#### Lab 7.3 — Benchmark Storage: `tmpfs` vs Buffered I/O vs `fsync()` vs `O_DIRECT` `[SAFE-RAM]`
- Measure sequential read/write throughput (MiB/s) and 4 KiB random IOPS across:
  - `tmpfs` (pure RAM bandwidth!)
  - Loop `ext4` buffered write (page cache speed — misleadingly fast!)
  - Loop `ext4` with `fsync()` after every 4 KiB write (true UFS flush latency!)
  - `O_DIRECT` aligned 4 KiB read/write on a test file (with `posix_memalign`)
- **Failure Mode:** Do an unaligned `O_DIRECT` write -> observe `EINVAL` (`-22`)!

#### Lab 7.4 — Async I/O Event Loop: `poll` vs `epoll` (C10K Pattern) `[SAFE-RAM]`
- Build a single-threaded echo server handling 200 concurrent USB-NCM TCP connections using `epoll_create1(0)`, `epoll_ctl`, and ARM64 **`epoll_pwait(22)`** (remember: no `epoll_wait` syscall on ARM64!).
- Compare **level-triggered** vs **edge-triggered (`EPOLLET`)** with non-blocking sockets.
- **Failure Mode:** Use `EPOLLET` and only `read()` 10 bytes out of 100 arriving bytes -> watch your event loop **hang forever** waiting for the next edge!

#### Lab 7.5 — Build a Tiny In-Memory Filesystem / `VFS` Simulator in Pure C `[SAFE-RAM]`
- Write a 300-line standalone C program implementing `inode`, `dentry`, `super_block`, `file`, `open`, `read`, `write`, `mkdir`, `link`, `unlink`, and `stat`.
- Verify hard-link behavior: `open("a")`, `link("a", "b")`, `unlink("a")`, `unlink("b")` while still reading `"a"` via the open fd until `close()` frees the inode!

#### Lab 7.6 — Persistent Pocket Linux: Boot **Alpine Linux ARM64** From Your Own C PID 1! `[SAFE-RAM]`
- Download the official `alpine-minirootfs-*-aarch64.tar.gz` (~3.5 MiB!!).
- Format a microSD partition as `ext4` (or embed a tiny stripped rootfs inside `initramfs` for testing).
- Write `switch_root()` in your SweetOS C PID 1:
  - Keep USB CDC-NCM up (or let Alpine configure it).
  - Hand off to `/sbin/init` or drop straight into `/bin/sh` with `apk` package manager (`gcc`, `python3`, `vim`, `git`, `htop`, `strace`, `tcpdump`, `tmux` running natively on your Snapdragon 732G!).
- **Bonus:** Add a **boot menu trigger** — hold **Volume Up** (`gpio-keys`, `/dev/input/event2`) during SweetOS boot to drop into your pure-C rescue shell instead of `switch_root`ing to Alpine!

#### Lab 7.7 — Inspect Real UFS & Block Telemetry (`blk` / `dm-verity`) `[SAFE-RAM]`
- Read `/sys/block/sda/queue/scheduler`, `nr_requests`, `rotational` (`0` = flash!), `logical_block_size` (`4096`!).
- Compare `/proc/diskstats` before and after heavy reads.
- Check `/proc/mounts` under LineageOS to see how Android stacks `erofs`/`ext4`, `f2fs`, `dm-verity`, and `apex` loop mounts!

### 7.3 Mastery Checkpoints
- [ ] You parsed an `ext4` superblock byte-for-byte without `libext2fs` or `dumpe2fs`.
- [ ] You observed how `overlayfs` handles deletes via `0:0` whiteout nodes.
- [ ] You built a working `epoll_pwait` non-blocking server on ARM64.
- [ ] You can explain the difference between `tmpfs` speed, page-cache writes, `fsync()`, and `O_DIRECT`.
- [ ] You successfully switched root from your C PID 1 into a BusyBox or Alpine ARM64 rootfs (with volume-key rescue branch!).

---

## Phase 8 — Bare-Metal Display, Graphics, Input & Haptics (No Android, No X11)

- **Difficulty:** `[INTERMEDIATE -> ADVANCED]`
- **Estimated Time:** 5–7 sessions (10–18 hours)
- **Goal:** **Light up the 1080x2400 120 Hz OLED screen directly from pure C!** Render pixels, bitmap text, live graphs, a working VT100 terminal emulator, respond to multitouch fingers (`goodix_ts`), read Power/Volume buttons (`qpnp_pon`/`gpio-keys`), and fire crisp tactile clicks on the linear motor (`aw8624_haptic`) — with **zero Android, zero SurfaceFlinger, zero X11, zero Wayland!**

### 8.1 Core Theory

#### 1. DRM/KMS Architecture (Direct Rendering Manager / Kernel Mode Setting)
Your `sweetin` kernel has `CONFIG_DRM_MSM=y` exposing `/dev/dri/card0` (and `/dev/dri/renderD128` for GPU rendering).

```
  [Your C Pixel Buffer in RAM]  (DRM Dumb Buffer, mmap'd XRGB8888: 1080*2400*4 = 10.3 MiB!)
              |
              v
         [DRM FB ID]
              |
              v
           [Plane]   (Primary overlay — hardware can even composite multiple planes!)
              |
              v
           [CRTC]    (Scanout engine — Qualcomm DPU/MDSS timing generator)
              |
              v
         [Encoder]   (Converts pixel stream to DSI protocol)
              |
              v
        [Connector]  (/sys/class/drm/card0-DSI-1: connected!)
                     Modes: 1080x2400 @ 120 Hz  |  1080x2400 @ 60 Hz
              |
              v
   [AMOLED Panel: dsi_k6_38_0c_0a_fhd_dsc_video_display]
```

> **Note:** Remember to **verify `DRM_IOCTL_MODE_GETRESOURCES` and `atomic` vs legacy `setcrtc`** on `4.14` `msm_drm`! Some Qualcomm `4.14` SDE/DRM drivers require **atomic modesetting** (`DRM_CLIENT_CAP_ATOMIC` + `DRM_IOCTL_MODE_ATOMIC`) instead of legacy `DRM_IOCTL_MODE_SETCRTC`, or require setting backlight brightness via `/sys/class/backlight/panel0-backlight/brightness` (check actual sysfs path first!).

#### 2. Step-by-Step Pure-C DRM Dumb-Buffer Flow
1. `fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC)`
2. Call `DRM_IOCTL_SET_MASTER` (automatic if first opener!).
3. Call `DRM_IOCTL_MODE_GETRESOURCES` -> find `connectors[]`, `crtcs[]`, `encoders[]`.
4. Call `DRM_IOCTL_MODE_GETCONNECTOR` on each connector -> pick `DSI-1` (`connection == DRM_MODE_CONNECTED`), pick mode `1080x2400` @ 60 or 120 Hz!
5. Call `DRM_IOCTL_MODE_CREATE_DUMB` (`width=1080, height=2400, bpp=32`) -> returns `handle`, `pitch` (bytes per row — **always use `pitch`, NOT `width * 4`**, due to hardware stride alignment!), `size`.
6. Call `DRM_IOCTL_MODE_ADDFB` (or `ADDFB2` with `DRM_FORMAT_XRGB8888`) -> returns `fb_id`.
7. Call `DRM_IOCTL_MODE_MAP_DUMB` -> returns fake `offset` -> call `mmap(0, size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, offset)`!
8. **Draw pixels directly!** `pixel[y * (pitch / 4) + x] = 0x00FF8800;`
9. Call `DRM_IOCTL_MODE_SETCRTC` (or atomic commit!) binding `fb_id` -> `crtc_id` -> `connector_id` -> `mode`!
10. Write backlight brightness to `/sys/class/backlight/*/brightness` so the screen isn't pitch black!

#### 3. Double Buffering & VSync (`PAGE_FLIP` / `DRM_EVENT_FLIP_COMPLETE`)
- Drawing directly into the single active buffer causes **tearing** (top half = old frame, bottom half = new frame).
- Create **2 dumb buffers** (`fb[0]`, `fb[1]`). Draw into the hidden back buffer, request `DRM_IOCTL_MODE_PAGE_FLIP` with `DRM_MODE_PAGE_FLIP_EVENT`, `poll()` on `drm_fd` until VBlank flips it cleanly — **locked at 60.0 Hz (16.67 ms) or 120.0 Hz (8.33 ms) zero-tear!**

#### 4. Verified Input & Haptic Devices on `sweetin`
| Device Path | Kernel Name | Event Type | Use |
|---|---|---|---|
| `/dev/input/event0` | `qpnp_pon` | `EV_KEY` (`KEY_POWER`) | Power button |
| `/dev/input/event1` | `aw8624_haptic` | `EV_FF` (Force Feedback) | Real crisp linear vibration clicks! |
| `/dev/input/event2` | `gpio-keys` | `EV_KEY` (`KEY_VOLUMEUP`/`DOWN`) | Menu navigation / boot-mode selector |
| `/dev/input/event4` | `goodix_ts` | `EV_ABS` (`ABS_MT_SLOT`, `ABS_MT_POSITION_X/Y`, `ABS_MT_TRACKING_ID`) | 10-finger multitouch! |

Every event is a simple **24-byte struct** on 64-bit Linux (`struct input_event { struct timeval time; uint16_t type; uint16_t code; int32_t value; };`)!

#### 5. Backlight, Power & Adreno 618 GPU Overview
- Battery & charging telemetry lives in `/sys/class/power_supply/battery/` (`capacity`, `voltage_now`, `current_now`, `temp`, `status`).
- Display brightness lives in `/sys/class/backlight/*` (note: OLED panel brightness max may be `2047` or `4095` — always read `max_brightness`!).
- **Adreno 618 (`kgsl-3d0` at `0x05000000`):** Qualcomm's downstream `4.14` kernel uses `/dev/kgsl-3d0` (proprietary userspace GL/Vulkan blobs), whereas mainline Linux `6.x` uses open-source **MSM DRM + Freedreno/Turnip**! Keep rendering CPU-side on dumb buffers first — a Cortex-A76 Gold core easily fills 1080x2400 at 60–120 FPS in C with simple dirty-rect or NEON blitting!

### 8.B Beyond Your Phone — Universal Linux Graphics Stack & GPU Architecture
- **Full Linux Display Stack (Where Your Phase 8 Lab Sits!):**
  ```
  App (GTK/Qt/Game/Browser)
      -> Rendering API (OpenGL / Vulkan / Skia / Cairo)
      -> Mesa User-Space Driver (Freedreno / RADV / Iris / Zink)
      -> Window System Protocol (Wayland OR X11)
      -> Compositor (Sway / KWin / Mutter / SurfaceFlinger)
      -> GBM / EGL / dma-buf (zero-copy buffer sharing!)
      -> Kernel DRM/KMS (/dev/dri/card0, renderD128)
      -> Display Controller (DPU / Intel i915 / AMD DC) -> Glass!
  ```
- **X11 vs Wayland:** Why X11 was built in the 1980s (network-transparent, server draws, tearing/security flaws where any app reads all keystrokes!) vs **Wayland** (minimal IPC protocol, client renders into `dma-buf`/`memfd`, compositor guarantees "every frame is perfect", strict isolation!).
- **Immediate-Mode GPUs vs Mobile TBDR GPUs:** Desktop GPUs (NVIDIA/AMD) rasterize directly against VRAM; mobile GPUs (**Adreno**, Mali, Apple) use **Tile-Based Deferred Rendering (TBDR)** — chopping the screen into tiny tiles in fast on-chip SRAM to slash DRAM bandwidth and battery drain!
- **Universal Input Stack:** `evdev` -> **`libinput`** (gestures, palm rejection, acceleration) -> Compositor -> Toolkit (`xkbcommon` keymaps!).

### 8.2 Hands-On Labs

#### Lab 8.1 — Probe DRM Connectors, Backlight & Input Nodes First (Under LineageOS) `[CAUTION]`
- Read-only inspection before writing graphics code:
  ```bash
  ANDROID> su -c "ls -la /sys/class/backlight/ /sys/class/drm/ /sys/class/power_supply/"
  ANDROID> su -c "cat /sys/class/backlight/*/max_brightness /sys/class/backlight/*/brightness"
  ANDROID> su -c "getevent -lp /dev/input/event4 | head -n 40"
  ```
- Record the exact `ABS_MT_POSITION_X` and `ABS_MT_POSITION_Y` min/max values for `goodix_ts` (may match `0..1079` x `0..2399` or scaled!).
- **Important tip:** Under LineageOS, `SurfaceFlinger` holds DRM master, so test raw DRM rendering inside **SweetOS** (where *you* are the sole owner of `/dev/dri/card0`!) or `stop` SurfaceFlinger temporarily (not recommended — SweetOS is way cleaner!).

#### Lab 8.2 — Paint Your First Pixels on the 1080x2400 OLED (`drm_hello.c`) `[SAFE-RAM]`
- Compile a pure-C DRM dumb-buffer demo (zero `libdrm` dependency — just include `<drm/drm.h>` and `<drm/drm_mode.h>` structs!).
- Render an animated RGB plasma gradient + white border framing the exact screen edges (`x=0`, `x=1079`, `y=0`, `y=2399`).
- Print connector ID, CRTC ID, pitch, stride, exact chosen mode (60 Hz vs 120 Hz) to `sweetsh`/kmsg.
- **Failure Mode A:** Use `width * 4` instead of `pitch` -> watch diagonal tearing/skew if hardware pads stride!
- **Failure Mode B:** Forget to check `backlight/brightness` -> pixels scan out perfectly onto a 0-nit black OLED!
- **Verify:** You are staring at **your own C code painting pixels directly on smartphone glass with zero Android running!**

#### Lab 8.3 — Double-Buffered 60 Hz vs 120 Hz VBlank Measurement (`drm_flip.c`) `[SAFE-RAM]`
- Allocate 2 dumb buffers, draw a smooth vertical bar sweeping left-to-right.
- Measure actual frame interval via `cntvct_el0` across 300 flips at **60 Hz** (~16.67 ms ± <0.2 ms) and switch mode to **120 Hz** (~8.33 ms!).
- Compare tearing with **single-buffer** vs **double-buffer `PAGE_FLIP`**!
- **Stretch Challenge:** Measure CPU time to clear 10.3 MiB using scalar `uint32_t` loop vs `uint64_t` vs **ARM64 NEON (`vst1q_u32`)**!

#### Lab 8.4 — Bitmap Font Renderer + On-Screen Console (`fb_console.c`) `[SAFE-RAM]`
- Embed an 8x16 VGA bitmap font (`256 * 16 = 4096` bytes `const uint8_t font8x16[4096]`).
- Scale cleanly by `2x` (`16x32` pixels -> **67 columns x 75 rows** on 1080x2400 — super crisp and readable!).
- Implement a ring-buffer scrolling text console supporting `\n`, `\r`, `\b`, `\t`, and **16 ANSI colors** (`\x1b[31m`, `\x1b[1;32m`, `\x1b[2J`, `\x1b[H`, cursor positioning)!
- **Milestone:** Redirect SweetOS PID 1 boot logs + kernel `dmesg` **directly onto the phone's OLED screen**! Your phone now looks like a real bare-metal Linux hacker terminal!

#### Lab 8.5 — Multitouch Paint & Button Event Visualizer (`touch_lab.c`) `[SAFE-RAM]`
- Open `/dev/input/event4` (`goodix_ts`), `event0` (`qpnp_pon`), `event2` (`gpio-keys`).
- Parse `EV_ABS` Type-B multitouch protocol (`ABS_MT_SLOT`, `ABS_MT_TRACKING_ID`, `ABS_MT_POSITION_X/Y`, `SYN_REPORT`).
- Draw a colored crosshair + trail + coordinates for **every simultaneous finger** (test all 10 fingers!).
- Show live pressed state of Power, Vol+, and Vol-.
- **Bonus:** Add a virtual **on-screen QWERTY touch keyboard** connected straight to a pty/shell — now your standalone OS doesn't even need a USB cable to type commands!

#### Lab 8.6 — Trigger Real Linear Haptics (`aw8624_haptic`) `[SAFE-RAM]`
- Open `/dev/input/event1` (or check sysfs `/sys/class/leds/vibrator` / `ff_upload`).
- Send `EVIOCSFF` (`struct ff_effect` with `FF_RUMBLE` or `FF_CONSTANT`) and write `EV_FF` event to trigger crisp 10–30 ms clicks!
- Wire a 12 ms haptic tick to every touch-keyboard keypress or menu button press!

#### Lab 8.7 — Build a Real-Time On-Device OS Monitor (`sweettop`) `[SAFE-RAM]`
- Combine Phases 5, 6, 8 into a gorgeous 60 FPS OLED dashboard:
  - 8 per-core CPU utilization bars (distinguish 6 Silver vs 2 Gold!) + live MHz
  - Rolling thermal graph (`CPU`, `GPU`, `battery`)
  - RAM + `zram` bar chart
  - Live IRQ/s & USB NCM Rx/Tx throughput
  - Volume Up/Down cycles pages (`CPU` | `MEM` | `IRQ` | `DMESG` | `NET`); Power sleeps/wakes backlight!

#### Lab 8.8 — Pure-C Software 3D / Raycaster / Game Demo (Optional Fun Lab!) `[SAFE-RAM]`
- Port **Snake**, **Conway's Game of Life** (touch to paint cells!), or a **Wolfenstein-style raycaster / spinning 3D cube** directly onto `/dev/dri/card0` at 120 FPS using pure C + fixed-point math!

### 8.3 Mastery Checkpoints
- [ ] Your pure-C program lights up `/dev/dri/card0` and draws zero-tear double-buffered frames at 60/120 Hz.
- [ ] You understand `pitch`/stride, `XRGB8888`, CRTC/Plane/Encoder/Connector, and VBlank flipping.
- [ ] Your bitmap font & ANSI console displays real SweetOS boot logs directly on the OLED.
- [ ] You decoded Linux Type-B multitouch (`ABS_MT_SLOT`) and triggered real `aw8624` haptics.

---

## Phase 9 — Linux Networking Stack, Raw Sockets, Netlink & Qualcomm Radio Architecture

- **Difficulty:** `[INTERMEDIATE -> ADVANCED]`
- **Estimated Time:** 3–4 sessions (6–10 hours)
- **Goal:** Peel back the entire Linux network stack from NIC driver (`usb0`) -> `sk_buff` -> L2 Ethernet -> ARP/IPv4 -> TCP/UDP -> socket buffer -> userspace. Talk **Netlink** directly without `libnl`, share your Arch laptop's internet with SweetOS via NAT, and understand why Wi-Fi & cellular on Qualcomm SoCs require remote processors (QMI/QRTR/IPA).

### 9.1 Core Theory

#### 1. Packet Journey Through Linux (`net/core/dev.c` -> `net/ipv4/`)
```
  [USB-C cable] -> a600000.dwc3 IRQ -> cdc_ncm/f_ncm -> allocates `struct sk_buff`
      -> NAPI poll (`NET_RX_SOFTIRQ`)
      -> `netif_receive_skb()` -> packet taps (`AF_PACKET` / tcpdump sees it here!)
      -> Netfilter `PREROUTING` hook (iptables / nftables)
      -> Routing decision (`ip_route_input`) -> local delivery OR forwarding (`ip_forward`)
      -> Netfilter `INPUT` hook
      -> Transport layer (`tcp_v4_rcv` / `udp_rcv` — checksum, seq/ack, state machine)
      -> Socket receive queue (`sk_receive_queue`) -> wakes blocked `read()` / `epoll_pwait()`!
```
- **Why `struct sk_buff` is genius:** Instead of copying a packet every time a layer adds/strips headers (`Ethernet` -> `IP` -> `TCP`), `sk_buff` keeps `head`, `data`, `tail`, and `end` pointers — pushing/pulling a header is just **pointer arithmetic**!

#### 2. Raw Netlink (`AF_NETLINK`, `NETLINK_ROUTE`)
- `ip addr`, `ip link`, and `ip route` don't use magic syscalls — they send structured TLV messages (`nlmsghdr` + `ifinfomsg`/`ifaddrmsg`/`rtmsg` + `rtattr`) over a **Netlink socket** (`socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE)`).
- Netlink also drives **`NETLINK_KOBJECT_UEVENT`** — that's how Android's `ueventd` and Linux's `udev` receive live hotplug events when you plug in a USB cable, headset, or SD card!

#### 3. Why Wi-Fi and Cellular Don't "Just Work" in Bare SweetOS (Yet)
- On a PC, Wi-Fi is a PCIe card whose driver loads firmware from `/lib/firmware` and exposes `wlan0`.
- On Snapdragon 732G (`SDMMAGPIE`), radio subsystems are **separate ARM/Hexagon co-processors** running Qualcomm proprietary firmware stored in `/vendor/firmware_mnt` (`modem` `/dev/block/sde52`, `dsp` `/dev/block/sde48`):
  - **MSS (Modem Subsystem):** Cellular LTE, SMS, voice, GPS
  - **WCNSS / WLAN (`qca_cld3`):** Talks over **SNOC/ICNSS** + **QRTR** (Qualcomm IPC Router) + **QMI** (Qualcomm MSM Interface)
  - **ADSP / SLPI / CDSP:** Audio, sensors, compute DSPs
  - **IPA (IP Accelerator):** Hardware packet offload engine
- Bringing up Wi-Fi in SweetOS requires: (1) firmware files from `modem`/`vendor`, (2) `service_locator` / `rmtfs` / `pd-mapper` / `qrtr-ns` (or using **reverse USB tethering / NAT** over `usb0` first, which works immediately at ~200+ Mbps!).

### 9.B Beyond Your Phone — Universal Networking Fundamentals
- **Layers & Core Protocols (OSI vs TCP/IP):** L2 Ethernet/Wi-Fi (MAC, VLAN, switches, STP), L3 IPv4/IPv6 (CIDR subnets, routing tables, BGP/OSPF intuition, ICMP, MTU & fragmentation/PMTU), L4 TCP/UDP/QUIC (handshake, flow control, **congestion control: Reno vs CUBIC vs BBR**!), L7 DNS, DHCP, HTTP/1.1 -> HTTP/2 (multiplexing) -> HTTP/3 (QUIC over UDP), **TLS 1.3** (handshake, X.509 certs, why wrong RTC clock breaks TLS!).
- **Stateful NAT & Firewalls:** Connection tracking (`conntrack`), `SNAT`/`DNAT`/`MASQUERADE`, `iptables` vs modern **`nftables`**.
- **PCIe NICs vs SoC Remoteproc Radios:** Compare a standard Ethernet/Wi-Fi card on your Arch laptop (PCIe + firmware blob loaded by kernel directly) against a phone's integrated modem/DSP co-processors (`QMI`/`QRTR`).
- **Compare Live on Arch Laptop:** Run `ss -tulpn`, `ip route`, `ip neigh`, and `sudo tcpdump -i <iface>` to see the exact same `sk_buff` / Netlink stack at work on x86-64!

### 9.2 Hands-On Labs

#### Lab 9.1 — Give SweetOS Real Internet Over USB-C (NAT / IP Forwarding) `[SAFE-RAM]`
- On your **Arch laptop** (replace `<ext>` with your Wi-Fi/Ethernet iface, `<usb>` with phone's NCM iface):
  ```bash
  HOST> sudo sysctl -w net.ipv4.ip_forward=1
  HOST> sudo iptables -t nat -A POSTROUTING -s 10.0.0.0/24 -o <ext> -j MASQUERADE
  HOST> sudo iptables -A FORWARD -i <usb> -o <ext> -j ACCEPT
  HOST> sudo iptables -A FORWARD -i <ext> -o <usb> -m state --state ESTABLISHED,RELATED -j ACCEPT
  ```
- Inside **SweetOS** (using `ip` or your Netlink lab below): add default route `via 10.0.0.2 dev usb0` and `/etc/resolv.conf` (`nameserver 1.1.1.1`).
- Run a DNS query & HTTP GET (or `apk update` inside Phase 7 Alpine!) straight from your custom phone OS!

#### Lab 9.2 — Write a Zero-Dependency Packet Sniffer (`sweetdump.c`) `[SAFE-RAM]`
- Open `socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL))`.
- Parse raw bytes straight from the wire:
  - Ethernet header (14B): dst MAC, src MAC, EtherType (`0x0800` IPv4, `0x0806` ARP, `0x86DD` IPv6)
  - IPv4 header (`ihl * 4` B): src IP, dst IP, TTL, protocol (`1` ICMP, `6` TCP, `17` UDP)
  - TCP header: src/dst port, seq, ack, flags (`SYN`, `ACK`, `FIN`, `RST`, `PSH`)
  - UDP header + ICMP Echo!
- Capture your own `ping 10.0.0.1` and `nc 10.0.0.1 1337` TCP 3-way handshake!
- **Stretch Challenge:** Craft and send a **raw ARP reply** or **raw ICMP Echo** manually (including computing the RFC 1071 16-bit one's-complement checksum!).

#### Lab 9.3 — Write Your Own Mini `ip addr` + Hotplug `uevent` Listener via Raw Netlink `[SAFE-RAM]`
- Part A (`NETLINK_ROUTE`): Send `RTM_GETLINK` and `RTM_GETADDR` (`NLM_F_REQUEST | NLM_F_DUMP`), parse `NLMSG_DONE`, `IFLA_IFNAME`, `IFLA_MTU`, `IFA_ADDRESS` -> print interfaces & IPs with **zero `iproute2` / `libnl`**.
- Part B (`NETLINK_KOBJECT_UEVENT`): Bind multicast group `1`, print every raw hotplug event string (`ACTION=change`, `DEVPATH=...`, `SUBSYSTEM=power_supply`, ...) live when you plug/unplug USB or touch battery state!

#### Lab 9.4 — Unix Domain Sockets + File Descriptor Passing (`SCM_RIGHTS`) `[SAFE-RAM]`
- Create an `AF_UNIX` `socketpair()`.
- Parent opens `/dev/kmsg` (or `/dev/dri/card0`!) and **transfers the live open file descriptor** to a sandboxed child process using `sendmsg()` / `recvmsg()` with `SCM_RIGHTS`!
- Child writes to the received fd *even though child has no filesystem access to `/dev/kmsg`*!
- **Aha moment:** This exact mechanism is how Android, Wayland compositors, Chrome sandboxes, and privilege-separated daemons pass GPU buffers (`dma-buf`) and sockets securely!

#### Lab 9.5 — Measure TCP Congestion & Throughput Over USB-C (`ncm_iperf.c`) `[SAFE-RAM]`
- Write a 60-line C sink/source sender over `usb0` measuring real MiB/s with `SO_SNDBUF`/`SO_RCVBUF` sizes `16K`, `64K`, `256K`, `1M`, `4M` and `TCP_NODELAY` on vs off!
- Inspect `/proc/net/tcp`, `/proc/net/snmp`, and `ss -ti` (compare `cwnd`, `rtt`, retransmits!).

#### Lab 9.6 — Explore Qualcomm Heterogeneous Co-Processor IPC (`Remoteproc`, `RPMSG`, `Glink`, `SMEM`, `QMI`/`QRTR`) `[CAUTION]`
- **How Linux (HLOS) actually talks to modem/ADSP/SLPI/CDSP on Snapdragon:**
  - **`Remoteproc`:** Boots/restarts co-processor ELF firmware images from `/vendor/firmware_mnt` and tracks crash recovery (Subsystem Restart / SSR!).
  - **`SMEM`:** Shared Memory region mapped between AP (ARM64) and co-processors for boot metadata & IPC rings.
  - **`Glink` / `RPMSG`:** Message-passing transport channels built on top of shared memory + mailbox doorbell interrupts (`IPCC`/`APCS`).
  - **`QRTR` / `QMI`:** Qualcomm IPC Router (`AF_QIPCRTR` socket!) + typed RPC messages (`QMI`) used by Wi-Fi, modem, sensors, and charging services!
- **Read-only inspection on LineageOS:**
  ```bash
  ANDROID> su -c "ls -la /sys/class/remoteproc/ /sys/kernel/boot_* 2>/dev/null"
  ANDROID> su -c "cat /sys/class/remoteproc/*/name /sys/class/remoteproc/*/state 2>/dev/null"
  ANDROID> su -c "ls -la /dev/smd* /dev/rpmsg* /dev/glink* /dev/diag /dev/wwan* /dev/ipa* 2>/dev/null"
  ```
- Map out which co-processors power your phone's modem, Wi-Fi, audio DSP, and sensors — and trace the full stack (`App/Daemon -> QRTR/QMI -> Glink/RPMSG -> SMEM + Mailbox IRQ -> Co-Processor`)!

#### Lab 9.7 — WLAN / Wi-Fi Deep Dive (`802.11`, `cfg80211`, `nl80211`, `qca_cld3` vs `ath10k`) `[INTERMEDIATE -> ADVANCED]` `[SAFE-RAM]`
- **1. `802.11` fundamentals (why Wi-Fi is way messier than Ethernet!):**
  - Half-duplex shared air medium (collisions, `CSMA/CA`, `RTS`/`CTS`, acks & retries!), channels (2.4 / 5 / 6 GHz), bandwidth (20/40/80/160 MHz), `MIMO` / spatial streams, signal attenuation & rate adaptation.
  - Connection state machine: **Passive/Active Scan (`Beacon` / `Probe Req` + `Resp`) -> `Authentication` -> `Association` -> WPA2/WPA3 4-Way Handshake (`EAPOL` derives `PTK`/`GTK`!) -> Data frames!**
  - Frame classes: **Management** (Beacon/Probe/Auth/Assoc/Deauth), **Control** (ACK/RTS/CTS), **Data** (your IP packets!).
- **2. The Linux Wi-Fi software stack (connects straight back to Lab 9.3 Netlink!):**
  ```
    wpa_supplicant / hostapd / iw / NetworkManager
                      |
                      v  (Generic Netlink: `nl80211`!)
                  cfg80211          (unified config API & regulatory domain)
                 /        \
           mac80211        FullMAC driver (firmware runs 802.11 MLME/state machine!)
         (SoftMAC: host      e.g. qca_cld3 (downstream), brcmfmac
          runs MLME!)
           e.g. ath10k/ath11k/mt76
                      |
                      v
             net_device (`wlan0`) -> sk_buff -> TCP/IP stack!
  ```
- **3. Qualcomm WLAN reality (`sweetin` downstream vs mainline):**
  - Downstream Android `4.14`: **`qca_cld3`** (integrated WCN radio over `SNOC`/`ICNSS` + `QMI`/`QRTR` + closed firmware).
  - Upstream mainline Linux `6.x`: **`ath10k` / `ath11k` / `ath12k`** (`QMI` + `SNOC`/`MHI`/`PCIe` + open host driver!).
- **4. Hands-on mini-labs:**
  - **Live probe on `sweetin`:**
    ```bash
    ANDROID> su -c "dmesg | grep -iE 'wlan|qca|wcn|icnss|cfg80211' | head -n 50"
    ANDROID> su -c "ls -la /sys/class/net/wlan0 /sys/class/ieee80211/"
    ANDROID> su -c "iw dev 2>/dev/null || cat /proc/net/wireless"
    ```
  - **Pure-C `nl80211` query tool (`my_iw.c`):** Open `socket(AF_NETLINK, SOCK_RAW, NETLINK_GENERIC)`, resolve `"nl80211"` family ID (`CTRL_CMD_GETFAMILY`), send `NL80211_CMD_GET_INTERFACE` / `NL80211_CMD_GET_STATION` -> print `wlan0` name, MAC, freq, and live RSSI signal strength **without `iw`!**
  - **Frame capture (bonus on Arch laptop):** Check `iw list` for `monitor` mode; dissect a real `Beacon` frame's Information Elements (`SSID`, supported rates, RSN/WPA2)!
  - *(Advanced tie-in with Phase 16)*: Research what daemons & firmware files are needed to bring up **`wlan0` inside Alpine / postmarketOS** on `sweetin` (`qca_cld3` vs mainline `ath10k`!).

#### Lab 9.8 — Virtual Networking Playground (`veth`, `bridge`, `dummy`, `TUN`, `WireGuard` & Multi-IF Wi-Fi) `[SAFE-RAM]`
*(All verified `=y` in `sweetin`'s prebuilt `4.14` `running.config` — zero custom kernel needed!)*
- **`veth` + `bridge` (`br0`) mini-LAN:** Wire 2–3 isolated network namespaces (`netns`) into `br0` using `veth` pairs (`10.99.0.2`, `.3`, `.4`), optionally bridge `usb0` in so your Arch laptop can `ping` straight into the phone's virtual LAN, and sniff packets crossing `br0` with Lab 9.2 `sweetdump`! *(Feeds straight into Phase 13 `sweetbox`!)*
- **`dummy0` unbreakable local IP:** Assign `192.0.2.1/32` to `dummy0` (routing/service tests that stay UP even when USB & Wi-Fi drop).
- **`/dev/net/tun` mini ICMP responder (`tun_ping.c`):** Open `CONFIG_TUN=y` `/dev/net/tun`, read raw IPv4 packets in pure C, swap src/dst, flip `ICMP` echo request (`type=8`) -> reply (`type=0`), recompute checksum, and `write()` back — **`ping 10.8.0.2` answered byte-by-byte by your own C code!** *(Teaser for Appendix G.4 full TCP/IP stack!)*
- **Bonus `WireGuard` + multi-IF Wi-Fi (`qca_cld3`):** Test encrypted phone <-> laptop `wg0` tunnel (`CONFIG_WIREGUARD=y`, preview of Lab 16.7 pocket server!) and inspect `iw list` supported virtual Wi-Fi interface combinations (`STA` + `AP` / `P2P` sharing one physical radio!).

### 9.3 Mastery Checkpoints
- [ ] You routed real internet traffic from Arch through USB-C NAT into SweetOS.
- [ ] Your raw `AF_PACKET` sniffer decoded a TCP 3-way handshake without `libpcap`.
- [ ] You queried interfaces & hotplug events directly over Netlink without `libnl`.
- [ ] You passed an open fd across processes with `SCM_RIGHTS` and understand why Wayland/Android rely on it.

---

## Phase 10 — Building Your Own `sweet` Linux Kernel (`4.14.x`) From Source

- **Difficulty:** `[ADVANCED]`
- **Estimated Time:** 4–6 sessions (10–16 hours)
- **Goal:** Cross the threshold from **"custom userspace OS"** to **"true kernel developer!"** Clone the actual `4.14` `sweet` kernel source matching your phone, compile it cleanly on your Arch laptop (**~10–25 min full build, ~3–6 GiB disk, seconds incremental with `ccache`**), unlock every powerful kernel subsystem that's currently turned off, and boot *your own* compiled kernel safely in RAM via `fastboot boot`!

### 10.1 Core Theory

#### 1. Critical Toolchain Discovery (Do NOT Skip!)
Look back at `/proc/version` from your live phone:
```
Linux version 4.14.357-openela-dvstrg-kns-g7a173ea96171 (devestrog@archlinux)
(Android (7284624, based on r416183b) clang version 12.0.5, LLD 12.0.5)
```
- **Why this matters:** Your laptop has host `clang 23.1.5`. Linux **`4.14`** was written in 2017–2024; brand-new Clang 23 turns old warnings into errors (`-Werror=unused-but-set-variable`, `-Wstrict-prototypes`, `-Warray-bounds`, removed flags, stricter inline asm).
- **Clean fix:** Download a pinned prebuilt **Android Clang (r416183b / Clang 12.0.5)** or Neutron/ZyC/AOSP Clang 12–14 tarball (~600 MB–1.2 GB — totally fits in your 84 GiB free disk!) alongside `aarch64-linux-gnu-` binutils (only needed if `LLVM_IAS=0` / older 4.14 trees!).
- Notice it was literally compiled on **`devestrog@archlinux`** — so Arch Linux is proven 100% compatible!

#### 2. Finding the Matching Kernel Source Tree
- Search GitHub for the exact running kernel or LineageOS `sweet` 4.14 kernel:
  - `LineageOS/android_kernel_xiaomi_sm6150` (branch matching `lineage-23.2` or `lineage-22.2` / `lineage-21` — always match your running Android/vendor dtbo expectations!)
  - Or OpenELA/custom `sweet` kernel trees referencing `dvstrg` / `4.14.357-openela`!
  - Always clone **shallow** to save disk & time: `git clone --depth=1 -b <branch> <url> ~/sweet-os/kernel-src`.
- Keep your golden baseline config saved: `~/sweet-os/kernel-ref/running.config` (copied straight from `/proc/config.gz`!).

#### 3. Exact Kernel Config Upgrades to Unlock! (Compare Running vs Your Custom Build)

| Config Option | Current Prebuilt | Your Custom Kernel | Why You Want It! |
|---|---|---|---|
| `CONFIG_DEVTMPFS` + `CONFIG_DEVTMPFS_MOUNT` | `n` | **`y`** | Auto-populates `/dev` (after you've mastered doing it manually in Phase 3!) |
| `CONFIG_USB_CONFIGFS_ACM` | `n` | **`y`** | Native USB CDC-ACM serial console `/dev/ttyGS0` (`picocom /dev/ttyACM0`)! |
| `CONFIG_DRM_FBDEV_EMULATION` | `n` | **`y`** | Legacy `/dev/fb0` emulation on top of DRM |
| `CONFIG_FRAMEBUFFER_CONSOLE` + `CONFIG_VT` + `CONFIG_FONTS` | `n` | **`y`** | **Real Linux boot logs & Tux penguin + interactive TTY directly on the OLED!** |
| `CONFIG_KPROBES` + `CONFIG_KRETPROBES` | `n` | **`y`** | Dynamic instrumentation of *any* kernel function at runtime (Phase 12!) |
| `CONFIG_FUNCTION_TRACER` + `CONFIG_FUNCTION_GRAPH_TRACER` + `CONFIG_DYNAMIC_FTRACE` | `n` | **`y`** | Full ftrace call-graph tracing across kernel functions! |
| `CONFIG_DEBUG_FS` | `n` | **`y`** | Exposes `/sys/kernel/debug` (clocks, regulators, `gpio`, `dri`, `tracing`, `kprobes`!) |
| `CONFIG_PID_NS` + `CONFIG_IPC_NS` + `CONFIG_USER_NS` | `n` | **`y`** | Full Linux **containers** from scratch (Docker-level isolation in Phase 13!) |
| `CONFIG_LOCALVERSION` | `"-dvstrg-..."` | `"-sweetlab-v1"` | Instantly prove `uname -r` is YOUR kernel! |
| `CONFIG_DEBUG_INFO` | `y` | `y` | Enables `llvm-addr2line` panic-to-source-line decoding (keep `vmlinux`!) |
| `CONFIG_PROVE_LOCKING` / `CONFIG_LOCKDEP` | `n` | *(separate debug build)* | Catches deadlocks before they happen (adds overhead — separate `.config`!) |
| `CONFIG_KASAN` | `n` | *(optional debug build)* | Kernel AddressSanitizer — catches UAF & out-of-bounds bugs! (Note: bloats Image + RAM; check ABL boot size limit!) |

#### 4. Out-of-Tree Builds (`O=`) & `ccache`
Never pollute `kernel-src/` with build objects! Always build with:
```bash
HOST> export ARCH=arm64 SUBARCH=arm64
HOST> export PATH="$HOME/sweet-os/tc/clang-r416183b/bin:$PATH"
HOST> make -C ~/sweet-os/kernel-src O=~/sweet-os/kernel-out \
      CC="ccache clang" LD=ld.lld AR=llvm-ar NM=llvm-nm \
      OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
      CLANG_TRIPLE=aarch64-linux-gnu- \
      CROSS_COMPILE=aarch64-linux-gnu- \
      -j4 Image.gz dtbs
```
*(Adjust `LLVM=1` / `LLVM_IAS=1` / `CROSS_COMPILE_ARM32=` depending on whether the 4.14 tree has backported LLVM fixes and `COMPAT_VDSO`!)*

> **Disk & RAM note on 7.5 GiB laptop:** `-j4` is ideal (matches 4 threads). If linking `vmlinux` with LTO (`CONFIG_LTO_CLANG`) ever hits OOM, **disable `CONFIG_LTO_CLANG` and `CONFIG_THINLTO`** for your learning builds — non-LTO builds are also *3x faster* to link and much easier to debug!

#### 5. The Golden Boot Loop
1. First build **zero source edits** using your saved `running.config` (or matching `sweet_defconfig`) -> verify it boots cleanly with SweetOS AND/OR LineageOS!
2. Only *after* a verified baseline build, flip config options **in small batches** (2–3 flags at a time!) so when something fails to boot, you know *immediately* which flag broke it.
3. Pack `out/arch/arm64/boot/Image.gz` + `dtb.img` + your SweetOS `initramfs.cpio.gz` into `test-custom-kernel.img` with `mkbootimg` and run:
   ```bash
   FASTBOOT> fastboot boot ~/sweet-os/out/test-custom-kernel.img
   ```
4. **Always save `vmlinux`** (`~/sweet-os/kernel-out/vmlinux`) for each booted kernel — you need its symbols for `llvm-addr2line` and `llvm-objdump` whenever decoding a crash!

### 10.B Beyond Your Phone — OS Kernel Architecture Taxonomy
- **Three Classic Kernel Designs (Know the Trade-offs!):**
  - **Monolithic (`Linux`, `FreeBSD`):** Scheduler, VFS, networking, and drivers share one EL1 address space — blazing fast, *one driver bug can panic the whole machine*.
  - **Microkernel (`seL4`, `MINIX 3`, `QNX`, `Fuchsia/Zircon`):** Only IPC, scheduling, and minimal MM run privileged; filesystems/drivers/net run as isolated user processes — safer & verifiable, higher IPC overhead.
  - **Hybrid (`Windows NT`, `XNU` macOS/iOS):** Microkernel roots + selected subsystems mapped in kernel space for speed.
- **Linux's Two Sacred ABI Rules:**
  1. **Userspace syscall/proc ABI:** *"We do not break userspace"* — a static 2005 binary still runs on Linux `6.x`!
  2. **Internal kernel API:** **Zero stability guarantee** — drivers must live in-tree or recompile for every kernel version (which is why out-of-tree Android vendor forks drift horribly!).
- **How `Kbuild` & `Kconfig` Scale to 35M+ Lines:** Recursive `obj-$(CONFIG_FOO) += foo.o`, dependency DAGs, LTS maintenance (2–6 years), **Linux `4.14` -> `6.x` evolution**: `io_uring`, `folios`, `maple_tree`, `EEVDF`, `BTF`/`CO-RE`, `Rust for Linux`.

### 10.2 Hands-On Labs

#### Lab 10.1 — Reproducible Baseline Build (Zero Edits) `[SAFE-RAM]`
- Clone `sweet` 4.14 kernel tree (`--depth=1`), fetch matching Clang 12 prebuilt, set up `ccache -M 5G`.
- Start from `vendor/sweet_defconfig` (or `sdmmagpie`/`sweet` defconfig in `arch/arm64/configs/`). Compare its diff against `running.config` using `diff -u`!
- Compile `Image.gz` + `dtbs`. Time the full build with `time` and save `vmlinux`.
- Package with SweetOS `initramfs` and `fastboot boot`!
- **Verify:** `uname -a` over `sweetsh` shows **your host username, build timestamp, and `-sweetlab-v1`!**

#### Lab 10.2 — Modify the Linux Kernel Source Directly (Your First Kernel Patch!) `[SAFE-RAM]`
- Edit `init/main.c` inside `start_kernel()` (right after `pr_notice("%s", linux_banner);`):
  ```c
  pr_emerg("*********************************************\n");
  pr_emerg("HELLO FROM MY CUSTOM SWEET KERNEL! PID=%d\n", task_pid_nr(current));
  pr_emerg("*********************************************\n");
  ```
- Rebuild **incrementally** (watch `ccache` + make rebuild only `main.o` and relink `vmlinux` in ~20–60 seconds!).
- Boot via `fastboot boot` -> see your own message at timestamp `[0.000000]` in `dmesg` / `ramoops`!

#### Lab 10.3 — Add a Brand-New Custom Linux Syscall! (`sys_sweet_hello`) `[SAFE-RAM]`
- Wire up a new ARM64 syscall in `include/uapi/asm-generic/unistd.h` (bump `__NR_syscalls` by 1!), `include/linux/syscalls.h`, and implement `SYSCALL_DEFINE2(sweet_info, char __user *, buf, size_t, len)` in `kernel/sys.c` (using `copy_to_user()` safely!).
- Call it from your freestanding C program using `svc #0` with the new `x8` number!
- **Failure Mode:** Return an unchecked pointer copy without `copy_to_user()` (on ARM64 with `CONFIG_ARM64_PAN=y`, direct dereference of a user pointer from EL1 **immediately faults**!) — prove hardware PAN protection firsthand!

#### Lab 10.4 — Turn On the Developer Superpowers (`kprobes`, `ftrace`, `debugfs`, `ACM`, `PID_NS`, `fbcon`) `[SAFE-RAM]`
- Enable the config flags from the table above **one logical group at a time**:
  1. Group A: `CONFIG_DEBUG_FS` + `CONFIG_KPROBES` + `CONFIG_KRETPROBES` + `CONFIG_FUNCTION_TRACER` + `CONFIG_DYNAMIC_FTRACE`
  2. Group B: `CONFIG_PID_NS` + `CONFIG_IPC_NS` + `CONFIG_USER_NS` + `CONFIG_CGROUP_PIDS`
  3. Group C: `CONFIG_USB_CONFIGFS_ACM` (test serial console over `/dev/ttyGS0` -> `/dev/ttyACM0`!)
  4. Group D: `CONFIG_DRM_FBDEV_EMULATION` + `CONFIG_FRAMEBUFFER_CONSOLE` + `CONFIG_VT` + `CONFIG_FONT_8x16` + `CONFIG_DEVTMPFS`
     *(Note: check whether Qualcomm's downstream `sde_drm` cleanly exposes fbdev emulation — if it doesn't, keep using your awesome Phase 8 direct DRM console! Learning why downstream vendor drivers differ from mainline is itself a huge lesson!)*
- Save your clean minimal delta with `make savedefconfig` -> commit `sweetlab_defconfig` to git!

#### Lab 10.5 — `git bisect` Simulation & Intentional Boot-Break Debugging `[SAFE-RAM]`
- Commit 3–4 tiny harmless patches plus 1 deliberately broken patch (e.g., wrong config flag or early `BUG_ON(1)`).
- Practice diagnosing the boot failure via `ramoops` + `llvm-addr2line -e vmlinux <PC>` (and learn how `git bisect` finds a regression across 1000 commits in 10 builds!).

#### Lab 10.6 — Understanding Kernel `4.14` vs Mainline `6.x`
- Compare `arch/arm64/configs/sweet_defconfig` vs upstream `sm7150` DTS in modern Linux `6.x`!
- List 5 major things that changed between `4.14` (2017) and `6.12+`: `io_uring`, BTF/CO-RE eBPF, `EEVDF` scheduler (replaced CFS!), `maple_tree` VMAs, `Rust for Linux`, `foliomap`/`folios`, **removal of out-of-tree Android vendor hacks**.

### 10.C Upstream & Qualcomm Patch-Review Workflow (`checkpatch.pl` & `Gerrit`) *(BSP Career Drill)*
- **Every Qualcomm / Android / LineageOS kernel team uses `Git` + `Gerrit`:**
  - Unlike GitHub PRs (branches), **Gerrit reviews one commit at a time**, tracked by a **`Change-Id: I...`** trailer generated by Gerrit's `commit-msg` hook!
  - Pushing a revision: `git commit --amend` -> `git push origin HEAD:refs/for/<branch>` (creates Patchset 2!).
- **Linux mailing-list style (upstream):**
  - Run `./scripts/checkpatch.pl --strict` on every commit/patch!
  - Generate patches cleanly with `git format-patch -1` and check maintainers with `./scripts/get_maintainer.pl <file>`.
- **Mini-drill:** Practice running `checkpatch.pl` on your Lab 10.2 `init/main.c` edit and writing a crisp commit message explaining *why* (not just *what*)!

### 10.3 Mastery Checkpoints
- [ ] You compiled a working `4.14` `sweet` kernel locally on your Arch laptop with `ccache` + Clang 12.
- [ ] `uname -a` confirms your custom version string on real hardware.
- [ ] You wrote, compiled, and called your own custom ARM64 syscall (`svc #0`).
- [ ] You decoded a kernel panic address straight to `file.c:line` using `vmlinux` + `llvm-addr2line`.
- [ ] Your custom kernel has `kprobes`, `ftrace`, `debugfs`, and `PID_NS`/`USER_NS` enabled (ready for Phases 11–13!).

---

## Phase 11 — Writing Real Linux Kernel Modules & Hardware Drivers

- **Difficulty:** `[ADVANCED]`
- **Estimated Time:** 5–7 sessions (10–18 hours)
- **Goal:** Write real kernel-space C code executing at **EL1**! Master loadable kernel modules (`.ko`), character devices, `/proc` and `sysfs` interfaces, kernel locking, `platform_driver` + Device Tree binding, threaded interrupts, MMIO register reads, DMA basics, and kernel oops decoding.

### 11.1 Core Theory

#### 1. Userspace vs Kernel Space Rules (New Survival Instincts!)
| Aspect | Userspace (EL0) | Kernel Space (EL1) |
|---|---|---|
| Crash effect | `SIGSEGV`, process dies, OS fine | **Oops or Kernel Panic — whole phone reboots!** |
| Standard library | `libc` (`printf`, `malloc`, `open`) | **NONE!** Use `printk`, `kmalloc`/`kzalloc`/`vmalloc`, `kfree` |
| Floating point | Free to use | **FORBIDDEN** (unless `kernel_neon_begin()` / `end()`) |
| Stack size | ~8 MiB auto-growing | **Fixed 16 KiB on ARM64!** Never allocate big arrays on stack! |
| Pointers | Only your VA space | Kernel VA + untrusted `__user` pointers (ALWAYS `copy_to_user`/`copy_from_user`!) |
| Memory errors | Often caught at exit | **Memory leaks stay leaked until reboot!** |
| Concurrency | Opt-in (`pthread`) | **Always concurrent** (8 cores + preemption + IRQs!) |

#### 2. Loadable Kernel Modules (`.ko`) & `MODVERSIONS`
- Remember `CONFIG_MODULES=y`, `CONFIG_MODULE_UNLOAD=y`, `CONFIG_MODVERSIONS=y`, and **NO `CONFIG_MODULE_SIG`** on `sweetin`!
- A `.ko` is just a relocatable ELF object (`ET_REL`) linked dynamically into the running kernel's `vmalloc` space by `SYS_finit_module (273)` / `insmod`!
- **`MODVERSIONS` rule:** Kernel exports symbols with a CRC checksum computed from struct definitions (`Module.symvers`). So compile out-of-tree `.ko` modules **against the exact `kernel-out/` build tree** of the kernel currently booted on the phone!
- Inside `init_module`, **you own every resource cleanup** — if `module_init()` returns `-ENOMEM` halfway through, undo everything registered so far, and in `module_exit()` undo everything in reverse order so `rmmod` leaves zero dangling pointers or leaks!

#### 3. Linux Device Model (`platform_driver` + Device Tree)
- How a real ARM SoC driver binds to hardware:
  1. DTS node says `compatible = "sweetlab,demo-dev"; reg = <...>; interrupts = <...>;`.
  2. Driver defines `static const struct of_device_id demo_of_match[] = { { .compatible = "sweetlab,demo-dev" }, { } };`
  3. On match, Linux calls your `probe(struct platform_device *pdev)`!
  4. Inside `probe()`, prefer **`devm_*`** managed helpers (`devm_kzalloc`, `devm_ioremap_resource`, `devm_request_threaded_irq`) so unbind/failure auto-cleans!

#### 4. Synchronization Context Cheatsheet (Memorize!)
- **Can sleep?** (process context, syscall, mutex, workqueue, threaded IRQ) -> Use **`mutex_lock()`**, `kmalloc(..., GFP_KERNEL)`.
- **Cannot sleep?** (hard IRQ handler, softirq, holding a spinlock, preemption disabled) -> Use **`spin_lock_irqsave()`**, `kmalloc(..., GFP_ATOMIC)`.
- **Sleeping inside a spinlock or hard IRQ = instant bug (`scheduling while atomic`!)** — `CONFIG_DEBUG_ATOMIC_SLEEP` catches this!

### 11.B Beyond Your Phone — Universal Linux Device Driver Model
- **Three Classic Driver Classes:**
  1. **Character (`char`):** Byte streams (`/dev/tty*`, `/dev/input/*`, `/dev/dri/*`, `/dev/lirc0`, `/dev/sweetring`).
  2. **Block (`block`):** Fixed-sector random access + page cache (`/dev/sda`, `/dev/nvme0n1`, `/dev/mmcblk0`).
  3. **Network (`net_device`):** No `/dev/` node! Packet-oriented (`eth0`, `usb0`, `wlan0`, `wg0`).
- **Bus Diversity:** `platform_driver` (SoC fixed MMIO, probed via DT/ACPI) vs **PCIe** (`pci_driver`, vendor:device IDs) vs **USB** (`usb_driver`) vs **I2C/SPI** (`i2c_driver`/`spi_driver`).
- **DMA & Cache Coherency (Huge Real-World Topic!):** CPUs cache RAM, devices DMA straight into DRAM! Compare **coherent/consistent DMA** (`dma_alloc_coherent`, uncached or hardware-coherent) vs **streaming DMA** (`dma_map_single` + explicit `sync_for_cpu`/`sync_for_device` cache flush/invalidate!).
- **Power Management:** System suspend (`S3`/s2idle/deep), **runtime PM** (auto-gating idle peripherals), clock/regulator frameworks, `devfreq`.

### 11.2 Hands-On Labs

#### Lab 11.1 — Your First Kernel Module (`hello_lkm.c`) `[SAFE-RAM]`
- Implement `module_init()`, `module_exit()`, `MODULE_LICENSE("GPL")`, plus a `module_param(count, int, 0644)` parameter!
- Build out-of-tree with a clean 6-line `Makefile`:
  ```makefile
  obj-m += hello_lkm.o
  KDIR ?= $(HOME)/sweet-os/kernel-out
  all:
  	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=arm64 CC=clang LD=ld.lld modules
  ```
- Push over `sweetsh` / `adb`, load with `insmod hello_lkm.ko count=5`, read `dmesg`, inspect `/sys/module/hello_lkm/parameters/count`, `cat /proc/modules`, then unload cleanly with `rmmod hello_lkm`!
- **Verify:** Notice you don't even need to reboot the phone to iterate on kernel code anymore — edit -> compile (1 second!) -> `rmmod` -> `insmod`!
- **Failure Mode:** Change `MODULE_LICENSE` or omit it -> observe **kernel taint flag** (`dmesg` warns `loading out-of-tree module taints kernel` / `Proprietary module` blocks `EXPORT_SYMBOL_GPL` symbols!).

#### Lab 11.2 — Real Character Device With Ring Buffer, Blocking I/O & `ioctl` (`/dev/sweetring`) `[SAFE-RAM]`
- Allocate a major/minor (`alloc_chrdev_region`), register `cdev` + `class_create` + `device_create` (auto-appears in `/dev/sweetring` with `devtmpfs`!).
- Implement a **thread-safe 4 KiB circular ring buffer** protected by a `mutex` + `wait_queue_head_t`!
- Implement `file_operations`:
  - `.open`, `.release`
  - `.read` (blocks on `wait_event_interruptible` when empty, handles `O_NONBLOCK` -> `-EAGAIN`, uses `copy_to_user`!)
  - `.write` (copies from user with `copy_from_user`, wakes blocked readers with `wake_up_interruptible`!)
  - `.poll` (`poll_wait` so `epoll_pwait` works on your device!)
  - `.unlocked_ioctl` (custom commands: `SWEET_IOC_CLEAR`, `SWEET_IOC_GET_STATS`, `SWEET_IOC_SET_SIZE`)
- Test with a userspace C multi-threaded producer/consumer + `epoll`!
- **Failure Mode:** Intentionally call `rmmod` while a reader is sleeping in `read()` — learn why `cdev->owner = THIS_MODULE` prevents the kernel from unloading code currently in use (`EBUSY`)!

#### Lab 11.3 — `/proc/sweetstats` (`seq_file`) & `/sys/kernel/sweetlab/` (`kobject`) `[SAFE-RAM]`
- Expose internal stats (total bytes, reads, writes, max occupancy, per-CPU hit counts using `DEFINE_PER_CPU`!) via:
  - `proc_create()` + `single_open()` / `seq_file` (handles pagination cleanly when output > 4 KiB!)
  - A custom `sysfs` `kobject` attribute group with `show()` and `store()` callbacks (strictly 1 value per file!).

#### Lab 11.4 — Workqueues, High-Resolution Timers (`hrtimer`) & Kernel Threads (`kthread`) `[SAFE-RAM]`
- Spawn a `kthread_run()` background worker polling battery temperature or CPU cycles every 1 second until `kthread_should_stop()`!
- Arm an `hrtimer` firing every **1 ms (1000 Hz)**, histogram its actual wakeup jitter using `ktime_get_ns()` inside your module, and expose the min/avg/p99/max latency histogram via `/proc/sweetjitter`!
- Compare jitter while idle vs under 8-core CPU load!

#### Lab 11.5 — Read-Only Hardware MMIO Driver & `platform_driver` Probe `[CAUTION]`
- Write a `platform_driver` matched against a harmless read-only node you add in a test **DT overlay / DTS edit** (e.g., reading a SoC ID / timer counter or `reserved-memory` / custom `virtual-sensor` node — **never write unknown Qualcomm peripheral registers!**).
- Map a safe read-only register (like `CNTVCT` via `arch_timer` or a safe virtual `dma_alloc_coherent` test buffer!) and verify `ioremap`/`readl` semantics vs normal cached loads.
- Inspect `/sys/bus/platform/devices/` and `/sys/bus/platform/drivers/` to see the match!

#### Lab 11.6 — Break the Kernel On Purpose & Decode the Oops Like a Pro! `[SAFE-RAM]`
- Inside an `ioctl` command on `/dev/sweetring`, trigger 3 classic kernel bugs *one at a time* (with `CONFIG_PANIC_TIMEOUT=5` + `ramoops` ready!):
  1. **NULL pointer dereference** in EL1 (`Unable to handle kernel NULL pointer dereference at virtual address 00000000`)
  2. **Sleeping while atomic** (hold a `spin_lock()` and call `msleep(10)`!)
  3. **Use-after-free** (free a `kmalloc` buffer, write to it — see `CONFIG_SLUB_DEBUG` / `KASAN` catch it!)
- After auto-reboot to LineageOS, pull `/sys/fs/pstore/console-ramoops-0`, extract the crashing `pc`, `lr`, and Call trace, and run:
  ```bash
  HOST> llvm-addr2line -e ~/sweet-os/kernel-out/vmlinux -f -i <offset>
  # For module addresses: subtract module load base!
  HOST> llvm-objdump -d -S hello_lkm.ko | grep -A 20 "<func>:"
  ```
- **Note on KASLR:** Remember `CONFIG_RANDOMIZE_BASE=y` shifts the kernel's virtual load address on every boot! Subtract `_text` / base offset (printed in the oops or `/proc/kallsyms`) to recover the unrandomized symbol offset!

#### Lab 11.7 — Wait-Free Per-CPU Counter vs Atomic vs Spinlock Benchmark in Kernel Space `[SAFE-RAM]`
- Inside a test module, run 8 `kthread`s pinned to CPUs 0–7 incrementing a counter 10M times each using:
  1. `spin_lock()`
  2. `atomic64_inc()`
  3. `this_cpu_inc()` (per-CPU variable, summed on read!)
- Measure total nanoseconds with `ktime_get_ns()` -> witness why every hot path in Linux (`net`, `vmstat`, `rcu`) uses **per-CPU variables**!

#### Lab 11.8 — Write Your Own Mini Virtual Wi-Fi Driver (`sweetwifi0`) + `mac80211_hwsim` + `ath10k` Walk `[ADVANCED]` `[SAFE-RAM]`
- **Reality check:** You don't need NDA Qualcomm register docs to master Linux Wi-Fi driver architecture! Build the **exact same skeleton** real FullMAC drivers use:
- **Part A — Build `sweetwifi.ko` (~200 lines of C, pure virtual FullMAC driver!):**
  - Allocate a wireless device with **`wiphy_new_nm(&sweetwifi_cfg_ops, ...)`** + `wiphy_register()` (register bands `2.4 GHz` / `5 GHz`, channels, supported modes `NL80211_IFTYPE_STATION`!).
  - Allocate a matching **`net_device`** (`alloc_netdev` + `register_netdev` + `net_device_ops`: `.ndo_open`, `.ndo_stop`, `.ndo_start_xmit`) and link `wdev->wiphy`!
  - Implement minimal `cfg80211_ops` callbacks:
    - `.scan`: queue a `delayed_work` that reports fake networks (e.g. `"SweetLab-5G"`, `"QualcommDemo-2G"`) via **`cfg80211_inform_bss()`** and finishes with **`cfg80211_scan_done()`**!
    - `.connect` / `.disconnect`: call **`cfg80211_connect_result()`** / `cfg80211_disconnected()` and log to `dmesg`!
    - `.ndo_start_xmit`: count TX packets/bytes, inspect Ethernet/IP headers, and `dev_kfree_skb(skb)`!
  - **Verify:** Load `insmod sweetwifi.ko` -> run `iw dev sweetwifi0 scan` -> **see `"SweetLab-5G"` come straight out of YOUR kernel module!**
- **Part B — `mac80211_hwsim` (virtual real 802.11 radios!):**
  - Enable `CONFIG_MAC80211_HWSIM=m` (on Phase 10 kernel or Arch laptop!), load `modprobe mac80211_hwsim radios=2` -> run real **`hostapd`** (AP on `wlan0`) + **`wpa_supplicant`** (Station on `wlan1`) + **`tcpdump`** on the virtual monitor interface to watch a **real WPA2 4-way handshake** frame-by-frame with zero RF hardware!
- **Part C — Read a Real Qualcomm Wi-Fi Driver (`ath10k` / `ath11k`):**
  - Browse upstream `drivers/net/wireless/ath/ath10k/` (or `ath11k/`): map `mac.c` (ops), `wmi.c` (firmware commands), `htt_rx.c` (RX descriptor rings), `qmi.c` (firmware handshake), and `snoc.c` (integrated Snapdragon bus) directly onto the concepts you built in Parts A & B! *(Huge Qualcomm Bangalore WLAN-team advantage!)*

### 11.C `PCIe` & `MHI` Bus Overview + Coherent vs Streaming DMA *(BSP Career Drill)*
- **Two buses huge in Qualcomm Bangalore BSP JDs:**
  - **`PCIe`:** High-speed serial lanes connecting external modems, Wi-Fi 6/7 chips, NVMe SSDs, and GPUs. Drivers match `pci_device_id` (Vendor:Device ID), map BAR registers (`pci_iomap`), enable bus-mastering DMA, and handle **MSI/MSI-X** message-signaled interrupts!
  - **`MHI` (Modem Host Interface):** Qualcomm's protocol running *over PCIe* to let a Linux host boot, configure, exchange control channels, and DMA-stream packets with a Snapdragon 5G modem/SDX chip!
- **Coherent vs Streaming DMA (classic kernel interview question!):**
  - **`dma_alloc_coherent()`:** Allocates long-lived shared ring buffers (both CPU & device see writes consistently; uncached or HW-coherent — ideal for descriptor rings!).
  - **`dma_map_single()` / `dma_unmap_single()`:** Maps an existing `kmalloc` buffer for a **one-shot transfer** (faster cached RAM — driver *must* call `dma_sync_single_for_device()` before DMA and `dma_sync_single_for_cpu()` after, so stale CPU cache lines don't corrupt data!).

### 11.3 Mastery Checkpoints
- [ ] You wrote, loaded, used, and cleanly unloaded a real `.ko` char device with blocking `read`, `poll`, and `ioctl`.
- [ ] You built `/proc` (`seq_file`) and `sysfs` (`kobject`) interfaces with zero leaks on `rmmod`.
- [ ] You measured real `hrtimer` latency jitter on Snapdragon 732G and compared `spin_lock` vs `atomic64` vs `this_cpu_inc`.
- [ ] You decoded an actual kernel oops straight from `ramoops` back to the exact line of C source code!

---

## Phase 12 — Tracing, Profiling, Kernel Debugging & Raw eBPF on `4.14`

- **Difficulty:** `[ADVANCED -> EXPERT]`
- **Estimated Time:** 4–6 sessions (8–14 hours)
- **Goal:** Gain X-ray vision into a running Linux kernel — zero printf recompiles! Master `tracefs` (1,188 built-in trace events on `sweetin`!), `ftrace`, `kprobes`/`kretprobes`, `uprobes`, `perf_events`, **raw eBPF bytecode via `syscall(280)`** (no `libbpf` crutches!), and kernel sanitizer hunting (`LOCKDEP`/`KASAN`).

### 12.1 Core Theory

#### 1. The Linux Tracing Stack on `sweetin`
- **Already available even on prebuilt kernel (`4.14.357`):**
  - `tracefs` at `/sys/kernel/tracing` with **1,188 static tracepoints** (`raw_syscalls:sys_enter`, `sched:sched_switch`, `irq:*`, `exception:*`, `initcall:*`, `cpuhp:*`, `task:*`, `perf_trace_counters:*`)
  - `uprobes` (`CONFIG_UPROBES=y` — dynamically trace ANY userspace function!)
  - `perf_events` (`CONFIG_PERF_EVENTS=y` — hardware PMU counters!)
  - **eBPF + ARM64 JIT** (`CONFIG_BPF_SYSCALL=y`, `CONFIG_BPF_JIT=y`, `CONFIG_HAVE_EBPF_JIT=y`)!
- **Unlocked by your Phase 10 custom kernel:**
  - `kprobes` & `kretprobes` (hook *any* kernel function entry/return dynamically!)
  - `function` & `function_graph` tracers (live indented call trees with exact microsecond durations!)
  - `debugfs` at `/sys/kernel/debug`

#### 2. eBPF on Linux `4.14` (Pure Fundamentals — No CO-RE Magic!)
- Modern Linux `5.8+`/`6.x` uses BTF + CO-RE + `libbpf` + ringbuf.
- **`4.14` eBPF strips away all the magic** — perfect for truly understanding the VM!
  - eBPF is a **64-bit RISC virtual machine** inside the kernel: 11 registers (`r0`–`r10`, where `r10` is read-only frame pointer), 512-byte stack, fixed 8-byte instructions (`struct bpf_insn { u8 code; u8 dst:4; u8 src:4; s16 off; s32 imm; }`).
  - Before executing, the **in-kernel BPF verifier** mathematically proves:
    - No infinite loops / backward jumps (in 4.14: strict DAG!)
    - No out-of-bounds stack or map reads
    - No uninitialized register reads
    - No raw kernel pointer leaks to userspace!
  - After passing the verifier, **`CONFIG_BPF_JIT=y`** compiles those 8-byte BPF instructions into **native ARM64 machine code**!
  - Userspace loads programs and reads **BPF Maps** (`BPF_MAP_TYPE_HASH`, `BPF_MAP_TYPE_ARRAY`) via **`SYS_bpf = 280`**!

### 12.B Beyond Your Phone — Modern Observability & Modern eBPF (`5.x`/`6.x`)
- **Modern eBPF Beyond `4.14`:** Once you understand raw `4.14` `SYS_bpf(280)`, know what modern Linux servers run in production: **`BTF`** (compact type info) + **`CO-RE`** (Compile Once, Run Everywhere — no kernel headers on target!), **`libbpf`**, **`BPF_MAP_TYPE_RINGBUF`**, **`XDP`** (drop/forward millions of packets/sec *before* `sk_buff` allocation!), `tc`, `cgroup`/`sockops` BPF, **`BPF_LSM`**, and **`bpftrace`** one-liners!
- **Universal Performance Engineering Methodology:**
  - **Brendan Gregg's USE Method** (Utilization, Saturation, Errors for every resource: CPU, RAM, disk, net).
  - **RED Method** (Rate, Errors, Duration for services).
  - **Flame Graphs:** Turn sampled stack traces into instant visual bottleneck maps!
  - **Classic Debuggers:** `gdb` + `KGDB`/`qemu -s -S` (source-level kernel breakpoints!), `strace` (syscalls), `ltrace` (library calls), `valgrind` / ASan / UBSan / TSan.

### 12.2 Hands-On Labs

#### Lab 12.1 — Trace Real System Activity With `tracefs` (Zero Code Needed!) `[SAFE-RAM]`
- Enable `raw_syscalls:sys_enter` filtered to a single PID (`set_event_pid`):
  ```bash
  SWEETOS> cd /sys/kernel/tracing
  SWEETOS> echo 0 > tracing_on; echo > trace
  SWEETOS> echo $$ > set_event_pid
  SWEETOS> echo 1 > events/raw_syscalls/sys_enter/enable
  SWEETOS> echo 1 > tracing_on
  SWEETOS> ls /tmp
  SWEETOS> echo 0 > tracing_on
  SWEETOS> cat trace | head -n 40
  ```
- Also trace `sched:sched_switch` + `irq:irq_handler_entry` + `cpuhp:*`!
- Use **`trace_marker`** from C (`write(marker_fd, "MY_FRAME_START", 14)`) to correlate your userspace code with exact kernel scheduling events!

#### Lab 12.2 — `function_graph` Tracer (Phase 10 Kernel) `[SAFE-RAM]`
- Set `current_tracer` to `function_graph`, `set_graph_function` to `vfs_read` or `do_sys_open`.
- Watch the entire **indented kernel call tree** with microsecond latency per function!
  *(You'll learn more reading 50 lines of `function_graph` output than 50 pages of textbook!)*

#### Lab 12.3 — Write a `kprobe` + `kretprobe` Syscall Latency Tracer LKM (`kprobe_open.c`) `[SAFE-RAM]`
- Register a `kretprobe` on `do_sys_open` (or `sys_openat`).
- In `entry_handler`, stash `ktime_get_ns()` in `ri->data`.
- In `handler` (return!), compute elapsed nanoseconds, read filename safely from `pt_regs->regs[1]`, and record into a lock-free ring/log!
- **Verify:** Open a file from `sweetsh` -> see the exact kernel latency in nanoseconds!

#### Lab 12.4 — Hand-Assemble Raw eBPF Bytecode in Pure C (`bpf_raw.c`) `[ADVANCED]` `[SAFE-RAM]`
- Build a **BPF Map** (`BPF_MAP_TYPE_ARRAY`, key=`u32`, value=`u64`, max_entries=`16`) via `syscall(SYS_bpf, BPF_MAP_CREATE, ...)`.
- Hand-write an array of `struct bpf_insn` (~12 instructions!) that:
  1. Loads `key = 0` on BPF stack `[r10 - 4]`
  2. Calls helper `BPF_FUNC_map_lookup_elem (1)` with `r1 = map_fd`, `r2 = r10 - 4`
  3. Checks `if r0 == 0 goto exit` (**required by verifier!**)
  4. Atomically increments `*(u64 *)r0 += 1` (`BPF_STX | BPF_XADD | BPF_DW`)!
  5. Returns `0` (`r0 = 0; exit`).
- Load with `BPF_PROG_LOAD` (`BPF_PROG_TYPE_SOCKET_FILTER`), pass a big `log_buf` so you can read the **kernel verifier's step-by-step symbolic execution trace**!
- Attach to a loopback `AF_INET` UDP socket via `setsockopt(SO_ATTACH_BPF)`!
- Send 100 UDP packets -> read map key `0` via `BPF_MAP_LOOKUP_ELEM` -> **prints `100`!**
- **Failure Mode:** Remove the `if r0 == 0 goto exit` null check -> **watch the verifier reject your program** and print the exact register-state proof explaining why!
- **Expert Bonus:** Also inspect a `BPF_PROG_TYPE_TRACEPOINT` or `BPF_PROG_TYPE_KPROBE` program (note `4.14` kprobe BPF requires matching `LINUX_VERSION_CODE`!). And read `/proc/sys/net/core/bpf_jit_enable` (`= 2` dumps the actual **JIT-compiled ARM64 opcodes** to `dmesg` -> disassemble them with `llvm-objdump`!).

#### Lab 12.5 — Build a Minimal Hardware PMU Profiler (`mini_perf.c`) `[SAFE-RAM]`
- Call `SYS_perf_event_open` (verify exact number in `asm-generic/unistd.h` -> `241`!) measuring:
  - `PERF_COUNT_HW_CPU_CYCLES`
  - `PERF_COUNT_HW_INSTRUCTIONS` -> compute real **IPC** (Instructions Per Cycle!)
  - `PERF_COUNT_HW_CACHE_MISSES`
  - `PERF_COUNT_HW_BRANCH_MISSES`
- Wrap around your Phase 5 pointer-chasing benchmark (expect terrible IPC & huge cache misses!) vs a sequential NEON sum (expect IPC > 2.0 on Gold core `0x804`!).

#### Lab 12.6 — Hunt a Real Race With `LOCKDEP` & a UAF With `KASAN` (Optional Debug Kernel) `[SAFE-RAM]`
- Build a separate `debug-kernel-out/` with `CONFIG_PROVE_LOCKING=y` (and try `CONFIG_DEBUG_ATOMIC_SLEEP=y`).
- Intentionally write a module with an **AB-BA lock-order inversion** (Thread 1 locks A then B; Thread 2 locks B then A — doesn't even have to actually deadlock!).
- Watch **`LOCKDEP` prove the potential deadlock mathematically** in `dmesg` on the very first run!

### 12.C `crash` / `vmcore` RAM-Dump Analysis & `JTAG` / `Trace32` Concepts *(BSP Career Drill)*
- **Beyond `ramoops` — how Qualcomm debugs catastrophic crashes in production:**
  - **`ramoops`** gives you the last text `dmesg` lines (~2 MiB).
  - **Full RAM dump (`vmcore` / Qualcomm crashdump):** Captures *all 6 GiB of DRAM + CPU registers* into files (on dev boards via EDL/Sahara/QPST)! Opened with the Linux **`crash`** utility (`crash vmlinux vmcore`) -> inspect *every* task stack (`bt`), `dmesg` (`log`), slab caches (`kmem`), mutex owners, and raw structs (`struct task_struct <addr>`) **post-mortem**!
- **Hardware Debugging (`JTAG` / `Lauterbach Trace32`):**
  - Works even when Linux is **completely dead, hung with IRQs off, or stuck in `PBL`/`XBL` before `ramoops` exists!**
  - Plugs into physical chip debug pins -> halts any CPU core, reads/writes registers & physical RAM, sets hardware watchpoints, single-steps assembly, and reads live trace buffers!
- **Drill:** Walk through one of your Phase 11 `ramoops` oops logs using the exact `crash`-style mental checklist: *faulting `pc`/`lr` -> `ESR`/`FAR` -> `Call trace` -> struct state -> lock held?*

### 12.3 Mastery Checkpoints
- [ ] You can trace any process's syscalls and scheduling events via `/sys/kernel/tracing`.
- [ ] You wrote a `kretprobe` measuring exact kernel function duration in nanoseconds.
- [ ] You loaded hand-assembled eBPF bytecode via `SYS_bpf(280)`, passed the verifier, and broke the verifier on purpose.
- [ ] You dumped ARM64 JIT output of an eBPF program (`bpf_jit_enable=2`).
- [ ] You measured real IPC, branch misses, and cache misses on Kryo 470 using `perf_event_open`.

---

## Phase 13 — Containers, Namespaces, Security, Exploit Defenses & Verified Boot

- **Difficulty:** `[ADVANCED -> EXPERT]`
- **Estimated Time:** 4–6 sessions (8–14 hours)
- **Goal:** Build your own **Docker-like container runtime in ~300 lines of C**, sandbox processes with `seccomp-bpf`, understand Linux capabilities and SELinux policies (`magiskpolicy`, `avc: denied`), study ARM64 hardware security mitigations **defensively**, and understand how Android Verified Boot (AVB), `dm-verity`, and KernelSU Next actually operate under the hood!

### 13.1 Core Theory

#### 1. What a "Container" Actually Is (Spoiler: Zero VMs!)
A Linux container is just a normal process configured with 3 kernel primitives:
1. **Namespaces** (what you can *see*):
   - `CLONE_NEWUTS` — own hostname (`sweetin`: `y`)
   - `CLONE_NEWNET` — own IP addresses, routes, sockets (`sweetin`: `y`)
   - `CLONE_NEWNS` — own mount table (`pivot_root` + `overlayfs`)
   - `CLONE_NEWPID` — own PID 1 tree (Phase 10 kernel: `y`!)
   - `CLONE_NEWIPC` — own System V IPC / POSIX message queues (Phase 10 kernel: `y`!)
   - `CLONE_NEWUSER` — unprivileged UID 0 inside container mapped to UID 10000 outside! (Phase 10 kernel: `y`!)
   - `CLONE_NEWCGROUP` — own cgroup root view
2. **Cgroups** (how much you can *use*): CPU shares/quota, memory hard cap (`memory.limit_in_bytes` -> triggers OOM inside container!), PID limit (`pids.max`).
3. **Security isolation:** Drop **Capabilities** (`PR_CAPBSET_DROP`), `PR_SET_NO_NEW_PRIVS`, **`seccomp-bpf`** syscall allowlist, `SELinux` label!

#### 2. ARM64 & Linux `4.14` Kernel Security Mitigations (Verified Active on `sweetin`!)
- **`CONFIG_RANDOMIZE_BASE=y` (KASLR):** Randomizes kernel virtual base address on every boot.
- **`CONFIG_ARM64_PAN=y` (Privileged Access Never):** Hardware bit preventing EL1 from dereferencing EL0 user pointers directly — blocks classic null/ret2usr exploits!
- **`CONFIG_ARM64_UAO=y` (User Access Override):** Tightens `set_fs()` / `uaccess` boundaries.
- **`CONFIG_HARDEN_BRANCH_PREDICTOR=y`:** Mitigates Spectre v2 cross-process branch-target injection.
- **`CONFIG_CC_STACKPROTECTOR=y`:** Canary value checked before function return to catch stack buffer overflows.
- **PXN / UXN page table bits:** Kernel cannot execute user pages; user cannot execute kernel pages.
- **What `4.14` lacks vs modern `6.x`:** Hardware **PAN/BTI/PAC** (Pointer Authentication, ARMv8.3+), **MTE** (Memory Tagging, ARMv8.5+), **KCFI** / Clang fine-grained CFI (depending on build).

#### 3. Android Security Stack: AVB, `dm-verity`, SELinux & KernelSU
- **AVB (`vbmeta` `/dev/block/sde10`):** Chains cryptographic signatures from hardware root of trust (`orange` = unlocked bootloader, user-accepted!).
- **`dm-verity` (`CONFIG_DM_VERITY=y`):** Merkle hash tree verifying every 4 KiB block read from read-only partitions (`system`/`vendor`) in real time!
- **SELinux (`Enforcing` on LineageOS):** Mandatory Access Control (MAC). Even `uid=0` root cannot do anything not explicitly allowed by a `(source_type, target_type, class, permission)` TE rule!
- **KernelSU (`CONFIG_KSU=y`):** Instead of patching `ramdisk` like Magisk, KernelSU runs inside the **kernel** itself — hooking `execve`/`faccessat`/`stat`/`setresuid` (or kprobe/tracepoint/manual hooks) to grant `u:r:ksu:s0` root strictly to allowlisted apps (e.g., `adb shell` / Termux!).

### 13.B Beyond Your Phone — Universal OS Security & Virtualization Topics
- **Access Control Models:** Classic **DAC** (Unix `rwx`, UID/GID) vs **MAC** — **SELinux** (label-based, RHEL/Fedora/Android), **AppArmor** (path-based, Ubuntu/Debian), **Capabilities** (splitting god-mode `root` into fine-grained powers like `CAP_NET_BIND_SERVICE`!), and **landlock / OpenBSD `pledge`/`unveil`**.
- **Hardware Security Comparison:**
  - **x86-64:** Rings 0–3, `SMAP`/`SMEP` (mirrors ARM64 `PAN`/`PXN`!), `CET` shadow stacks, `TPM 2.0`, `Intel SGX` / `AMD SEV`.
  - **ARM64:** `EL0–EL3`, `PAN`/`PXN`/`UAO`, **`PAC`** (Pointer Auth), **`BTI`** (Branch Target ID), **`MTE`** (Memory Tagging), `TrustZone`.
  - **Side Channels:** **Spectre** (speculative execution leak) & **Meltdown** (`KPTI` / `UNMAP_KERNEL_AT_EL0`).
- **Containers vs Virtual Machines (Don't Confuse Them!):**
  - **Containers:** Share the host kernel (fast, ~ms start, smaller isolation boundary).
  - **VMs / Hypervisors:** Separate guest kernel via **Type 1** (ESXi, Xen, Hyper-V) or **Type 2 / Kernel-integrated** (**KVM**, VirtualBox, QEMU), hardware traps (`Intel VT-x` / `AMD-V` / `ARM EL2` Stage-2 paging), **microVMs** (**Firecracker** — powers serverless clouds!).

### 13.2 Hands-On Labs

#### Lab 13.1 — Build Your Own Container Runtime in C (`sweetbox.c`) `[SAFE-RAM]`
- Using `clone()` with `CLONE_NEWUTS | CLONE_NEWNS | CLONE_NEWPID | CLONE_NEWNET | CLONE_NEWIPC` (with Phase 10 kernel):
  - Set hostname `"sweetbox"`.
  - Stack `overlayfs` over a read-only Alpine rootfs -> `pivot_root()` into it!
  - Mount fresh `/proc` inside container (PID inside shows **`1`**!).
  - Create a **`veth` pair** bridging the container's isolated network namespace (`10.20.0.2`) to the host (`10.20.0.1`)!
  - Attach a cgroup memory limit (e.g., `64 MiB`) — run a program inside allocating 128 MiB -> watch the **container-scoped OOM killer** kill it without touching the rest of SweetOS!
- **Bonus:** Drop every Linux capability except `CAP_NET_BIND_SERVICE`!

#### Lab 13.2 — Write a Strict `seccomp-bpf` Syscall Sandbox (`sandbox.c`) `[SAFE-RAM]`
- Use `prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0)` + `prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog)` with classic BPF (`struct sock_filter`)!
- Verify `arch == AUDIT_ARCH_AARCH64 (0xC00000B7)` first! (Classic security rule: prevent ABI confusion!)
- Allow **ONLY**: `read (63)`, `write (64)`, `exit_group (94)`, `fstat (80)`, `brk (214)`.
- Return `SECCOMP_RET_KILL_PROCESS` (or `SECCOMP_RET_ERRNO | EPERM`) for everything else!
- **Verify:** Calling `openat(56)` or `socket(198)` inside the sandbox gets instantly blocked / killed with `SIGSYS`!
- **Stretch Challenge:** Run `sweetsh` plugins inside a `seccomp` sandbox receiving their input/output fds via Phase 9 **`SCM_RIGHTS`**!

#### Lab 13.3 — Inspect & Decode SELinux Policy Live (Under LineageOS) `[CAUTION]`
- Read-only exploration of how `Enforcing` SELinux protects Android:
  ```bash
  ANDROID> id -Z
  ANDROID> su -c "id -Z"
  ANDROID> ps -AZ | head -n 30
  ANDROID> su -c "dmesg | grep 'avc: denied' | tail -n 20"
  ANDROID> su -c "ls -Z /dev/block/by-name/boot /system/bin/su /data/local/tmp"
  ```
- Inspect `magiskpolicy` bundled inside `/home/pk/sweet-flash/sweet-kernel-dvstrg-kns-v23.2-signed.zip` (`tools/magiskpolicy --help`) — understand TE rule syntax: `allow <src> <tgt> <class> { <perms> };`!
- **Experiment:** Try reading `/sys/fs/pstore` as `u:r:shell:s0` vs `u:r:ksu:s0` -> find the exact `avc: denied` audit line in `dmesg`!

#### Lab 13.4 — Defensive Audit of Classic Kernel/C Vulnerability Classes (In Your Own Code!) `[SAFE-RAM]`
- Inside a test userspace binary AND/OR your Phase 11 lab module (never touching real Android data):
  1. Stack buffer overflow -> observe `CONFIG_CC_STACKPROTECTOR` (`*** stack smashing detected ***` / `__stack_chk_fail`) catching it!
  2. Integer overflow in `size = count * elem_size` -> `kmalloc(size)` allocates too small! Fix with `kmalloc_array()` / `__builtin_mul_overflow()`.
  3. **TOCTOU** (Time-of-Check to Time-of-Use) double-fetch race across a user pointer! Explain why kernel code must copy structs from `__user` *once* into a kernel stack/heap copy before validating!
  4. Verify `ARM64_PAN` and `KASLR` in action (compare `/proc/kallsyms` `_text` address across two reboots!).

### 13.C `pKVM` — Android Protected KVM *(BSP Career Drill)*
- **Why Qualcomm & Google invest heavily in `pKVM` (modern Android 13–16+):**
  - In normal KVM, the host Linux kernel (EL1) can read *all* guest VM memory — so if Linux gets rooted/exploited, every VM is compromised.
  - **`pKVM` (Protected KVM)** shrinks the trusted code down to a **tiny verified hypervisor at `EL2`** that protects confidential guest VMs (*Android Virtualization Framework / Microdroid*!) **even from a compromised host Linux kernel!**
  - Uses ARM64 **Stage-2 page tables** at EL2 to physically unmap protected guest pages from host EL1!
  - *(Connects straight back to `sweetin`: Qualcomm locked EL2 with its own TrustZone/QHEE hypervisor on `4.14`, whereas newer Tensor/Snapdragon devices run `pKVM` cleanly on modern kernels!)*

### 13.3 Mastery Checkpoints
- [ ] You built `sweetbox` — a working C container runtime with isolated PID, UTS, mount, network namespaces, and cgroup limits.
- [ ] You wrote a strict `aarch64` `seccomp-bpf` allowlist sandbox.
- [ ] You can read a real SELinux `avc: denied` line and write the minimal TE rule describing it.
- [ ] You verified KASLR randomization across reboots and understand PAN, PXN, Spectre v2, and stack canaries.

---

## Phase 14 — Bridging Back to Android OS Internals (With Kernel Eyes)

- **Difficulty:** `[ADVANCED]`
- **Estimated Time:** 4–5 sessions (8–12 hours)
- **Goal:** Now that you built your own OS, kernel, USB gadget, DRM terminal, and container runtime, **return to LineageOS 23.2 (Android 16) on the very same phone** — suddenly *every single Android subsystem* becomes completely transparent instead of black magic!

### 14.1 How Android Maps Directly to What You Already Built

| What You Built in SweetOS | Android 16 (LineageOS 23.2) Equivalent |
|---|---|
| `init_v1.c` (Phase 3) | `/system/bin/init` + `*.rc` declarative scripts (`init.rc`, `init.qcom.rc`) |
| `devscan.c` (Lab 3.3) | `ueventd` (parses `ueventd.rc` + Netlink `KOBJECT_UEVENT`!) |
| `sweetsh` TCP commands (Phase 4) | `adbd` over FunctionFS (`/dev/usb-ffs/adb`) + `logd` |
| `drm_hello.c` + `double-buffer` (Phase 8) | `SurfaceFlinger` + **Hardware Composer (`HWC`)** + `BufferQueue` |
| `SCM_RIGHTS` fd passing (Lab 9.4) | **Binder IPC** (`/dev/binder`) + `dma-buf` / `gralloc` graphics buffer sharing! |
| `sweetbox` namespaces + `seccomp` (Phase 13) | Android **App Sandbox** (unique UID per app + SELinux `untrusted_app` + `seccomp`) |
| `overlayfs` + `squashfs` (Phase 7) | Dynamic partitions (`super` `/dev/block/sda25`) + `erofs`/`ext4` + `APEX` loop mounts |
| `switch_root` to Alpine (Lab 7.6) | First-stage `init` -> mounts `system`/`vendor`/`product` -> `exec` second-stage `init` |

### 14.B Beyond Android — Desktop Linux vs Android vs iOS vs Windows
| Dimension | Desktop/Server Linux | Android (`LineageOS`) | iOS (`XNU`/Darwin) | Windows (`NT`) |
|---|---|---|---|---|
| **Kernel** | Linux (`6.x`) | Linux (`4.14`–`6.x` + Android patches) | Hybrid (`Mach` + `BSD`) | Hybrid (`NT` kernel) |
| **Userspace libc** | `glibc` / `musl` | **Bionic** (tiny, custom) | `libSystem` | Win32 / UCRT |
| **App Isolation** | Shared user UID (or Flatpak/Snap) | **Unique UID per app** + SELinux + seccomp | Sandboxed Mach entitlements | ACLs / AppContainer |
| **Primary IPC** | Unix sockets / D-Bus / Wayland | **Binder** (`/dev/binder`) | **Mach ports / XPC** | ALPC / RPC |
| **Display Stack** | Wayland / X11 + Mesa | `SurfaceFlinger` + HWC | `CoreAnimation` / Metal | `DWM` + DirectX |
| **Driver Model** | In-tree open source | Vendor HALs + Project Treble | `DriverKit` / IOKit | WDF / KMDF |

### 14.2 Hands-On Labs

#### Lab 14.1 — Dissect Android's Real Boot (`init.rc`, `dmesg`, `logcat`, `APEX`) `[SAFE-RAM]`
- Run under LineageOS:
  ```bash
  ANDROID> su -c "cat /system/etc/init/hw/init.rc | head -n 100"
  ANDROID> su -c "dmesg | grep -E 'init:|first_stage|selinux|dm-verity' | head -n 60"
  ANDROID> getprop | grep -E "ro.boot|init.svc\." | head -n 50
  ANDROID> su -c "cat /proc/mounts | grep -E 'apex|erofs|dm-|f2fs'"
  ANDROID> su -c "dmctl list devices 2>/dev/null || ls -la /dev/block/mapper/"
  ```
- Trace the exact chain: `PID 1 init` -> `servicemanager` -> `vold` -> `zygote64` -> `system_server` -> `surfaceflinger` -> Launcher!

#### Lab 14.2 — Talk Raw **Binder** Over `/dev/binder` in Pure C (`raw_binder.c`) `[ADVANCED]` `[SAFE-RAM]`
- Open `/dev/binder`, verify version with `BINDER_VERSION`, `mmap()` 128 KiB read-only transaction buffer!
- Construct a `BINDER_WRITE_READ` `ioctl()` sending a **`BC_TRANSACTION`** to **handle `0` (`servicemanager`!)** with interface token `"android.os.IServiceManager"` (`CHECK_SERVICE` / `LIST_SERVICES` parcel format — UTF-16LE strings!).
- Parse `BR_REPLY` from kernel -> print live Android services (like `SurfaceFlinger`, `activity`, `power`) straight from **pure C with zero Java, zero `libbinder`, zero AIDL!**
- **Aha moment:** Understand why Binder is a **1-copy IPC** (kernel maps sender's buffer directly into receiver's `mmap`'d ring — half the copies of pipes/sockets!) and how `binder_thread_read` passes object refs and open `fd`s (`BINDER_TYPE_FD`)!

#### Lab 14.3 — Watch `Zygote` Fork & Trace `SurfaceFlinger` Frame Pacing `[SAFE-RAM]`
- Observe `ps -eo pid,ppid,uid,name | grep -E "zygote|system_server|com\."` -> see every app's `PPID` is **`zygote64`** (CoW sharing ~100 MiB of ART/framework RAM just like Lab 5.2!).
- Run `dumpsys SurfaceFlinger --latency` and `dumpsys gfxinfo <pkg>` -> connect Android's `VSync` / `120 Hz` pipeline straight back to your Phase 8 `PAGE_FLIP` lab!
- Inspect a live app's `/proc/<pid>/smaps_rollup` -> compare `Pss` (Proportional Set Size) vs `Rss` vs `Shared_Clean`!

#### Lab 14.4 — Reverse-Engineer LineageOS 23.2's Build Architecture (Read-Only Study) `[SAFE-RAM]`
- Now inspect how LineageOS wraps everything you learned:
  - `device/xiaomi/sweet` & `device/xiaomi/sm6150-common` (`BoardConfig.mk`, `device.mk`, `manifest.xml`, `sepolicy/`, `fstab.qcom`)
  - `vendor/xiaomi/sweet` (proprietary blobs extracted from the phone via `extract-files.py`)
  - `super` partition layout (`lpdump` if available on Android: `ANDROID> su -c "lpdump"`)
  - How `adb shell` + `Android.bp` (Soong) builds the entire OS (which you now understand *why* it needs 250+ GB disk & 32 GB RAM — and how you'd rent a cloud VM for $2 if you ever want to build your own LineageOS zip!).

#### Lab 14.5 — Build a Native C Android Daemon / KernelSU Module `[SAFE-RAM]`
- Package one of your pure-C tools (e.g., `sweettop` hardware telemetry or a custom eBPF tracer) to run smoothly on LineageOS (either via Termux or as a clean KernelSU module in `/data/adb/modules/` with `service.sh`).

### 14.3 Mastery Checkpoints
- [ ] You can trace an Android app launch from Launcher click -> Binder -> `system_server` -> `Zygote` fork -> `SurfaceFlinger` VSync!
- [ ] You issued a real raw `BINDER_WRITE_READ` `ioctl` against `servicemanager` (handle `0`) from pure C.
- [ ] You understand `dm-verity`, dynamic `super` partitions, `APEX`, `Zygote` CoW, and `PSS` vs `RSS`.

---

## Phase 15 — Expert Capstones, Mainline Linux `6.x` & Upstream Engineering

- **Difficulty:** `[EXPERT]`
- **Estimated Time:** Open-ended (2–12 weeks per capstone)
- **Goal:** Ship real, portfolio-grade systems projects on real Snapdragon 732G hardware — and optionally step into **mainline Linux `6.x` kernel development** and upstream open-source contribution!

### 15.1 Six Portfolio-Grade Capstone Projects

Pick 1–3 and take them all the way to clean documentation, benchmarks, and git releases:

1. **Capstone A — "SweetUnix": Standalone Bare-Metal Pocket Linux OS**
   - Custom `sweet` kernel (`4.14` or mainline `6.x`) + your pure-C PID 1 + composite USB gadget (NCM + HID + Mass Storage) + 120 Hz DRM/KMS VT100 terminal + `goodix_ts` on-screen keyboard + `aw8624` haptic clicks + `switch_root` to persistent Alpine ARM64 on microSD + Volume-key boot menu!
2. **Capstone B — "SweetBox": Zero-Dependency Container Runtime in ~500 Lines of C**
   - Full OCI-inspired runtime: `clone()` namespaces (`pid`/`mnt`/`uts`/`ipc`/`net`/`user`), `overlayfs` layers, `pivot_root`, `veth` + NAT networking, cgroups v1/v2 resource limits, capability dropping, `seccomp-bpf` profile JSON/config loader, and live stats dashboard.
3. **Capstone C — "SweetTrace": Low-Overhead eBPF + `kprobe` Kernel Profiler**
   - Cross-platform C tracer collecting syscall histograms, page-fault heatmaps, `sched_switch` wake-to-run latency distributions, and per-cluster (Silver vs Gold) energy/frequency efficiency — rendered live as a 60 FPS flame/bar view on the OLED or HTTP dashboard!
4. **Capstone D — "SweetFS": Your Own On-Disk Filesystem + Linux Kernel Driver**
   - Design a clean, crash-consistent toy filesystem (superblock, bitmap allocator, inodes, directories, optional WAL journal) -> write a `mkfs.sweetfs` tool in C -> write a real **Linux VFS filesystem kernel module** (`register_filesystem`, `iget_locked`, `address_space_operations`, `dir_operations`) -> mount a real `sweetfs` image inside SweetOS!
5. **Capstone E — Hardware Appliance Mode (Touch Macro Deck / USB MIDI Synth / Protocol Analyzer)**
   - Boot directly into a dedicated sub-3-second bare-metal C appliance: 120 Hz OLED custom UI + multitouch + haptics sending real USB HID macros, MIDI CC/notes (`F_MIDI`), or acting as an inline network/USB diagnostic tool!
6. **Capstone F — Mainline Linux `6.x` Exploration & Bring-Up on `sweet` (`sm7150`)**
   - Check the state of **upstream Linux `6.x` (`qcom-sm7150` / `postmarketOS` community effort for `xiaomi-sweet`)**!
   - Study what changes dramatically on mainline `6.x`:
     - Clean upstream Device Trees (`arch/arm64/boot/dts/qcom/sm7150-xiaomi-sweet.dts`)
     - Open-source **`msm` DRM + Freedreno/Turnip** GPU acceleration (no proprietary KGSL blobs!)
     - Modern **eBPF + BTF + CO-RE + `io_uring` + `EEVDF` scheduler + Rust for Linux!**
     - Comparing downstream vendor Qualcomm `4.14` driver hacks against clean upstream kernel APIs!
   - Try building & `fastboot boot`ing a mainline/postmarketOS `6.x` kernel (keeping Android untouched!), log every working vs missing peripheral (`display`, `touch`, `usb`, `ufs`, `battery`, `wifi`, `audio`, `gpu`), and pick **one** small cleanup, dt-binding fix, or bug to submit as a real **Linux kernel mailing-list patch**!

### 15.B Cross-Platform Systems Portability Rule
Before shipping any capstone (`SweetBox`, `SweetTrace`, `SweetFS`, custom allocator, etc.), try compiling & running its core C code on **both** your **Arch Linux x86-64 laptop** AND **`sweetin` ARM64**! Catching endianness, `char` signedness, syscall-number, and memory-ordering assumptions across two ISAs is the hallmark of a real systems engineer.

### 15.C ATS-Ready Resume Bullet Templates (Fill In Your REAL Numbers!)
Once you ship labs/capstones, turn your GitHub repo (`Andro-kernel`) into crisp, measurable bullets — replace `[X]` with values from `PROGRESS.md`!

- *"Engineered a freestanding zero-`libc` ARM64 Linux userspace (`_start`, raw `svc #0` syscall layer, custom `link.ld`, `minilib.h`, ELF64 parser) and booted a pure-C **PID 1** (`initramfs`, manual `/sys`-driven `mknod` without `devtmpfs`) on Snapdragon 732G via `fastboot boot`, using `ramoops` (`0xB0000000`) for crash diagnostics."*
- *"Built a USB-C **`configfs` CDC-NCM** gadget (`a600000.dwc3`) with a pure-C TCP shell server, live HTTP telemetry dashboard, and composite `F_HID`/`FunctionFS` personalities; achieved `[X] ms` RTT and `[X] MiB/s` throughput."*
- *"Implemented direct **DRM/KMS** (`/dev/dri/card0`) double-buffered rendering (`[60/120 Hz]`, zero-tear VBlank flips), an ANSI bitmap terminal, Type-B multitouch (`goodix_ts`), and `aw8624` force-feedback haptics without Android/X11/Wayland."*
- *"Compiled and customized **Linux `4.14` (`arm64`)** for SM7150 (`sweetin`), adding a custom ARM64 syscall, enabling `kprobes`/`ftrace`/`debugfs`/namespaces, and implementing a character device driver (`/dev/sweetring`) with blocking I/O, `poll`, `ioctl`, `/proc` (`seq_file`), `sysfs`, and `hrtimer` latency profiling (`[X] us` p99 jitter)."*
- *"Assembled raw **eBPF bytecode** via `SYS_bpf` (ARM64 JIT dump verified), profiled Kryo 470 cache hierarchy (`L1=[X] ns, L2=[X] ns, L3=[X] ns, DRAM=[X] ns`) and memory ordering (`ldar`/`stlr`), and built a C container runtime (`clone` namespaces, `overlayfs`, `pivot_root`, `seccomp-bpf`)."*

### 15.2 Real-World Upstream Engineering Habits
- Read kernel code before asking: `git grep`, `cscope`/`ctags`/`clangd` (`scripts/clang-tools/gen_compile_commands.py`).
- Keep commits atomic, small, single-purpose, with *"why"* in the commit message.
- Run `scripts/checkpatch.pl --strict` on every kernel patch.
- Measure before optimizing (`perf`, `cntvct_el0`, `hrtimer` histograms, `p99` not just averages!).
- Publish reproducible build scripts + measured numbers on GitHub — a repo showing you booted your own C PID 1, wrote a DRM terminal, built a custom kernel, wrote a char driver, and assembled raw eBPF on a Snapdragon 732G beats 99% of resumes in systems engineering!

---

## Phase 16 — Real Linux Distros, Multi-Booting & Pocket Server

- **Difficulty:** `[INTERMEDIATE -> EXPERT]` *(Alpine can be started right after Phase 4/7; `systemd` distros & postmarketOS build on Phase 10!)*
- **Estimated Time:** 5–8 sessions (10–20 hours)
- **Goal:** Install and actually **run full Linux distributions** — **Alpine Linux**, **Arch Linux ARM**, **Debian**, and **postmarketOS** — on your `sweetin` hardware! Understand the huge architectural difference between `chroot`/`proot` inside Android vs **true native bare-metal Linux** (zero Android running!), multi-boot multiple distros safely from image files on your existing **238 GiB exFAT microSD card**, build a **touch/button OLED boot menu**, and turn your phone into a **24/7 WireGuard pocket server**!

### 16.1 Core Theory

#### 1. Three Totally Different Ways People Run "Linux on a Phone"

| Method | Whose Kernel Runs? | Android Running? | Speed & Hardware Access | Educational Value |
|---|---|---|---|---|
| **1. `proot` inside Termux** | Android's kernel | YES | Slower (ptrace syscall rewriting on every syscall!) | Low (it's fake `chroot`!) |
| **2. `chroot` (with KernelSU root)** | Android's kernel | YES | Native speed, but blocked by Android mounts/SELinux/Bionic/Binder | Medium (great for comparing namespaces!) |
| **3. Native bare-metal distro (`fastboot boot` + `switch_root`)** | **Your kernel (`4.14` or mainline `6.x`)** | **NO! Zero Android!** | Full control of RAM (all 5.3 GiB free!), `/dev/dri/card0`, USB gadget, `systemd`/`OpenRC`, WireGuard! | **Maximum — real Linux OS!** |

#### 2. Your Secret Weapon: Zero-Repartition Multi-Distro Storage on `mmcblk0p1`!

Look at what we verified directly on `sweetin`:
- **MicroSD card already inserted:** `/dev/block/mmcblk0` (~238 GiB / 256 GB nominal), partition **`/dev/block/mmcblk0p1`**, `LABEL="android"`, **`TYPE="exfat"`**, UUID `EA75-F009`!
- **All three required drivers are ALREADY built into the kernel:**
  - `CONFIG_MMC=y` + `CONFIG_MMC_SDHCI=y` (microSD controller!)
  - `CONFIG_EXFAT_FS=y` (reads your existing 238 GiB card natively!)
  - `CONFIG_BLK_DEV_LOOP=y` + `CONFIG_EXT4_FS=y` (mounts `.ext4` disk images as real Linux block filesystems!)

That means you **do NOT need to wipe, shrink, or repartition your microSD card!** Store multiple full Linux distros side-by-side as ordinary image files:

```
  /dev/block/mmcblk0p1  (existing exFAT card — zero existing files touched!)
    └── sweet-distros/
          ├── alpine-arm64.ext4       (2–4 GiB — ultra-light, OpenRC + musl)
          ├── archarm-aarch64.ext4    (8–16 GiB — Arch Linux ARM, systemd + pacman!)
          ├── debian-bookworm.ext4    (8–16 GiB — Debian arm64, systemd + apt!)
          └── pmos-sweet.ext4         (8–16 GiB — postmarketOS, OpenRC + Sway/Phosh!)
```

> **exFAT file-size note:** Unlike FAT32 (4 GiB cap), **exFAT supports files up to 16 EiB** — 8 GiB / 16 GiB / 32 GiB `.ext4` distro images work seamlessly! And because `.ext4` lives *inside* the loop file, Linux permissions (`chmod`, `chown`, SUID, symlinks, FIFOs, Unix sockets, `/dev` nodes) all work 100% natively!

#### 3. Exact Kernel Compatibility Matrix: OpenRC vs `systemd` on `sweetin`!

Why Alpine & postmarketOS boot immediately on the prebuilt `4.14.357` kernel, while Arch Linux ARM & Debian need your Phase 10 kernel config flags:

| Kernel Requirement | Prebuilt `4.14.357` | Phase 10 Custom Kernel | Needed By |
|---|---|---|---|
| `CONFIG_EXT4_FS`, `CONFIG_EXFAT_FS`, `CONFIG_BLK_DEV_LOOP` | `y` | `y` | All loop-image distros |
| `CONFIG_MMC`, `CONFIG_MMC_SDHCI` | `y` | `y` | microSD card access |
| `CONFIG_TMPFS_XATTR`, `CONFIG_SECCOMP_FILTER`, `CONFIG_MEMCG` | `y` | `y` | `systemd` + containers |
| `CONFIG_EPOLL`, `EVENTFD`, `SIGNALFD`, `TIMERFD`, `INOTIFY_USER` | `y` | `y` | `systemd` + OpenRC + D-Bus |
| `CONFIG_TUN`, `VETH`, `BRIDGE`, `NETFILTER`, `NF_NAT`, `WIREGUARD` | `y` | `y` | Pocket router / VPN / Docker |
| `CONFIG_DEVTMPFS` + `DEVTMPFS_MOUNT` | **`n`** | **`y`** | Required by `systemd` (and udev!) |
| `CONFIG_CGROUP_PIDS` | **`n`** | **`y`** | Strongly required by `systemd` (`TasksMax=`) |
| `CONFIG_FHANDLE` (`name_to_handle_at`) | **`n`** | **`y`** | Required by `systemd` |
| `CONFIG_POSIX_MQUEUE` | **`n`** | **`y`** | Used by modern IPC / `systemd` |
| `CONFIG_AUTOFS4_FS` | **`n`** | **`y`** | `systemd` automount units |
| `CONFIG_FANOTIFY` | **`n`** | **`y`** | Modern `systemd` / container tooling |
| `CONFIG_PID_NS`, `IPC_NS`, `USER_NS` | **`n`** | **`y`** | `systemd` sandboxing (`ProtectSystem`, `PrivateUsers`) & Docker/Podman |
| `CONFIG_BTRFS_FS` | **`n`** | optional `y` | Only if you want btrfs snapshots instead of ext4 |
| `CONFIG_KEXEC` | **`n`** | research in Lab 16.6 | Booting a *different* kernel from Linux without ABL |

> **Golden Lesson:** Boot **Alpine Linux (OpenRC + musl)** FIRST — it doesn't depend on `systemd` or `FHANDLE`/`AUTOFS4`, runs in ~64 MiB of RAM, and teaches you real Linux init/services in 10 minutes! Then tackle **Arch Linux ARM / Debian (`systemd`)** once you've built your Phase 10 kernel!

#### 4. Distro Boot Sequence Inside Your SweetOS C PID 1

```
  ABL (`fastboot boot sweetboot.img`)
      |
      v
  Kernel boots -> SweetOS C PID 1 (`/init` in initramfs)
      |-- Mounts /proc, /sys, /dev (devtmpfs or Lab 3.3 devscan), /sys/kernel/config
      |-- Starts USB CDC-NCM gadget (`a600000.dwc3` -> usb0 @ 10.0.0.1/24)
      |-- Turns on `/sys/class/backlight/panel0-backlight` & draws OLED boot menu
      |-- Reads Volume Up/Down (`event2`) + Power (`event0`) to pick distro!
      |-- Mounts `/dev/block/mmcblk0p1` (exfat) at `/mnt/sd`
      |-- Opens `/mnt/sd/sweet-distros/<choice>.ext4` -> attaches `/dev/loop0` (LOOP_SET_FD)
      |-- Mounts `/dev/loop0` (ext4) at `/newroot`
      |-- Moves `/proc`, `/sys`, `/dev`, `/sys/kernel/config` into `/newroot/...`
      |-- Keeps a fallback: if mount fails or Vol+ held -> drops to SweetOS rescue shell!
      |-- Cleans initramfs -> `chdir("/newroot")` -> `MS_MOVE . /` -> `chroot(".")`
      |-- `execve("/sbin/init", ["/sbin/init", NULL], envp)`  (OpenRC OR systemd!)
      v
  FULL REAL LINUX DISTRO RUNNING AS PID 1 ON SNAPDRAGON 732G!
```

### 16.2 Starter Code: Mounting an `.ext4` Distro Image via `LOOP_SET_FD` in C

```c
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <linux/loop.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Attach `img_path` to a free /dev/loopN device and return loop path. */
int attach_loop_image(const char *img_path, char *out_dev, size_t out_sz) {
    int ctrl = open("/dev/loop-control", O_RDWR | O_CLOEXEC);
    if (ctrl < 0) { perror("open /dev/loop-control"); return -1; }

    int num = ioctl(ctrl, LOOP_CTL_GET_FREE);
    close(ctrl);
    if (num < 0) { perror("LOOP_CTL_GET_FREE"); return -1; }

    snprintf(out_dev, out_sz, "/dev/loop%d", num);
    int loop_fd = open(out_dev, O_RDWR | O_CLOEXEC);
    if (loop_fd < 0) { perror("open loop dev"); return -1; }

    int img_fd = open(img_path, O_RDWR | O_CLOEXEC);
    if (img_fd < 0) { perror("open img"); close(loop_fd); return -1; }

    if (ioctl(loop_fd, LOOP_SET_FD, img_fd) < 0) {
        perror("LOOP_SET_FD");
        close(img_fd);
        close(loop_fd);
        return -1;
    }

    struct loop_info64 li;
    memset(&li, 0, sizeof(li));
    strncpy((char *)li.lo_file_name, img_path, LO_NAME_SIZE - 1);
    li.lo_flags = LO_FLAGS_AUTOCLEAR;   /* auto-detach on last close */
    ioctl(loop_fd, LOOP_SET_STATUS64, &li);

    close(img_fd);
    /* Keep loop_fd open only until mounted; AUTOCLEAR detaches after unmount! */
    close(loop_fd);
    return 0;
}
```

> **Note:** On the prebuilt kernel without `devtmpfs`, remember to create `/dev/loop-control` (misc char `10:237`) and `/dev/loop0` (block `7:0`), `/dev/mmcblk0p1` (block `179:1`) with `mknod()` (or via your Lab 3.3 `devscan.c`!). Also verify `/sys/block/mmcblk0/mmcblk0p1/dev` returns `179:1`!

### 16.B Beyond Your Phone — Universal Linux Distro Landscape
- **`libc` Split:** **`glibc`** (Arch, Debian, Fedora, Ubuntu — maximum compatibility) vs **`musl`** (Alpine, Void-musl, postmarketOS — tiny, clean, strict POSIX, great for containers/embedded!).
- **Package Manager Families:**
  - **Binary:** `.deb` (`apt`/`dpkg` — Debian/Ubuntu), `.rpm` (`dnf`/`rpm` — Fedora/RHEL), `pacman` (Arch rolling release!), `apk` (Alpine — blazingly fast!).
  - **Source / Declarative / Immutable:** **Gentoo** (`Portage` USE flags), **NixOS / Guix** (pure functional, atomic rollbacks, reproducible entire OS from one file!), **Fedora Silverblue / SteamOS** (`OSTree` / immutable rootfs + Flatpak!).
- **Release Models:** Rolling (`Arch`, `Alpine edge`, `openSUSE Tumbleweed`) vs Fixed/LTS (`Debian Stable`, `Ubuntu LTS`, `RHEL`, `Alpine stable`) — stability vs freshness trade-offs.
- **Standard Filesystem Hierarchy (`FHS`):** Why `/bin`, `/sbin`, `/lib`, `/etc`, `/var`, `/usr`, `/opt`, `/srv`, `/run`, `/proc`, `/sys` exist (and `/usr`-merge!). Compare against Android's `/system`, `/vendor`, `/product`, `/data`!

### 16.3 Hands-On Labs

#### Lab 16.1 — Compare `proot` vs `chroot` vs Native Linux (Measure the Illusion!) `[SAFE-RAM]`
- **Goal:** Scientifically prove *why* Termux `proot` is not a real Linux OS.
- **Action:**
  1. Inside Termux, install a small `proot-distro` container (e.g., Alpine) and run `uname -a`, `cat /proc/1/cmdline`, `ip a`, and a 100,000-iteration `getpid()` benchmark (from Phase 6!).
  2. Compare against a real `chroot` entered via `su` (KernelSU root — bind-mount `/proc`, `/sys`, `/dev`, `/dev/pts`).
  3. Later compare against **native bare-metal Alpine** (Lab 16.3)!
- **Observe:**
  - `proot`: `getpid()` is **10x–50x slower** because `proot` intercepts every single `svc #0` using `ptrace`!
  - `chroot`: native syscall speed, **but** still shares Android's kernel, `PID 1 = /system/bin/init`, Android's `iptables`/routing, SELinux, and memory pressure from `system_server`!
  - Native bare-metal: **all ~5.3 GiB RAM yours, PID 1 = OpenRC/`systemd`, zero Android!**

#### Lab 16.2 — Prepare Your Safe Multi-Distro Image Folder on `mmcblk0p1` `[CAUTION]`
- **SAFETY FIRST:** Never format `/dev/block/mmcblk0p1`! Inspect free space first while booted in LineageOS (`df -h` on the mounted SD card path under `/storage/<UUID>`).
- **Action (on Arch laptop with SD reader, OR via `adb` to mounted SD card):**
  Create a sparse 4 GiB `ext4` image for Alpine (takes almost 0 bytes until filled!):
  ```bash
  HOST> mkdir -p ~/sweet-os/distros
  HOST> truncate -s 4G ~/sweet-os/distros/alpine-arm64.ext4
  HOST> mkfs.ext4 -L SWEET_ALPINE ~/sweet-os/distros/alpine-arm64.ext4
  HOST> mkdir -p /tmp/mnt-alpine
  HOST> sudo mount -o loop ~/sweet-os/distros/alpine-arm64.ext4 /tmp/mnt-alpine
  HOST> # Download official Alpine minirootfs (aarch64, ~3.5 MiB!) and verify SHA-256!
  HOST> sudo tar -xpf alpine-minirootfs-*-aarch64.tar.gz -C /tmp/mnt-alpine
  ```
- **Failure Mode:** Do **NOT** use `cp` without `-a` or tar without `-p` — losing suid/exec bits on `/bin/busybox` or `/usr/bin/sudo` breaks boot silently! Also remember to `sync && sudo umount /tmp/mnt-alpine` before copying the `.ext4` image to `sweet-distros/` on the exFAT card! (Check free space before copying a full 4 GiB image; use `cp --sparse=never` or check how exFAT handles full size — exFAT does NOT support sparse files, so it occupies the full 4 GiB!)

#### Lab 16.3 — Boot **Alpine Linux ARM64** Bare-Metal (OpenRC + `musl` + SSH + `apk`) `[SAFE-RAM]`
- **Pre-configure inside the mounted Alpine image (before copying to SD card):**
  1. Set `/etc/hostname` -> `sweet-alpine`.
  2. Set `/etc/fstab` -> leave `/` handled by initramfs `switch_root` (no stale `/dev/sda` lines!).
  3. Set `/etc/resolv.conf` -> `nameserver 1.1.1.1`.
  4. Enable OpenRC services at default runlevel (via chroot using `qemu-aarch64-static` or directly on first SweetOS shell boot!):
     - `devfs` (skip if mounted by PID 1), `procfs`, `sysfs`, `localmount`, `networking`, `sshd`!
  5. Configure `/etc/network/interfaces` for `usb0` (`iface usb0 inet static`, `address 10.0.0.1`, `netmask 255.255.255.0`, `gateway 10.0.0.2`).
  6. Note `sshd` config: generate host keys (`ssh-keygen -A`) and set a strong password or drop your laptop's `~/.ssh/id_ed25519.pub` into `/root/.ssh/authorized_keys`!
  7. Add `sweetos` fallback: first boot directly into `/bin/sh` or start OpenRC `/sbin/init` while keeping a rescue listener on port `1337` (or Volume-Up rescue check) in case `sshd` fails to start!
- **Boot & Enjoy:**
  ```bash
  HOST> fastboot boot ~/sweet-os/out/sweetboot-alpine.img
  HOST> sudo ip addr add 10.0.0.2/24 dev <ncm-iface> && sudo ip link set <ncm-iface> up
  # Enable NAT from Phase 9 Lab 9.1, then:
  HOST> ssh root@10.0.0.1
  sweet-alpine:~# apk update && apk add gcc musl-dev make git python3 vim htop tmux strace tcpdump fastfetch
  sweet-alpine:~# gcc --version
  sweet-alpine:~# free -h    # Look at ~5.0 GiB FREE RAM!
  ```
- **Aha moment:** You are literally running **native GCC, Python, Git, tmux, and `apk` on a 100% Android-free smartphone** using the USB-C cable as your Ethernet + power cord!
- **Failure Mode:** Forget `mount -o move /sys/kernel/config` or forget to keep `usb0` configured after `switch_root` -> Alpine boots perfectly, OpenRC succeeds, and you're locked out with no network! Fix: run a tiny OpenRC `local.d` script OR have PID 1 pass an already-up `usb0` and configure `networking` cleanly.

#### Lab 16.4 — Install & Boot **Arch Linux ARM (`aarch64`)** or **Debian `arm64`** (`systemd`!) `[ADVANCED]` `[SAFE-RAM]`
- **Prerequisite:** Your **Phase 10 custom `sweet` kernel** with ALL `systemd` flags from table 16.1 enabled (`DEVTMPFS`, `DEVTMPFS_MOUNT`, `CGROUP_PIDS`, `FHANDLE`, `POSIX_MQUEUE`, `AUTOFS4_FS`, `FANOTIFY`, `PID_NS`, `IPC_NS`, `USER_NS`).
- **Action (Arch Linux ARM example — feels just like your laptop!):**
  1. Create an 8 GiB image `archarm-aarch64.ext4` (remember exFAT stores full 8 GiB!).
  2. Download `ArchLinuxARM-aarch64-latest.tar.gz` (verify signature/checksum!) and extract with `sudo bsdtar -xpf ... -C /tmp/mnt-arch`.
  3. Add `/etc/systemd/network/20-usb0.network`:
     ```ini
     [Match]
     Name=usb0
     [Network]
     Address=10.0.0.1/24
     Gateway=10.0.0.2
     DNS=1.1.1.1
     ```
  4. Enable `systemd-networkd.service` and `sshd.service` (create symlinks under `/etc/systemd/system/multi-user.target.wants/`!).
  5. **Important kernel `4.14` vs modern `systemd` note:** Modern `systemd` releases occasionally raise their **minimum Linux kernel version** (e.g., `systemd 255+` expects `4.15+` or specific syscalls like `clone3`/`statx`, though many gracefully fall back on `ENOSYS` — **check `systemd`'s release notes**!). If the latest Arch Linux ARM `systemd` complains on `4.14`, **Debian oldstable (`bookworm`)** or **Alpine (OpenRC)** or **mainline `6.x` (Phase 15 Capstone F!)** will run cleanly without version friction! That real-world kernel-ABI mismatch lesson is pure gold!
  6. Boot with `systemd.log_level=debug systemd.log_target=kmsg` in cmdline so **every single `systemd` unit start/timeout is captured inside `ramoops`!**
- **Verify:** `ssh alarm@10.0.0.1` -> `systemctl status`, `journalctl -b`, `pacman -Syu` (or `apt update` on Debian)!
- **Failure Mode:** Boot hangs at `A start job is running for ...` (usually waiting for `/dev/ttyMSM0` or an `fstab` entry!) -> read `console-ramoops-0` and watch `systemd`'s exact 90-second device-unit timeout!

#### Lab 16.5 — Explore **postmarketOS (`pmbootstrap`)** for `xiaomi-sweet` `[ADVANCED]` `[SAFE-RAM]`
- **What is postmarketOS?** An Alpine-based Linux distro built *specifically* for smartphones (OpenRC, `pmbootstrap` build tool, mobile UIs like **Phosh**, **Plasma Mobile**, **Sxmo/Sway**, and `cage`!).
- **Action:**
  1. Install `pmbootstrap` on Arch Linux (check official package/pipx) — uses tiny disk (~2–4 GiB, totally fits in your 84 GiB free!).
  2. Run `pmbootstrap init`, inspect whether `xiaomi-sweet` exists in `pmaports` (and inspect its `APKBUILD` kernel package, `deviceinfo`, and status wiki page: working/partial/WIP for display, touch, Wi-Fi, audio, modem, GPU!).
  3. Compare postmarketOS's `device-xiaomi-sweet` `deviceinfo` fields (`deviceinfo_flash_offset_kernel`, `pagesize`, `header_version`, `cmdline`) directly against **your own Appendix A measurements!**
  4. Build either a minimal `console` image or a **`sway`/`sxmo`/`phosh`** image (export rootfs to `pmos-sweet.ext4` on `mmcblk0p1`, or `pmbootstrap flasher boot` via `fastboot boot`!).
- **Learning gold:** Reading a real `pmaports` device package shows you how Linux phone maintainers package bootloaders, `mkinitfs` hooks, UCM audio configs, and udev rules cleanly!

#### Lab 16.6 — Build Your **OLED Multi-Boot Menu (`sweetboot`)** `[SAFE-RAM]`
- Combine **Phase 8** (DRM/KMS + `panel0-backlight` + bitmap font) + **Input** (`event2` Vol+/Vol-, `event0` Power) + **`aw8624_haptic`** (`event1` tactile ticks!) + **Lab 16.2** (scanning `/mnt/sd/sweet-distros/*.ext4` automatically!).
- **Features:**
  - Automatically lists every `.ext4` image found in `/mnt/sd/sweet-distros/`!
  - Plus built-in entries:
    - `SweetOS Rescue Shell (RAM only)`
    - `Reboot to LineageOS 23.2`
    - `Reboot to Fastboot / OrangeFox Recovery`
  - **5-second countdown** auto-booting the default entry (cancelled the instant you press Vol+/Vol-!).
  - Press **Power** -> haptic buzz -> `LOOP_SET_FD` -> `switch_root` straight into that distro!
  - **Bonus research (`kexec`):** Why can't `sweetboot` boot a *different kernel* (e.g., `4.14` vs mainline `6.x`) from inside Linux right now? Because `CONFIG_KEXEC` is `n`! Research `kexec_load` + ARM64 requirements (`arm64/kernel/machine_kexec.c`) and the alternative used on phones (`lk2nd` / `uniLoader` / `fastboot boot`).

#### Lab 16.7 — Turn `sweetin` Into a **24/7 Low-Power Pocket Server** `[SAFE-RAM]`
- **Hardware bonus:** A phone draws **~1–3 watts** idle, has a **built-in battery UPS** (survives power cuts!), 8 ARM64 cores, 5.3 GiB RAM, and **238 GiB microSD storage**!
- **Kernel bonus already enabled:** **`CONFIG_WIREGUARD=y`**, `CONFIG_NETFILTER=y`, `CONFIG_NF_NAT=y`, `CONFIG_BRIDGE=y`, `CONFIG_TUN=y`, `CONFIG_VETH=y`!
- **Build one real service stack inside Alpine/Debian:**
  - **WireGuard VPN peer** (`wg-quick`) connecting back to your laptop/home network
  - **Local DNS / ad-blocker** (`unbound` or `dnsmasq`!)
  - **Metrics node** (`prometheus-node-exporter` exposing CPU temps, freq, RAM, battery mW!)
  - **Small Git server / static site / SSH bastion / Docker/Podman host** (with Phase 10 namespace flags!)
- **CRITICAL BATTERY SAFETY RULE for 24/7 plugged-in phones:**
  - Keeping a Li-ion phone at **100% / 4.4V continuously while warm** accelerates swelling!
  - Monitor `/sys/class/power_supply/battery/capacity`, `temp`, and `input_suspend` / `charging_enabled` (read-only inspect what Qualcomm `qpnp-smb5` exposes!) — **cap charging around 50–70%** if leaving plugged in long-term, and watch battery temperature (< 40°C)!

#### Lab 16.8 — Graphical Linux Desktop on the OLED (Wayland / Sway / `labwc` / VNC) `[ADVANCED]`
- Inside **Alpine** or **postmarketOS** (after verifying `/dev/dri/card0` works with `weston` / `wlroots` / `fbdev`!):
  - **Path A (Headless GUI over USB-C):** Run `wayvnc` or `Xtigervnc` + `openbox`/`i3`/`sway` inside Alpine/Arch ARM -> view the phone's full Linux desktop on your Arch laptop (`vncviewer 10.0.0.1:5900`)! Zero driver pain!
  - **Path B (Native 1080×2400 OLED Wayland):** Run `cage`, `weston --backend=drm-backend.so`, or `sway` (`WLR_BACKENDS=drm,libinput` — note check downstream `4.14` `msm_drm` compatibility vs mainline `6.x` `msm` + Freedreno!).
  - **Bonus:** Compare how `sway` manages `/dev/dri/card0` and `/dev/input/event4` against your own Phase 8 pure-C code — *you'll realize Wayland compositors are literally a bigger version of Lab 8.3 + Lab 8.5!*

### 16.4 Distro Troubleshooting Matrix (Specific to `sweetin`)

| Symptom | Cause | Fix |
|---|---|---|
| `mount: /mnt/sd: unknown filesystem` or `/dev/mmcblk0p1` missing | Missing `mknod` for `179:1` (no `devtmpfs`) or SD card took ~1s to probe | Poll `/sys/block/mmcblk0/mmcblk0p1/dev` up to 5s before calling `mknod()` & `mount()`! |
| `LOOP_SET_FD` fails with `EINVAL` or `ENOENT` | Forgot `/dev/loop-control` (`10:237`) or `/dev/loop0` (`7:0`) | Create via `mknod` or enable `CONFIG_DEVTMPFS` |
| `exfat` image fails to mount dirty | Unclean shutdown left exFAT dirty bit set | Run `fsck.exfat` on laptop (or check read-only mount first!) |
| `systemd` hangs or exits with `Failed to mount ...` | Missing `CGROUP_PIDS`, `FHANDLE`, `AUTOFS4_FS`, `DEVTMPFS`, or kernel `< minimum` | Use Alpine/OpenRC first, or verify Phase 10 flags + check `systemd.log_level=debug` in `ramoops`! |
| `apk` / `pacman` TLS certificate errors | Clock stuck at **1970-01-01** on fresh boot (no NTP/RTC offset yet!) | Set date from laptop over SSH (`date -s @$(date +%s)` from host!) or enable `chronyd`/`ntpd`! |
| No SSH access after `switch_root` | Distro `networking` rewrote/flushed `usb0` or `sshd` not enabled | Keep a watchdog rescue port or add `usb0` static config before `switch_root`! |

### 16.5 Mastery Checkpoints
- [ ] You measured the real syscall overhead difference between `proot`, `chroot`, and bare-metal Alpine.
- [ ] You booted **Alpine Linux ARM64** natively from an `.ext4` image file on your 238 GiB exFAT microSD card (zero repartitioning!).
- [ ] You compiled & ran C code *on the phone itself* with native `gcc` + `apk`, using USB-C NAT internet.
- [ ] You explored **Arch Linux ARM / Debian (`systemd`)** and/or **postmarketOS (`pmbootstrap`)**, and understand kernel-vs-userspace ABI requirements.
- [ ] You built **`sweetboot`** — a Volume/Power/haptic OLED multi-boot picker — and know why battery charge-limiting matters for a 24/7 pocket server.

---

## Appendix A — Exact Device & Kernel Cheat-Sheet (`sweetin` / `6e8b3405`)

All values below were verified **directly from the live connected device** on 2026-12-22.

### Hardware & Firmware Identity
| Property | Verified Value |
|---|---|
| Device / Product | `sweetin` / `lineage_sweet` (`M2101K6P`, `hwc=INDIA`, `sku=std`, `hwversion=10.29.6`) |
| Serial | `6e8b3405` |
| SoC / Hardware | Qualcomm Snapdragon 732G (`SDMMAGPIE` / `SM7150-AC`) |
| CPUs (8 total) | `cpu0–cpu5`: 6x Kryo 470 Silver (`CPU part 0x805`), 300–1804.8 MHz (10 OPPs) <br> `cpu6–cpu7`: 2x Kryo 470 Gold (`CPU part 0x804`), 300–2304.0 MHz (14 OPPs) |
| CPUfreq Governors | `userspace powersave performance schedutil` |
| Usable RAM | ~5.3 GiB (`zram` swap: 2.0 GiB) |
| Storage | UFS (`1d84000.ufshc`), A-only partition layout (no slot suffix) + **microSD inserted:** `/dev/block/mmcblk0p1` (~238 GiB, `exfat`, `LABEL="android"`, `UUID="EA75-F009"`) |
| Display & Backlight | `card0-DSI-1` (`dsi_k6_38_0c_0a_fhd_dsc_video_display`), `1080x2400 @ 120 Hz` & `60 Hz`; backlight: `/sys/class/backlight/panel0-backlight` |
| GPU | Adreno 618 (`kgsl-3d0` @ `0x05000000–0x0503ffff`, SMMU @ `0x05040000–0x0504ffff`) |
| USB Gadget UDC | `a600000.dwc3` (MMIO `0x0a60c100–0x0a60ccff`, `dwc3-gadget`, Dual-Role + xHCI Host enabled!) |
| Extra Peripherals | IR blaster: `/dev/lirc0` (`246:0`) · Cameras/V4L2: `/dev/video0–2, 32–34` (`81:*`) · Audio: `/dev/snd/*` (`116:*`) · LEDs: `/sys/class/leds/{blue,green,led:torch_0,led:torch_1,mmc0::}` |
| Serial Console (internal) | `ttyMSM0,115200n8`, `earlycon=msm_geni_serial,0x880000` (PCB pads only) |
| Input Devices | `event0`: `qpnp_pon` (Power) · `event1`: `aw8624_haptic` · `event2`: `gpio-keys` (Vol+/Vol-) · `event3`: `uinput-fortsense` · `event4`: `goodix_ts` (touch) · `event5–7`: headset/USB jacks · `event8`: `uinput-fpc` |
| Verified Boot / Crypto | `orange` (unlocked bootloader), `userdata` encrypted, SELinux `Enforcing` (under LineageOS) |
| Root (under LineageOS) | KernelSU Next (`/system/bin/su` -> `uid=0`, `context=u:r:ksu:s0`) |

### `boot.img` Header v2 (Exact)
| Field | Value |
|---|---|
| `magic` | `ANDROID!` |
| `header_version` | `2` (`header_size = 1660`) |
| `page_size` | `4096` |
| `kernel_size` / `kernel_addr` | `18,439,569` B / `0x00008000` |
| `ramdisk_size` / `ramdisk_addr` | `1,560,897` B / `0x01000000` |
| `second_size` / `tags_addr` | `0` / `0x00000100` |
| `dtb_size` / `dtb_addr` | `346,902` B / `0x01f00000` |
| `os_version` | `0x200001ac` |
| `cmdline` | `console=ttyMSM0,115200n8 earlycon=msm_geni_serial,0x880000 androidboot.hardware=qcom androidboot.console=ttyMSM0 service_locator.enable=1 lpm_levels.sleep_disabled=1 loop.max_part=7` |

### `ramoops` / `pstore` Configuration
| Parameter | Value |
|---|---|
| `mem_address` | `0xB0000000` (`2952790016`) |
| `mem_size` | `4,194,304` B (4 MiB) |
| `console_size` | `2,097,152` B (2 MiB) |
| `pmsg_size` | `2,097,152` B (2 MiB) |
| `dump_oops` | `1` |
| `PANIC_TIMEOUT` | `5` seconds (auto warm-reboot!) |

### Key Partitions
| Name | Block Node | Size | Safety |
|---|---|---|---|
| `boot` | `/dev/block/sde49` | 128 MiB | Back up; use `fastboot boot`! |
| `recovery` | `/dev/block/sda30` | 128 MiB | Keep OrangeFox here |
| `dtbo` | `/dev/block/sde45` | 32 MiB | Back up |
| `vbmeta` / `_system` / `_vendor` | `sde10` / `sde12` / `sde13` | 128 KiB each | Back up |
| `abl` | `/dev/block/sde36` | 2 MiB | **DO NOT TOUCH** |
| `misc` / `metadata` / `cache` | `sda12` / `sda21` / `sda31` | 4M / 16M / 384M | Caution |
| `super` | `/dev/block/sda25` | 8.5 GiB | LineageOS dynamic partitions |
| `userdata` | `/dev/block/sda34` | ~107.1 GiB | Encrypted Android data |
| `dsp` / `modem` | `sde48` / `sde52` | 64M / 320M | Radio/DSP firmware |
| `modemst1` / `modemst2` / `persist` | `sdf5` / `sdf6` / `sdf7` | 8M / 8M / 64M | **IRREPLACEABLE — BACK UP, NEVER WRITE!** |

### Physical RAM Banks (`/proc/iomem`)
- `0x080000000 – 0x0856fffff` (~87 MiB)
- `0x097f17000 – 0x09e3fffff` (~101 MiB)
- `0x0a1600000 – 0x0aeffffff` (~218 MiB)
- `0x0b0000000 – 0x1fcbfffff` (~5,324 MiB — starts with 4 MiB `ramoops`!)

### Prebuilt Kernel (`4.14.357-openela-dvstrg-kns`) Notable Configs
- **Built with:** `Android (7284624, r416183b) clang 12.0.5`, `LLD 12.0.5`, on Arch Linux
- **MM/Arch:** `ARM64_4K_PAGES=y`, `ARM64_VA_BITS=39` (3-level page table!), `SLUB=y`, `CMA=y`, `DMA_CMA=y`, `ZRAM=y`, `ZSMALLOC=y`, `RANDOMIZE_BASE=y`, `ARM64_PAN=y`, `ARM64_UAO=y`, `HARDEN_BRANCH_PREDICTOR=y`, `CC_STACKPROTECTOR=y`
- **Exec/Sched:** `PREEMPT=y`, `NO_HZ=y`, `HIGH_RES_TIMERS=y`, `PSI=y`, `PANIC_TIMEOUT=5`, `MAGIC_SYSRQ=y`
- **FS/Boot:** `BLK_DEV_INITRD=y`, `RD_GZIP=y`, `BLK_DEV_RAM=y`, `BLK_DEV_LOOP=y`, `MMC=y`, `MMC_SDHCI=y`, `PROC_FS=y`, `SYSFS=y`, `TMPFS=y`, `TMPFS_XATTR=y`, `CONFIGFS_FS=y`, `EXT4_FS=y`, `F2FS_FS=y`, `VFAT_FS=y`, `EXFAT_FS=y`, `OVERLAY_FS=y`, `DM_VERITY=y`
- **Networking / VPN:** `TUN=y`, `VETH=y`, `BRIDGE=y`, `NETFILTER=y`, `IP_NF_IPTABLES=y`, `NF_NAT=y`, `WIREGUARD=y`
- **USB Gadget & Host:** `USB_DWC3=y`, `USB_DWC3_DUAL_ROLE=y`, `USB_XHCI_HCD=y`, `USB_GADGET=y`, `USB_CONFIGFS=y`, `NCM`, `MASS_STORAGE`, `F_FS`, `MTP`, `PTP`, `ACC`, `AUDIO_SRC`, `UAC2`, `MIDI`, `HID`, `UVC`, `DIAG`, `CDEV`, `CCID`, `GSI`, `QDSS`
- **Display/Input:** `DRM_MSM=y`, `FB=y`, `INPUT_EVDEV=y`, `HID=y`, `HIDRAW=y`, `SND=y`
- **Tracing/Modules/BPF:** `IKCONFIG=y`, `MODULES=y`, `MODULE_UNLOAD=y`, `MODVERSIONS=y`, `KALLSYMS=y`, `KALLSYMS_ALL=y`, `BPF=y`, `BPF_SYSCALL=y`, `BPF_JIT=y`, `HAVE_EBPF_JIT=y`, `FTRACE=y` (nop), `UPROBES=y`, `PERF_EVENTS=y`, `DEBUG_INFO=y`, `FRAME_POINTER=y`, `PSTORE=y`, `PSTORE_RAM=y` (1,188 trace events!)
- **Security/NS:** `CGROUPS=y`, `MEMCG=y`, `NAMESPACES=y`, `UTS_NS=y`, `NET_NS=y`, `SECCOMP=y`, `SECCOMP_FILTER=y`, `SECURITY_SELINUX=y`, `AUDIT=y`, `KSU=y`
- **Event/IPC syscalls:** `EPOLL=y`, `EVENTFD=y`, `SIGNALFD=y`, `TIMERFD=y`, `INOTIFY_USER=y`
- **Disabled in prebuilt (enable in Phase 10 / 16!):** `DEVTMPFS`, `USB_CONFIGFS_ACM`, `DRM_FBDEV_EMULATION`, `FRAMEBUFFER_CONSOLE`, `VT`, `KPROBES`, `KRETPROBES`, `FUNCTION_TRACER`, `DYNAMIC_FTRACE`, `DEBUG_FS`, `PID_NS`, `IPC_NS`, `USER_NS`, `CGROUP_PIDS`, `FHANDLE`, `POSIX_MQUEUE`, `AUTOFS4_FS`, `FANOTIFY`, `BTRFS_FS`, `KEXEC`, `KVM`, `MODULE_SIG`

### Pre-Staged Files in `/home/pk/sweet-flash/`
- `lineage-23.2-20261217-nightly-sweet-signed.zip` (1.4 GiB)
- `OrangeFox-R12.0_2-sweet-recovery.img` (128 MiB) + `.zip` (69 MiB)
- `recovery.img` (128 MiB)
- `sweet-kernel-dvstrg-kns-v23.2-signed.zip` (21 MiB — AnyKernel3: `Image.gz`, `dtb.img`, `dtbo.img`, `magiskboot`, `magiskpolicy`)
- `KernelSU_Next_v3.2.0_33129-release.apk` (9.8 MiB)
- `termux-app_v0.118.3+github-debug_arm64-v8a.apk` (34 MiB)

---

## Appendix B — ARM64 (`AArch64`) Quick Reference

### General-Purpose Registers
| Register | ABI Name / Role | Saved By |
|---|---|---|
| `x0`–`x7` | Arguments 1–8 / return (`x0`, `x1`) | Caller |
| `x8` | Indirect result location / **Linux syscall number (`__NR_*`)** | Caller |
| `x9`–`x15` | Temporary scratch registers | Caller |
| `x16`–`x17` | `ip0`/`ip1` (linker veneers / PLT) | Caller |
| `x18` | Platform register (reserved on Android/some OSes — avoid!) | Platform |
| `x19`–`x28` | General callee-saved registers | Callee |
| `x29` | Frame pointer (`fp`) | Callee |
| `x30` | Link register (`lr` — return address) | Callee |
| `sp` | Stack pointer (**MUST stay 16-byte aligned!**) | Callee |
| `xzr`/`wzr` | Hardwired zero register | — |
| `w0`–`w30` | Lower 32-bit view (writes zero-extend upper 32 bits!) | Same reg |

### Key System Registers
| Register | Meaning |
|---|---|
| `ELR_EL1` | Exception Link Register (saved PC to return to via `eret`) |
| `SPSR_EL1` | Saved Processor State Register (`PSTATE` at trap time) |
| `ESR_EL1` | Exception Syndrome Register (WHY exception happened — e.g. fault class, DFSC!) |
| `FAR_EL1` | Fault Address Register (bad VA on data/instruction abort!) |
| `VBAR_EL1` | Vector Base Address Register (2 KiB aligned exception vector table) |
| `TTBR0_EL1` / `TTBR1_EL1` | Page table bases (user / kernel) |
| `SCTLR_EL1` | System Control Register (MMU enable, D/I caches, alignment, PAN/UXN) |
| `TCR_EL1` | Translation Control Register (sets `VA_BITS=39`, `4K` granule!) |
| `TPIDR_EL0` | User Thread-Local Storage base (`pthread`/TLS!) |
| `CNTFRQ_EL0` / `CNTVCT_EL0` | Generic timer frequency & virtual counter (readable from EL0!) |
| `MIDR_EL1` | Main ID Register (`0x805` Silver vs `0x804` Gold!) |

### High-Frequency Instructions You'll See in `llvm-objdump -d`
- Data movement: `mov`, `movz`/`movk` (build 64-bit imm), `adrp` + `add` (PC-relative 4K page addr!)
- Memory: `ldr`/`str`, `ldp`/`stp` (load/store pair — function prologues/epilogues!), `ldrb`/`strb`, `ldrh`/`strh`
- Barriers & Atomics: `dmb ish`, `dsb ish`, `isb`, `ldar`/`stlr`, `ldaxr`/`stlxr` (LL/SC), `cas`/`ldadd` (LSE)
- Control flow: `b`, `bl` (call -> sets `x30`), `blr`, `br`, `ret` (jumps to `x30`), `cbz`/`cbnz`, `tbz`/`tbnz`
- Traps & sys: `svc #0` (EL0->EL1 syscall), `eret` (return from exception), `mrs`/`msr` (read/write sysreg), `wfi`/`wfe` (low-power wait)

---

## Appendix C — Verified ARM64 Linux Syscall Numbers Table

Verified directly against `/usr/include/asm-generic/unistd.h` on this Arch host. Note ARM64 has **no legacy** `open`, `fork`, `stat`, `pipe`, `dup2`, `poll`, `select`, `epoll_wait`, `unlink`, `mkdir`, `chmod`, `chown` — use the `*at` / modern equivalents below!

| Syscall | `__NR` | Syscall | `__NR` | Syscall | `__NR` |
|---|---|---|---|---|---|
| `epoll_create1` | 20 | `openat` | 56 | `getpid` | 172 |
| `epoll_ctl` | 21 | `close` | 57 | `getppid` | 173 |
| `epoll_pwait` | 22 | `pipe2` | 59 | `getuid` | 174 |
| `dup` | 23 | `getdents64` | 61 | `gettid` | 178 |
| `dup3` | 24 | `lseek` | 62 | `socket` | 198 |
| `fcntl` | 25 | `read` | 63 | `socketpair` | 199 |
| `ioctl` | 29 | `write` | 64 | `bind` | 200 |
| `mknodat` | 33 | `readv` | 65 | `listen` | 201 |
| `mkdirat` | 34 | `writev` | 66 | `connect` | 203 |
| `unlinkat` | 35 | `pread64` | 67 | `sendto` | 206 |
| `symlinkat` | 36 | `pwrite64` | 68 | `recvfrom` | 207 |
| `umount2` | 39 | `pselect6` | 72 | `setsockopt` | 208 |
| `mount` | 40 | `ppoll` | 73 | `getsockopt` | 209 |
| `pivot_root` | 41 | `readlinkat` | 78 | `shutdown` | 210 |
| `statfs` | 43 | `fstatat` | 79 | `brk` | 214 |
| `ftruncate` | 46 | `fstat` | 80 | `munmap` | 215 |
| `faccessat` | 48 | `sync` | 81 | `clone` | 220 |
| `chdir` | 49 | `fsync` | 82 | `execve` | 221 |
| `chroot` | 51 | `exit` | 93 | `mmap` | 222 |
| `fchmodat` | 53 | `exit_group` | 94 | `mprotect` | 226 |
| `fchownat` | 54 | `unshare` | 97 | `msync` | 227 |
| `nanosleep` | 101 | `futex` | 98 | `mlock` | 228 |
| `init_module` | 105 | `setns` | 268 | `madvise` | 233 |
| `delete_module` | 106 | `finit_module` | 273 | `accept4` | 242 |
| `clock_gettime` | 113 | `getrandom` | 278 | `wait4` | 260 |
| `syslog` | 116 | `memfd_create` | 279 | `prlimit64` | 261 |
| `ptrace` | 117 | `bpf` | 280 | `seccomp` | 277 |
| `sched_setaffinity` | 122 | `sched_yield` | 124 | `kill` | 129 |
| `sigaltstack` | 132 | `rt_sigaction` | 134 | `rt_sigprocmask` | 135 |
| `rt_sigreturn` | 139 | `reboot` | 142 | `setsid` | 157 |
| `uname` | 160 | `sethostname` | 161 | `setrlimit` | 164 |
| `umask` | 166 | `prctl` | 167 | `getcpu` | 168 |

*(Always verify any extra syscall directly with `grep __NR_<name> /usr/include/asm-generic/unistd.h` — never trust memory!)*

---

## Appendix D — Troubleshooting, Recovery & Panic-Decoding Playbook

### Common Failure Modes & Instant Fixes
| Symptom | Most Likely Cause | Fix |
|---|---|---|
| `fastboot boot` immediately drops back to fastboot / LineageOS | Bad `boot.img` header version, wrong `pagesize` (must be `4096`), missing `--dtb`, or uncompressed vs gzipped kernel | Compare every field of `inspect_bootimg.py` against `backups/boot.img`! |
| Phone stays on MI/Redmi logo forever (> 60s), no auto-reboot | Kernel hung *before* `panic()` (e.g., bad DTB, bad config flag, hung driver probe) | Hold **Power** 10s (or Power+VolDown -> fastboot). Revert last single config/DTS change! |
| Phone shows MI logo, resets after ~5–15s back to LineageOS | **GOOD NEWS!** Kernel booted & panicked (e.g., `/init` exited, missing `/init` +x bit, segfault, wrong ELF arch!) | Check `su -c "cat /sys/fs/pstore/console-ramoops-0"` right away! |
| `console-ramoops-0` doesn't exist | Cold power-off drained DRAM, OR clean reboot cleared/rotated log | Trigger an intentional panic (`exit_group(77)` from PID 1) so `PANIC_TIMEOUT=5` does a warm reset! |
| `Failed to execute /init (error -2)` or `(-8)` | `-2` (`ENOENT`): `/init` missing or **dynamic linker `PT_INTERP` missing!** `-8` (`ENOEXEC`): wrong arch / not executable | Run `file init` (must be `ELF 64-bit LSB executable, ARM aarch64, statically linked`!) and check `0755` in CPIO! |
| `usb0` never appears on Arch laptop | `configfs` not mounted, typo in `a600000.dwc3`, multicast MAC (`03:...`), or USB cable is charge-only | Check `dmesg -w` on laptop, verify `UDC` write return value in `kmsg`, use known data cable |
| OLED stays black despite `DRM_IOCTL_MODE_SETCRTC` returning `0` | Backlight brightness is `0`, OR driver requires Atomic commit, OR wrong `fb_id`/`pitch` | Read/write `/sys/class/backlight/*/brightness` first; inspect `dmesg` for `msm_drm`/`sde` errors |
| `insmod: invalid module format` | `MODVERSIONS` mismatch or wrong `vermagic` string | Build `.ko` against the **exact** `kernel-out/` of the running kernel! |
| `insmod` fails silently / `-EPERM` / `-ENOEXEC` | Missing `MODULE_LICENSE("GPL")`, bad symbol CRC, or wrong arch | Check `dmesg | tail -n 30` and `modinfo mymod.ko` |
| Clang refuses to compile 4.14 kernel | Host Clang 23.1.5 is too new for 2017-era 4.14 | Use Android Clang 12 (`r416183b`) + LLD 12 (same toolchain used by running kernel!) |
| If `boot` ever got flashed badly *(only Phase 10+)* | Bad permanent flash | Hold **Power+VolDown** -> `fastboot flash boot ~/sweet-os/backups/boot.img` -> `fastboot reboot`! |
| If `adb server` complains `Address already in use` | Previous `adb` task still holds `tcp:5037` | Run `adb kill-server` or wait for old command to exit cleanly |

### Quick Panic-Decoding Workflow
1. Capture log: `ANDROID> su -c "cat /sys/fs/pstore/console-ramoops-0" > ~/sweet-os/logs/panic-$(date +%F-%H%M).log`
2. Find key lines:
   - `Kernel panic - not syncing:` (reason!)
   - `pc : <sym>+<off>/<size>` (exact crashing instruction!)
   - `lr : <sym>+<off>/<size>` (who called the crashing function!)
   - `x0`..`x30`, `sp`, `ESR` (fault syndrome!), `FAR` (exact faulting address!)
   - `Call trace:` (bottom-to-top call chain!)
3. Map address to source line:
   ```bash
   HOST> llvm-addr2line -e ~/sweet-os/kernel-out/vmlinux -f -i <hex_addr>
   ```
   *(If crashing inside a `.ko` module, run `llvm-addr2line -e mymod.ko -f -i <offset>`!)*

---

## Appendix E — Progress Tracker, Lab Log Template & Reading List

### Master Checklist
- [ ] **Phase 0:** Backups verified (SHA-256), rescue key combos tested, `~/sweet-os` git repo initialized
- [ ] **Phase 1:** `hello_raw` runs, `auxv` decoded, `minilib.h` built, `mini_readelf` matches `llvm-readelf`
- [ ] **Phase 2:** `inspect_bootimg.py` built, `dtb.img` decompiled, `ramoops` tested live
- [ ] **Phase 3:** Custom C PID 1 booted via `fastboot boot`, manual `/dev` scan, signals/zombies verified
- [ ] **Phase 4:** USB CDC-NCM ping, `sweetsh` TCP shell + file upload, HTTP dashboard, `musl`+BusyBox, HID/Mass Storage/FunctionFS
- [ ] **Phase 5:** Lazy `mmap`, CoW, `pagemap` V->P, Kryo 470 cache hierarchy plot, `sweetalloc`, `SIGSEGV` demand pager
- [ ] **Phase 6:** Silver vs Gold + thermal throttle, `/proc/interrupts`, ARM64 memory-ordering litmus failure, false sharing, futex mutex, latency table
- [ ] **Phase 7:** `ext4` superblock parser, `overlayfs` whiteouts, `O_DIRECT` vs `fsync`, `epoll_pwait`, toy VFS, persistent Alpine Linux rootfs
- [ ] **Phase 8:** DRM/KMS OLED pixels, 60 vs 120 Hz zero-tear flip, VT100 bitmap console, multitouch + buttons, `aw8624` haptics, `sweettop`
- [ ] **Phase 9:** USB NAT internet, `AF_PACKET` sniffer, raw Netlink + `uevent`, `SCM_RIGHTS` fd passing, QMI/QRTR radio map
- [ ] **Phase 10:** Custom `sweet` 4.14 kernel built & booted, `start_kernel` edit, custom syscall, `kprobes`/`ftrace`/`debugfs`/`PID_NS`/`ACM`/`fbcon`
- [ ] **Phase 11:** `hello_lkm.ko`, `/dev/sweetring` char dev + `poll` + `ioctl`, `/proc` + `sysfs`, `hrtimer` jitter, oops decoded from `ramoops`
- [ ] **Phase 12:** `tracefs` + `function_graph`, `kretprobe` latency, hand-assembled eBPF + verifier + JIT dump, `perf_event_open`, `LOCKDEP`/`KASAN`
- [ ] **Phase 13:** `sweetbox` C container runtime, `seccomp-bpf` sandbox, SELinux `avc: denied` audit, KASLR/PAN/stack-protector checks
- [ ] **Phase 14:** Android `init.rc` & `dm-verity` map, raw C Binder `ioctl`, `Zygote` CoW & `SurfaceFlinger` VSync, LineageOS build anatomy
- [ ] **Phase 15:** Capstone project shipped (+ optional mainline `6.x` exploration / upstream patch!)
- [ ] **Phase 16:** Real Linux distros (Alpine ARM64 native, Arch ARM/Debian `systemd`, postmarketOS), `sweetboot` OLED menu, WireGuard pocket server
- [ ] **Appendix G:** Pick 1–3 backlog tracks that spark the most curiosity!

### Lab Log Template (Copy Into `~/sweet-os/logs/YYYY-MM-DD-labX.Y.md`)
```markdown
# Lab X.Y — <Title>
- **Date:** YYYY-MM-DD
- **Kernel:** <uname -r>
- **Hypothesis (before running):** ...
- **Key Code / Commit:** <git hash>
- **Measured Observations / Numbers:** ...
- **Failure Mode Result (what broke and why):** ...
- **Root Cause (register / struct / kernel function):** ...
- **Open Questions / Next Experiment:** ...
```

### Curated Reading List (Read Alongside Labs — Never Dry Cover-to-Cover!)
- **Foundations & OS Concepts:**
  - *Operating Systems: Three Easy Pieces (OSTEP)* — Remzi & Andrea Arpaci-Dusseau (free online; best intuition builder on Earth!)
  - *The Linux Programming Interface* — Michael Kerrisk (definitive syscall reference)
  - *Computer Systems: A Programmer's Perspective (CS:APP)* — Bryant & O'Hallaron (ELF, virtual memory, caches)
- **Linux Kernel Internals:**
  - *Linux Kernel Development* (3rd ed.) — Robert Love (classic clear overview; pairs great with `4.14`!)
  - *Linux Device Drivers* (LDD3) + updated *bootlin* free kernel training slides (gold standard for drivers!)
  - *Understanding the Linux Kernel* & *LWN.net* kernel articles (best deep-dives on RCU, eBPF, MM, sched!)
  - Official in-tree docs: `Documentation/arm64/booting.txt`, `Documentation/filesystems/`, `Documentation/usb/gadget_configfs.txt`, `Documentation/trace/ftrace.rst`, `Documentation/memory-barriers.txt` (MUST-READ for Phase 6!)
- **ARM64 Architecture:**
  - *ARM Cortex-A Series Programmer's Guide for ARMv8-A* (free PDF from Arm!)
  - *A Formal Model of ARMv8* / Will Deacon's memory-ordering talks
- **Android Internals:**
  - *Android Internals: A Confectioner's Cookbook* — Jonathan Levin
  - AOSP docs: `source.android.com/docs/core/architecture` (Boot, Init, Binder, SELinux, Graphics, APEX)
- **Source Files to Read Directly in `~/sweet-os/kernel-src`:**
  - `arch/arm64/kernel/head.S`, `arch/arm64/kernel/entry.S`
  - `init/main.c` (`start_kernel`), `init/initramfs.c`
  - `kernel/fork.c` (`_do_fork`), `kernel/sched/fair.c`, `kernel/futex.c`, `kernel/bpf/verifier.c`
  - `mm/mmap.c`, `mm/memory.c` (`handle_mm_fault`), `mm/slub.c`
  - `fs/read_write.c`, `fs/binfmt_elf.c`, `fs/namei.c`
  - `drivers/usb/gadget/configfs.c`, `drivers/android/binder.c`, `drivers/gpu/drm/msm/`

---

## Appendix F — 52-Week Pacing Schedule (Beginner to Expert)

Assuming ~5–8 hands-on hours per week (adjust freely — never rush past a lab you can't explain!):

| Weeks | Phases | Milestone Reached |
|---|---|---|
| 1–2 | Phase 0 + Phase 1 | Safe backups, zero-libc `hello_raw` running on Snapdragon 732G, `minilib.h` ready |
| 3–4 | Phase 2 + Phase 3 | **Your own C PID 1 boots on `sweetin`!** Manual `/dev`, `ramoops` flight recorder |
| 5–7 | Phase 4 | Interactive USB CDC-NCM shell + file upload + HTTP dashboard + HID/FunctionFS |
| 8–11 | Phase 5 | Demand paging, `pagemap`, Kryo 470 cache hierarchy chart, custom `malloc()` |
| 12–15 | Phase 6 | Memory reordering caught live, false sharing, futex mutex, full latency table |
| 16–19 | Phase 7 | Raw `ext4` parser, `epoll_pwait`, toy VFS, **persistent Alpine ARM64 rootfs!** |
| 20–24 | Phase 8 | **120 Hz OLED bare-metal VT100 terminal**, multitouch, haptics, `sweettop` |
| 25–27 | Phase 9 | USB NAT internet, `AF_PACKET` sniffer, raw Netlink, `SCM_RIGHTS` |
| 28–31 | Phase 10 | **Your own compiled `sweet` 4.14 kernel!** Custom syscall, `kprobes`/`ftrace`/`PID_NS` |
| 32–36 | Phase 11 | Real `.ko` char driver, `/proc`, `sysfs`, `hrtimer` jitter, oops decoding |
| 37–40 | Phase 12 | `function_graph`, `kretprobe`, **hand-assembled eBPF + JIT dump**, `perf`, `LOCKDEP` |
| 41–43 | Phase 13 | **`sweetbox` container runtime in C**, `seccomp-bpf`, SELinux & mitigations |
| 44–46 | Phase 14 | Raw C **Binder** IPC against Android 16, `Zygote`, `SurfaceFlinger`, LineageOS anatomy |
| 47–52 | Phase 15–16 | **Ship your Capstone Project + multi-boot real Linux distros!** (Then pick from Appendix G!) |

---

## Appendix G — Future Exploration Backlog (Optional Deep-Dive Tracks)

Everything below is parked here on purpose — revisit this menu whenever something catches your eye, and expand any track into its own mini-lab sequence!

### Track G.1 — True No-Linux Bare-Metal Unikernel (Zero Kernel!) `[EXPERT]`
- **Prerequisites:** Phases 1, 2, 5, 6
- **What it is:** Instead of putting Linux `Image.gz` inside `boot.img`, put **your own freestanding ARM64 binary** as the `kernel` payload! ABL jumps straight to your `_start` at EL1 with MMU off and `x0 = dtb`.
- **What you build:**
  1. ARM64 startup assembly: check `CurrentEL`, mask DAIF IRQs, zero `.bss`, set stack pointer, install a 2 KiB-aligned `VBAR_EL1` exception vector table!
  2. Write ASCII directly into **`ramoops` at physical `0xB0000000`** (your bare-metal `printf`!).
  3. Reboot cleanly back to LineageOS via **PSCI `SYSTEM_RESET` (`0x84000009`) using `smc #0` (or `hvc #0`, per DT `/psci` `method`)!**
  4. Build your own **39-bit identity + kernel page table** in C and flip on `SCTLR_EL1.M` (MMU!), D-cache, and I-cache!
  5. Parse `x0` FDT (Device Tree) directly in freestanding C to discover RAM banks and `arch_timer`!
  6. *(Stretch)* Explore writing raw pixels directly to ABL's pre-initialized splash framebuffer (`cont_splash_mem` in DTS)!
- **Why it's mind-blowing:** Literally *nothing* between Qualcomm's bootloader and your C code — zero Linux!

### Track G.2 — Compilers, Debuggers, Emulators & Language Runtimes `[INTERMEDIATE -> EXPERT]`
- **Prerequisites:** Phases 1, 5
- **Ideas to pick from:**
  1. **Write your own `ptrace` Debugger (`sweetdbg`):** Attach to a test process (`PTRACE_ATTACH`), read/write registers (`PTRACE_GETREGSET`/`NT_PRSTATUS`), inject software breakpoints (`brk #0` = `0xd4200000`), single-step (`PTRACE_SINGLESTEP`), read memory (`/proc/<pid>/mem` or `PEEKDATA`), and unwind frame-pointer (`x29`/`x30`) stack traces!
  2. **Write a tiny ARM64 JIT Compiler:** Emit ARM64 machine words (`movz`/`add`/`mul`/`ret`) into `mmap(RW)`, flip to `mprotect(RX)` (W^X!), and execute! **Hit the famous ARM64 split I-cache / D-cache trap** — then fix it with `__builtin___clear_cache()` (inspect `dc cvau`, `dsb ish`, `ic ivau`, `dsb ish`, `isb`!).
  3. **Write a Mini Dynamic Linker (`dlopen`-style):** Parse ELF `PT_DYNAMIC`, apply `R_AARCH64_RELATIVE` / `R_AARCH64_GLOB_DAT` relocations, resolve symbols from hash tables, and call a function from a shared library without `ld-linux-aarch64.so`!
  4. **20-Line ARM64 Cooperative Green Threads / Coroutines:** Save/restore `x19–x30`, `sp`, and SIMD `d8–d15` to switch between 10,000 lightweight fibers in **nanoseconds** with zero kernel syscalls!
  5. **Bare-Metal Emulator:** Write a clean **6502, Chip-8, Game Boy, or minimal RISC-V (`RV32I`)** emulator in C running at 120 FPS on your Phase 8 OLED display (touchscreen controls + `aw8624` haptics!).
  6. **Rust `no_std` & Rust-for-Linux Track:** Rewrite `hello_raw` / `init_v1` in Rust (`#![no_std]`, `#![no_main]`, raw `svc #0` via `core::arch::asm!`), compare binary size + `llvm-objdump` output against C — and explore a minimal **Rust-for-Linux** module on a modern `6.x` kernel!

### Track G.3 — Physical-World Hardware Playground (Unique to `sweetin`!) `[INTERMEDIATE -> ADVANCED]`
- **Prerequisites:** Phases 3, 4, 8
- **Verified hardware nodes waiting for you on `sweetin`:**
  1. **IR Blaster Remote Control (`/dev/lirc0`, char `246:0`):** Send raw infrared carrier frequencies (38 kHz!) & pulse/space timings (`LIRC_SET_SEND_CARRIER`, `write()` integer array in microseconds!) from C to control a real TV, AC, or fan!
  2. **LEDs & Camera Torch (`/sys/class/leds/`):** Blink `blue`, `green`, `mmc0::`, and pulse `led:torch_0` / `led:torch_1` (Morse-code beacon or visual kernel panic/heartbeat indicator!).
  3. **USB Host / OTG Mode (`CONFIG_USB_DWC3_DUAL_ROLE=y` + `CONFIG_USB_XHCI_HCD=y`):** Flip `a600000.dwc3` from *Gadget* -> *Host* (with a USB-C OTG adapter/hub), enumerate a USB mouse, keyboard, flash drive, or microcontroller, and write a raw userspace USB driver using `usbdevfs` / `libusb`!
  4. **Direct Audio Synthesizer (`ALSA` / `TinyALSA` on `/dev/snd/*`, char `116:*`):** Generate sine/square/FM-synth waves in C and stream PCM ring buffers directly to the speaker/headphone jack — learn period sizes, latency, and audio **XRUN** underruns!
  5. **Camera / V4L2 (`/dev/video0–2, 32–34`, char `81:*`):** Explore the `VIDIOC_QUERYCAP`, `REQBUFS`, `mmap`, `QBUF`/`DQBUF` streaming buffer-queue API and Qualcomm's ISP/CamX pipeline!
  6. **IMU Sensor Fusion + Live 3D OLED Horizon:** Sample raw accelerometer & gyroscope data (`IIO` / sensors), write a complementary or Madgwick filter in C, and render a buttery-smooth 120 Hz artificial horizon reacting to tilting the phone!
  7. **Power & Milliwatt Energy Profiler:** Sample `/sys/class/power_supply/battery/voltage_now * current_now` while sweeping Silver vs Gold cores, 60 Hz vs 120 Hz, OLED brightness (`panel0-backlight`), and CPU idle states — compute real **energy per million instructions (mJ/Minst)**!

### Track G.4 — Deeper Networking, Zero-Copy I/O & Graphics `[ADVANCED]`
- **Prerequisites:** Phases 4, 8, 9
- **Ideas to pick from:**
  1. **Userspace TCP/IP Stack Over `TUN/TAP` (`CONFIG_TUN=y`!):** Open `/dev/net/tun` and write your own ARP, IPv4, ICMP, and minimal **TCP state machine** (`SYN` -> `SYN-ACK` -> `ACK` -> seq/ack window -> retransmit timer -> `FIN`) in pure C! Test it with real `curl` and `ping` from the host!
  2. **Zero-Copy High-Throughput I/O:** Benchmark `read()`/`write()` vs `sendfile()`, `splice()`, `vmsplice()`, and `AF_PACKET` **`TPACKET_V3`** shared mmap ring buffers over USB-C!
  3. **Custom Software Window Compositor:** Turn Phase 8's single full-screen canvas into overlapping, draggable, resizable windows with alpha blending, damage/dirty-rect tracking, and 120 Hz touch focus!
  4. **Raw Wayland Wire-Protocol Client (Zero `libwayland`!):** Connect directly to a Wayland compositor (e.g., `sway`/`weston` in Phase 16!) over `$WAYLAND_DISPLAY` (`AF_UNIX`), speak the binary `(object_id, opcode+size)` protocol in C, allocate a pixel buffer with `memfd_create (279)`, pass it via **`SCM_RIGHTS`**, and paint a window!
  5. **Open-Source GPU Compute / Rendering (Freedreno / Turnip):** Once running mainline `6.x`, explore Vulkan/OpenGL ES directly on **Adreno 618** without Qualcomm's proprietary KGSL blobs!

### Track G.5 — Fuzzing, Virtualization, Reproducibility & Firmware Forensics `[ADVANCED -> EXPERT]`
- **Prerequisites:** Phases 10, 11, 13
- **Ideas to pick from:**
  1. **Fuzz Your *Own* Kernel Driver (Mini-`syzkaller`):** Write a C mutation fuzzer bombarding your Phase 11 `/dev/sweetring` `open`/`read`/`write`/`poll`/`ioctl` handlers from 8 threads simultaneously with random sizes, bogus pointers, `O_NONBLOCK`, and concurrent `close()`! Decode every crash via `ramoops` + `KASAN`/`LOCKDEP`!
  2. **EL1 vs EL2 Hypervisor Reality Check:** Check whether Qualcomm TrustZone/Gunyah locks `sweetin` to EL1 (`KVM` is `n` in prebuilt `4.14`, and no `kvm`/`hyp mode` message printed at boot). Study how ARM64 Stage-2 page tables, `vGIC`, and trap-and-emulate virtualization work in `arch/arm64/kvm/` (and test real KVM on your Arch laptop or QEMU!).
  3. **Automated Reproducible Build + QEMU Smoke-Test CI:** Write a single `Makefile` / `justfile` that builds SweetOS reproducibly, boots ARM64 userspace/kernel in `qemu-system-aarch64` to assert `"SWEETOS ALIVE"` automatically on every commit, and only then outputs `test-boot.img`!
  4. **Read-Only Qualcomm Firmware Forensics:** Inspect signed ELF firmware blobs (`modem`, `dsp`, `abl`, read-only copies!) using `llvm-readelf -h -l` and `strings` to see how Qualcomm packages separate RTOS/microkernel images alongside Linux on the same SoC!

### Track G.6 — Quick "What Should I Try Next?" Picker
| If you're craving... | Jump to... |
|---|---|
| *"I want zero Linux at all — pure silicon!"* | **Track G.1** (Bare-metal unikernel + PSCI + `ramoops`) |
| *"I want to see machine code & compilers come alive!"* | **Track G.2** (`sweetdbg` `ptrace` + ARM64 JIT + green threads) |
| *"I want to control real physical stuff!"* | **Track G.3** (IR blaster `/dev/lirc0`, torch LEDs, USB Host, ALSA synth, IMU) |
| *"I want deep networking or GUI protocol mastery!"* | **Track G.4** (Userspace TCP/IP stack + raw Wayland client) |
| *"I want to break drivers & build bulletproof infra!"* | **Track G.5** (Driver fuzzer + EL2/KVM study + QEMU CI) |

---

## Appendix H — Post-Completion Career & Qualcomm BSP Track (Group 2)

> **Purpose:** Everything here goes *beyond* `sweetin` (non-phone, QEMU, build-system, hardware-bench, and interview-prep topics requested by **Qualcomm Bangalore** and similar Linux Kernel / Core BSP / Embedded Firmware roles). **Park this until you finish Phases 0–16** — then turn any module below into its own mini-syllabus!

### H.1 Embedded Linux Build Systems (`Buildroot` & `Yocto / OpenEmbedded`)
- **Buildroot** *(runs comfortably locally on 84 GiB free disk!)*: Generate a custom ARM64 kernel + rootfs + toolchain + SDK with `make menuconfig` and custom packages (`Config.in` + `.mk`).
- **Yocto Project / OpenEmbedded** *(needs larger disk / cloud VM)*: BitBake syntax, `.bb` / `.bbappend` recipes, layers (`meta-*`), `devtool`, `MACHINE` configs, and generating reproducible SDKs & OTA images.

### H.2 Real-Time Operating Systems (`FreeRTOS` / `Zephyr` / `ThreadX` Concepts)
- Understand why Qualcomm's modem/DSP/sensor co-processors run RTOSes (`QuRT` / `ThreadX`) instead of Linux: hard real-time determinism, tiny RAM footprint (KiB!), no MMU or simple MPU, tickless idle, priority inheritance, ISR-to-task queues/notifications.
- Hands-on option: Build & run a **Zephyr** or **FreeRTOS** multi-task + ISR demo inside **`qemu-system-arm`** (or on a cheap STM32 / ESP32 board later!).

### H.3 Standalone Bootloaders & ARM Server Standards (`U-Boot`, `UEFI / EDK2`, `ACPI`)
- **`U-Boot`:** Build and boot a Linux kernel + DTB inside `qemu-system-aarch64` using `extlinux.conf` / FIT images.
- **`UEFI / EDK2` + `ACPI`:** Write a tiny "Hello UEFI" `.efi` app, inspect ACPI tables (`acpidump` / `iasl` on your Arch laptop!), and learn **Arm SystemReady / BSA / SBSA / FWTS** compliance standards (frequently mentioned in Qualcomm Bangalore server/compute BSP JDs!).

### H.4 Hardware Lab Bench Tooling (Beyond USB-C Phone)
- Reading full board **schematics** & peripheral **datasheets** (`I2C`, `SPI`, `UART`, `CAN`, `PCIe` timing diagrams & pinmux).
- **`OpenOCD` + `GDB`** over **JTAG / SWD** (halting a real MCU or QEMU core, setting hardware watchpoints, inspecting registers before any OS runs).
- **Logic analyzers** (`sigrok` / PulseView) to decode real `I2C`/`SPI`/`UART` wire waveforms.

### H.5 Hardware Virtualization Lab (On Your Arch `x86-64` Laptop!)
- Because `sweetin` locks EL2, do hands-on hypervisor labs on your laptop (`Intel VT-x` / `KVM`!):
  - Run minimal Linux VMs with **`QEMU` + `KVM`** (`-enable-kvm`, `-s -S` kernel GDB stub!)
  - Study **`virtio`** paravirtualized drivers, **Stage-2 / EPT** paging, and **Firecracker** microVMs!

### H.6 Qualcomm Bangalore Interview Gauntlet
- **DSA for Systems (in C/C++):** Arrays, strings, linked lists (reverse, Floyd cycle detection, merge), stacks/queues (thread-safe circular buffer!), binary trees, hash maps, sorting, and **heavy bit manipulation** (bit count, endian swap, power-of-2, aligning addresses up/down to `PAGE_SIZE`!).
- **Modern C++ Essentials** *(for Android HAL / framework roles)*: RAII, `unique_ptr`/`shared_ptr`, move semantics, vtables/virtual destructors, STL containers, `std::mutex`/`std::atomic`.
- **Live Debugging Scenarios (practice out loud!):**
  - *"Random segfault in production — how do you narrow it down?"*
  - *"System deadlocks intermittently across 2 cores — walk through your diagnosis."*
  - *"What can and cannot execute inside an ISR vs a threaded IRQ vs a workqueue?"*
  - *"Spinlock vs mutex vs semaphore vs RCU — pick one for each scenario."*
  - *"Memory leak vs OOM vs fragmentation — how do you tell them apart on Linux?"*
  - *"Board boot suddenly got 3 seconds slower — how do you bisect it?"*
- **Mock rubric:** Explain *mechanism + trade-off + real example from your `sweetin` repo* for every answer!

---

*Ready to start? Open Phase 0, Lab 0.2 — take your verified golden backups first, then go make Snapdragon 732G run your very own PID 1!*
