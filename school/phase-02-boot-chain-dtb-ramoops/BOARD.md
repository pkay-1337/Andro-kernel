# Phase 2 — Boot Chain Forensics, `boot.img` v2, Device Trees & `ramoops` (BOARD)

> **Status:** DONE (`11/11`)! · **Next Chapter:** Phase 3 (`school/phase-03-first-os-pid1-initramfs/`) ·
> **Updated:** 2026-12-28
> **Safety Note:** Read-only work on our **backup copy** `school/phase-00-lab-setup/backups/boot.img`!
> Remember: broken Vol+/Vol- keys -> NEVER `fastboot flash boot` or `fastboot flash recovery`!

---

## Phase 2 Roadmap (6 Labs + `2.B` Zoom-Out = 11 Checkboxes)

| Step | What You'll Build / Discover |
|---|---|
| **2.B** | Zoom out: compare UEFI PC / Android / U-Boot SBC / RISC-V `OpenSBI`, ACPI vs DT, Secure Boot vs AVB |
| **Lab 2.1** | Write Python `inspect_bootimg.py` to parse `boot.img` v2 & extract `kernel`, `ramdisk`, `dtb` |
| **Lab 2.2** | Unpack & dissect LineageOS 23.2's real `ramdisk.cpio.gz` (see how tiny stage-1 Android is!) |
| **Lab 2.3** | Split big-endian `0xd00dfeed` `dtb.img` blobs + decompile with `dtc` (`sweet.dts`!) |
| **Lab 2.4** | Test `ramoops` (`pstore`) live across a warm `adb reboot` |
| **Lab 2.5** | Decode the 64-byte ARM64 `Image` header (`ARMd`) & ABL-injected `cmdline` |
| **Lab 2.6** | *(BSP Career Drill)* TrustZone (`EL3`/`S-EL1`) handoff map + `initcall_debug` boot profiling |

---

## Big Picture — Every Nanosecond From Power Button to PID 1

When you press the Power button on `sweetin`, **Linux does NOT exist yet.** Four stages hand off the
baton, each one waking up a little more hardware:

```text
  [Power Button Pressed]
         |
         v
  1. PBL (Primary Boot Loader — burned into silicon Mask ROM, immutable)
         |-- Wakes tiny SRAM & checks normal boot vs EDL 9008 rescue
         |-- Verifies RSA signature & loads XBL from UFS flash
         v
  2. XBL (eXtensible Boot Loader — UEFI-based)
         |-- Turns on 6 GiB LPDDR4X RAM, PMIC voltages, UFS storage
         |-- Loads TZ (TrustZone EL3), AOP (Always-On Proc), Hyp (EL2)
         |-- Verifies & loads ABL
         v
  3. ABL (Android Boot Loader — Little Kernel / UEFI DXE)
         |-- Implements `fastboot` USB protocol over a600000.dwc3!
         |-- Reads `boot` partition (OR receives image via `fastboot boot` into RAM!)
         |-- Parses `ANDROID!` v2 header -> places kernel, ramdisk, dtb into DRAM
         |-- Applies matching DTBO overlay + appends `/chosen` bootargs (serial, panel, hwc)
         |-- Jumps to Linux `stext` with:
         |     x0 = physical address of FDT (DTB),  MMU OFF,  IRQs OFF!
         v
  4. Linux Kernel (`arch/arm64/kernel/head.S` -> `start_kernel()`)
         |-- Turns on MMU (`ttbr0_el1`/`ttbr1_el1` + `isb`!), sets `vbar_el1` (.align 11!)
         |-- Reads DTB (CPUs, RAM banks, GICv3, timers, USB, UFS, DRM OLED)
         |-- Unpacks gzipped CPIO `initramfs` -> launches `/init` as PID 1 in EL0!
```

> **Aha moment:** Now you finally see *why* `fastboot boot my.img` is 100% safe! **ABL simply
> downloads your `boot.img` straight into DRAM over USB instead of reading `/dev/block/sde49`**,
> parses the exact same `ANDROID!` header, and jumps to it — flash is **never touched**!

---

## Lab 2.1 — `inspect_bootimg.py` `[DONE!]`

### (a) Real-World Problem & Context FIRST
In **Phase 3**, we are going to pack our own pure-C PID 1 into a `boot.img` v2 and boot it directly
on `sweetin`! Before we build one, let's **crack open the real working `boot.img` sitting in
`school/phase-00-lab-setup/backups/boot.img`** — reading every field, decoding `os_version` with
our **Phase 1B bit-masking skills (`FIELD_GET`!)**, extracting `kernel`, `ramdisk.cpio.gz`, and
`dtb.img`, and spotting the official **`ARMd`** magic inside the decompressed Linux kernel!

### (b) Exact `boot.img` Header v2 Byte Layout (Page 0 = `4,096` Bytes!)
```text
  Offset   Size  Type   Field
  ------   ----  ----   --------------------------------------------------------
  0x000      8   8s     magic          ("ANDROID!" — verify first!)
  0x008      4   I      kernel_size    (bytes — padded UP to 4096 on disk!)
  0x00C      4   I      kernel_addr    (offset from RAM base 0x80000000)
  0x010      4   I      ramdisk_size   (bytes — padded UP to 4096 on disk!)
  0x014      4   I      ramdisk_addr
  0x018      4   I      second_size    (0 on sweetin)
  0x01C      4   I      second_addr
  0x020      4   I      tags_addr
  0x024      4   I      page_size      (4096 on sweetin!)
  0x028      4   I      header_version (2 on sweetin!)
  0x02C      4   I      os_version     (packed bits — decode below!)
  0x030     16   16s    name
  0x040    512   512s   cmdline
  0x240     32   32s    id             (SHA digest)
  0x260   1024   1024s  extra_cmdline
  0x660      4   I      recovery_dtbo_size   (0 on sweetin)
  0x664      8   Q      recovery_dtbo_offset (0 on sweetin)
  0x66C      4   I      header_size    (1660 on sweetin!)
  0x670      4   I      dtb_size       (bytes — padded UP to 4096 on disk!)
  0x674      8   Q      dtb_addr
```
*Total header bytes = `0x67C` = **`1,660`** bytes (zero-padded out to page 0 = `4,096` bytes)!*

**How each payload sits on disk (aligned up to `page_size = 4096`!):**
```text
  [ Page 0: Header v2 (4096 B) ]
  [ Kernel pages:  ALIGN_UP(kernel_size,  page_size) ]  <-- exact bytes [off : off + kernel_size]
  [ Ramdisk pages: ALIGN_UP(ramdisk_size, page_size) ]
  [ Second pages:  ALIGN_UP(second_size,  page_size) ]  (0 bytes here)
  [ RecDTBO pages: ALIGN_UP(rec_dtbo_sz,  page_size) ]  (0 bytes here)
  [ DTB pages:     ALIGN_UP(dtb_size,     page_size) ]
```

**How `os_version` packs Android version + security patch date into ONE 32-bit int (Phase 1B!):**
```text
  Bits 31..25 (7b) = major (A)       Bits 10..4 (7b) = patch year - 2000 (Y)
  Bits 24..18 (7b) = minor (B)       Bits  3..0 (4b) = patch month (M)
  Bits 17..11 (7b) = patch (C)
  (Note: top 21 bits = version A.B.C; bottom 11 bits = YYYY-MM!)
```

### (c) Prediction Box `[PENDING]`
1. Using `os_version = 0x200001ac` (from our Phase 0 header probe!), what **Android version** and
   **patch year-month** will your bit-field decoder print?
2. Look at `ALIGN_UP(size, page_size)`: if `kernel_size` is `18,439,569` bytes and `page_size` is
   `4,096`, how many **pages** does the kernel occupy on disk (`(size + 4095) // 4096`), and where
   does `ramdisk` start?
3. When you decompress `kernel` (`zcat kernel | head -c 64`), bytes `56..59` (`0x38..0x3B`) spell a
   famous 4-letter ARM64 magic — and notice **`boot.img` is `134,217,728` B (128 MiB)** while
   `kernel + ramdisk + dtb` is only ~20 MiB. What fills the remaining ~108 MiB?

### (d) Skeleton + Build Steps (`school/phase-02-boot-chain-dtb-ramoops/inspect_bootimg.py`)
Write `inspect_bootimg.py` yourself using our **Phase 1 `struct.unpack_from`** + **Phase 1B bit
shifts**! (Ask if you want a skeleton file written for you too!)
- Open `school/phase-00-lab-setup/backups/boot.img` (`Path.read_bytes()` or `open(..., "rb")`).
- Unpack with format **`"<8s10I16s512s32s1024sIQIIQ"`** — verify `struct.calcsize(FMT) == 1660`!
- Assert `magic == b"ANDROID!"` and `header_version == 2`.
- Decode `os_version` using `(v >> shift) & ((1 << width) - 1)`!
- Helper: `def align_up(n, p): return (n + p - 1) & ~(p - 1)` (exact same formula as `bitops.h`!).
- Extract `kernel`, `ramdisk.cpio.gz`, and `dtb.img` into `school/phase-02-boot-chain-dtb-ramoops/ref/`!
- Verify:
  ```bash
  file ref/kernel ref/ramdisk.cpio.gz ref/dtb.img
  zcat ref/kernel | head -c 64 | od -Ax -tx1z
  ```

**Verified Results on `sweetin`'s Real `boot.img` (`134,217,728` B / 128 MiB!):**
- `magic = "ANDROID!"`, `page_size = 4096`, `header_version = 2`, `header_size = 1660`
- `os_version = 0x200001ac` -> **Android `16.0.0`, patch `2026-12`** *(after catching `+` beats `&`!)*
- `ref/kernel`: `18,439,569` B gzip -> **`46,581,776` B** raw (`ARMd` at `0x38`, `text_offset=0x80000`)
- `ref/ramdisk.cpio.gz`: `1,560,897` B gzip -> **`3,473,476` B** raw
- `ref/dtb.img`: **`346,902` B** — `Device Tree Blob version 17`!
- Trailing unused bytes inside 128 MiB partition: **`113,860,608` B** (~108.6 MiB of zero padding!)

**Legendary Bug Caught (`inspect_bootimg.py` line 42):**
```python
year = (v >> 4) & ((1 << 7) - 1) + 2000    # BUG! '+' binds tighter than '&'!
# Evaluates as: 26 & (127 + 2000) = 26 & 2127 = 10  (printed "10-12"!)
year = ((v >> 4) & ((1 << 7) - 1)) + 2000  # FIX! -> 26 + 2000 = 2026!
```
*(Exact same precedence trap exists in **C** — always parenthesize `&` next to `+` or `==`!)*

---

## Lab 2.2 — Dissect Android 16's Real `ramdisk.cpio.gz`! `[DONE!]`

### (a) Real-World Problem & Context FIRST
When Linux boots, it doesn't mount your giant encrypted `/data` or `/system` partitions first — it
needs **one tiny temporary filesystem unpacked straight into RAM** (`initramfs`, stored as a
gzipped **`cpio newc`** archive inside `boot.img`) containing `/init` (PID 1)!
In **Phase 3**, we'll build our *own* `initramfs.cpio.gz` containing only a ~10 KiB C `/init`!
Before we do, let's crack open **LineageOS 23.2's real `ramdisk.cpio.gz`** to see how shockingly
small Android's first boot stage really is!

### (b) What to Expect Inside
- Only a handful of files/folders: **`/init`** (Android's stage-1 `init` binary!), `fstab.*`,
  `first_stage_ramdisk/`, `debug_ramdisk/`, `system/`, `dev/`, `proc/`, `sys/`!
- Remember: `cpio` is just a dead-simple tape archive format concatenating `[ASCII header][filename]
  [file bytes]` over and over (we'll literally write our own `mkcpio.py` in Phase 3!).

### (c) Prediction Box `[VERIFIED!]`
1. Roughly how big is Android 16's `/init` binary inside `ramdisk.cpio.gz` (kilobytes or
   megabytes — and will it be **static** or dynamically linked with `/system/bin/linker64`)?
   > *small under 100 kb and ofc staticly linked*
   > **Static -> NAILED IT!** (No `/system/bin/linker64` yet!) **Size -> SURPRISE:** Android 16's
   > `/init` is **`3,461,152` B (`3.30 MiB`!)** — statically bundles Bionic, C++, `libfs_mgr`, AVB,
   > dynamic partitions, and SELinux setup! Our Phase 3 pure-C `/init` will be **~10 KiB (~340x
   > smaller!)**.
2. When you run `zcat ref/ramdisk.cpio.gz | cpio -t`, what top-level items do you expect to see?
   > *you spoiled it on top, i had no idea though, system/ proc/ sys/*
   > *(Fair roast — won't spoil predictions in `(b)` again!)* Actual total: **just 3 files** (`init`,
   > `fstab.default`, `fstab.emmc`) + **7 empty mount-point dirs** (`debug_ramdisk`, `dev`,
   > `metadata`, `mnt`, `proc`, `second_stage_resources`, `sys`)! *(Notice `system/` isn't even in
   > stage-1 ramdisk on modern Android!)*

**Verified Output (`ref/android-ramdisk`):**
- `init`: `3,461,152` B — `ELF 64-bit LSB executable, ARM aarch64, statically linked, stripped`
- `fstab.default` (`5,445` B) & `fstab.emmc` (`5,432` B) — partition mount tables!

---

## Lab 2.3 — Decompile Qualcomm's Device Tree with `dtc`! `[DONE!]`

### (a) Real-World Problem & Context FIRST
On your Arch laptop (x86-64 PC), hardware sits on **PCIe/USB** and politely tells Linux *"hi, I'm
an Intel NVMe SSD, here are my addresses."* On an **ARM phone SoC** like your Snapdragon 732G, most
chips (USB controller `dwc3`, UFS flash `ufshc`, touch `goodix_ts`, haptics `aw8624`, RAM banks,
`ramoops`) are soldered onto internal silicon buses with **zero self-discovery!**

So Qualcomm compiles a giant binary map called the **Device Tree Blob (`.dtb`)** — and `ABL` hands
its physical RAM address to Linux in register **`x0`** right as the kernel wakes up!
Every `.dtb` starts with this **big-endian** header (remember Phase 1B `bswap32` + `>` in Python!):
```text
  Offset  Size  Endian  Field
  0x00     4     >I     magic      = 0xd00dfeed  (bytes on disk: d0 0d fe ed!)
  0x04     4     >I     totalsize  = total bytes of this FDT blob
  ...
```
In human-readable text (`.dts`), each hardware device looks like a tree node:
```dts
ufshc@1d84000 {
    compatible = "qcom,ufshc";   /* Linux matches THIS string to a driver! */
    reg = <0x01d84000 ...>;      /* physical MMIO register address & size! */
    interrupts = <...>;          /* IRQ wire number on GICv3! */
    status = "okay";             /* "disabled" turns the device off! */
};
```

### (b) Prediction Box `[VERIFIED!]`
1. Inside `sweet.dts`, if you accidentally changed **one single character** of a node's
   `compatible = "qcom,..."` string, what would happen to that hardware device when Linux boots?
   > *that device probably won't work, essentially disabled* — **NAILED IT!** Driver `of_match_table`
   > misses silently, so the driver never probes and the hardware disappears!
2. Roughly how many lines of text will `sweet.dts` be?
   > *I expect thousands* — **EXACT!** **`17,079` lines** of real Snapdragon 732G hardware map!
3. What file inside `/proc/device-tree/` exposes `ABL`'s merged boot arguments?
   > **`/proc/device-tree/chosen/bootargs`** — `ABL` combines `boot.img`'s `cmdline` with its own
   > `androidboot.*` flags right inside `/chosen/bootargs`!

**Verified `ref/dtb.img` & `ref/sweet.dts` Results:**
- Big-endian header bytes: **`d0 0d fe ed`** (`0xd00dfeed`!) · **`00 05 4b 16`** = `346,902` B exact!
- **`ref/sweet.dts`:** **`17,079` lines**!
  - Line `4400`: `ufshc@1d84000` (internal UFS flash controller)
  - Line `13889`: `dwc3@a600000` (USB-C gadget/host controller — Phase 4!)
  - Line `15146`: `qcom,kgsl-3d0@5000000` (Adreno 618 GPU)

---

## Lab 2.4 — Test `ramoops` (`pstore`) Live! `[DONE — HUGE FINDING!]`

### (a) Real-World Problem & Context FIRST
In **Phase 3** (literally tomorrow!), we boot our very first pure-C PID 1 OS on `sweetin` — **with
no OLED console and no USB shell yet!** How on Earth will we read *"Hello from SweetOS PID 1!"* or
see why something panicked?!

Through **`ramoops`** (`pstore`) — `4 MiB` of reserved DRAM sitting at **`0xB0000000`** (`2 MiB`
for kernel `printk`/`kmsg` console + `2 MiB` for userspace `/dev/pmsg0` messages).
When a kernel crashes or warm-reboots, DRAM keeps its electric charge — so when LineageOS boots
back up, Linux exposes the *previous* boot's logs inside **`/sys/fs/pstore/`**!
Before we bet Phase 3 on `ramoops`, let's **actually test** what survives a normal `adb reboot`!

### (b) Prediction Box `[PENDING]`
1. If we write `"SWEET_RAMOOPS_TEST_12345"` to **`/dev/kmsg`** and `"SWEET_PMSG_TEST_67890"` to
   **`/dev/pmsg0`**, then run a clean **`adb reboot`**, do you predict:
   - **both** show up in `/sys/fs/pstore/`,
   - **only one** shows up (which one?), or
   - **neither** shows up?
   ig both should show up because they are close together in pstore.
   maybe userspace /dev/pmsg0 disappears.
2. Why does a **cold power-off** (pulling power / long hard shutdown) wipe `ramoops` while a **warm
   panic/reboot** preserves it?
   power off, RAM gone

### (c) Hands-On Commands (Live `sweetin` — 100% Safe!)
```bash
# 1. Write markers to kernel console ring (/dev/kmsg) and userspace pstore (/dev/pmsg0)
adb shell 'su -c "echo SWEET_RAMOOPS_TEST_12345 > /dev/kmsg; echo SWEET_PMSG_TEST_67890 > /dev/pmsg0"'

# 2. Warm reboot back into LineageOS (~25 seconds)
adb reboot

# 3. Once booted back into Android, inspect /sys/fs/pstore!
adb shell 'su -c "ls -la /sys/fs/pstore"'
adb shell 'su -c "grep -E \"SWEET_RAMOOPS_TEST|SWEET_PMSG_TEST\" /sys/fs/pstore/*"'
```

**Verified Finding — `/sys/fs/pstore` Was EMPTY! And `dmesg` Caught the Exact Reason:**
```text
[    0.218790] console [pstore-1] enabled
[    0.218837] ramoops: attached 0x400000@0xb0000000, ecc: 0/0
[    0.366430] PMIC@SID0 Power-on reason: Triggered from Hard Reset and 'cold' boot
```
- `ramoops` **IS** attached (`0xB0000000`, `console_size=2 MiB`, `pmsg_size=2 MiB`, `dump_oops=1`).
- **A clean `adb reboot` triggers a PMIC `Hard Reset and 'cold' boot`!** That cuts/resets DRAM
  power, wiping `0xB0000000` cleanly -> `/sys/fs/pstore/` comes up empty!
- **Why testing in Phase 2 was pure gold:** In Phase 3 (`fastboot boot`), we'll test whether a
  **panic warm reset** (`PANIC_TIMEOUT=5` / PID 1 exit) preserves `console-ramoops-0` — **AND**
  we'll also have **USB CDC-NCM (`dwc3@a600000`)** + **120 Hz OLED DRM** right behind it!
- *(Also verified: `nproc` jumped cleanly right back to **`8`** after reboot!)*

---

## Lab 2.5 — Decode ARM64 `Image` Header `ARMd` & `cmdline`! `[DONE!]`

### (a) Real-World Problem & Context FIRST
Remember `boot.img`'s `ref/kernel` (`18.4` MiB gzipped -> `46.6` MiB raw)? Once `ABL` decompresses
it into DRAM, **`ABL` needs to know where in RAM to load it, how big its runtime footprint is
(including `.bss`!), and whether it's little-endian or big-endian** — *before a single Linux
instruction runs!*

So Linux puts a **fixed 64-byte header** at byte `0` of every uncompressed ARM64 `Image`
(specified in `Documentation/arm64/booting.txt`):
```text
  Offset  Size  Type   Field          Meaning
  0x00     4    I      code0          Executable ARM64 branch instruction (`b stext`!)
  0x04     4    I      code1          Second instruction slot (or EFI PE stub offset!)
  0x08     8    Q      text_offset    Load offset past 2 MiB-aligned RAM base (0x80000 on 4.14!)
  0x10     8    Q      image_size     Effective RAM size kernel needs (incl. .bss!)
  0x18     8    Q      flags          Bit 0: endian (0=LE, 1=BE), Bits 2..1: page size!
  0x20    24    3Q     res2..res4     Reserved (0)
  0x38     4    4s     magic          "ARMd" (0x644d5241!)
  0x3C     4    I      res5           Reserved / PE/COFF offset
```
Notice bytes `0x00..0x07` are **real executable ARM64 code** (`00 00 8e 14` in your Lab 2.1 dump!)
— `ABL` literally jumps straight to byte `0` (`code0`), which **branches right over this 64-byte
header** to `stext` in `arch/arm64/kernel/head.S`!

### (b) Prediction Box `[PENDING]`
1. From your Lab 2.1 hex dump:
   ```text
   000000: 00 00 8e 14  00 00 00 00  00 00 08 00  00 00 00 00
   000010: 00 70 43 03  00 00 00 00  0a 00 00 00  00 00 00 00
   ```
   Decode **`flags = 0x0a`** (`0b1010`!) using:
   - Bit `0` = endianness (`0` = little-endian, `1` = big-endian)
   - Bits `2..1` = page size (`0` = unspec, `1` = `4K`, `2` = `16K`, `3` = `64K`)
   - Bit `3` = physical placement (`0` = low 2 MiB, `1` = anywhere!)
   What page size + endianness + placement does your kernel advertise?
   > *4k, little endianness, anywhere* — **100% BULLSEYE!!**
2. Compare `image_size` (`0x03437000` bytes!) vs uncompressed `ref/kernel` (`46,581,776` bytes =
   `0x02c6c010`!): why is `image_size` **`7.79 MiB` (`8,169,456` B) BIGGER** than the decompressed
   `Image` file? *(Think back to Phase 1 ELF!)*
   > *extra place for data in .bss probably* — **100% BULLSEYE!!** Kernel `.bss` + early page
   > tables take `0` bytes in `Image`, zero-filled by `head.S` at boot!

**Verified `ref/kernel` Header Decode (`llvm-mc` verified!):**
- `code0 = 0x148e0000` -> literally **`b #37224448`** (`b +0x2380000` = `35.5 MiB` into `head.S`!)
- `text_offset = 0x80000` (`512 KiB`) · `image_size = 54,751,232` B (`52.2 MiB`) · `magic = b'ARMd'`
- `flags = 0xa` (`0b1010`): `LE=True`, `page_size=4 KiB (bits=1)`, `place_anywhere=1`!

*(Note: `llvm-objdump` doesn't accept `-b binary`; use `echo "0x00 0x00 0x8e 0x14" | llvm-mc
-disassemble -triple=aarch64`!)*

---

## Lab 2.6 + `2.B` — TrustZone, `initcall_debug` & 4 Boot Flows! `[DONE!]`

### (a) Real-World Problem & Context FIRST (Why `EL3` & `initcall_debug` Show Up in BSP Jobs!)
Qualcomm phones don't just have `EL0` (apps) and `EL1` (Linux) — they have **four** ARM64 privilege
rings, **plus a separate Secure World** isolating fingerprints, DRM keys, and boot verification from
Linux itself (even root `uid=0` inside Linux **cannot** read TrustZone memory!):

```text
  Normal World (Non-Secure)             |  Secure World
  --------------------------------------+------------------------------------
  EL0: Apps / Android / your hello_raw  |  S-EL0: Trusted Apps (Keymaster,
       (uses `svc #0` -> EL1)           |         fingerprint, Widevine DRM!)
  EL1: Linux Kernel (4.14.357!)         |  S-EL1: QSEE (TrustZone OS)
  EL2: Hypervisor (QHEE / Gunyah / KVM) |
  --------------------------------------+------------------------------------
               EL3: Secure Monitor (TrustZone firmware — owns `PSCI`!)
                    (reached via `smc #0` — literally what parked cores 1..7!)
```
*Cool connection:* When you ran `echo 0 > .../cpu7/online`, Linux called **`smc #0`** up to **EL3**,
asking Qualcomm's TrustZone firmware to power-gate core 7!

### (b) `2.B` Beyond Your Phone — 4 Real Boot Flows Compared
| Platform | Firmware Stages | Kernel Payload | Hardware Map | Trust Chain |
|---|---|---|---|---|
| **x86 PC** | UEFI SPI -> `GRUB`/`systemd-boot` | `bzImage` + `initramfs` | **ACPI** (data + AML code) | UEFI Secure Boot + **TPM 2.0** |
| **Android (`sweetin`)** | `PBL` -> `XBL` -> `TZ`/`Hyp` -> `ABL` | `boot.img` v2 (`Image.gz` + `ramdisk`) | **DTB / DTBO** | Qualcomm RoT + **AVB** |
| **ARM SBC (RPi/BB)** | ROM -> `U-Boot` | `Image` / FIT image | **DTB** | Verified FIT (optional) |
| **RISC-V** | `ZSBL` -> **`OpenSBI`** (M-mode!) | `Image` + `initramfs` | **DTB** | Keyring / measured boot |

### (c) `initcall_debug` (How BSP Engineers Cut Seconds Off Boot Time!)
Every built-in driver registers an init function (`initcall` levels `0..7`). Adding **`initcall_debug`**
to the kernel `cmdline` (we'll do it live in **Phase 3 / Phase 10**!) makes Linux log the exact
millisecond start & duration of every single driver probe:
`calling dwc3_driver_init+0x0/0x... @ 1` -> `initcall dwc3_driver_init+0x0/... returned 0 after 12450 usecs`!

### (d) Quick Live Peek + 3 Check-Off Questions (Finish Phase 2!)
Run this quick read-only command on `sweetin` to inspect the **real boot timeline** right from `dmesg`:
```bash
adb shell 'su -c "dmesg | grep -E \"Booting Linux|Machine model|Freeing unused|Run /init\" | head -n 20"'
```
**Answer these 3 quick questions (no peeking!) to wrap Phase 2 (`11 / 11`!) and unlock Phase 3:**
1. Which instruction jumps `EL0 -> EL1` (syscall), and which jumps `EL1 -> EL3` (`PSCI` core off)?
   > *`svc #0` / `smc #0`* — **EXACT!**
2. What is the **big difference** between **ACPI** (x86 PC) and **Device Tree** (ARM phone)?
   > *no static dtb for a device, dynamic driver packages on acpi* — **Right idea!** DT is pure
   > static hardware data; **ACPI** adds executable **AML bytecode** run by the kernel dynamically!
3. In what privilege level does **Android root (`uid=0` / KernelSU)** run — and can even root read
   TrustZone (`S-EL1`) fingerprint keys directly?
   > *EL1, NO* — **Right on `NO`!** Tiny sharpen: normal `uid=0` root *processes* still run in
   > **`EL0`** (with root permission checks in `EL1`); KernelSU's kernel code runs in **`EL1`** —
   > and even `EL1` **cannot** touch TrustZone `S-EL1` memory directly!

**Verified Live Boot Timeline (`sweetin`):**
- `[0.000000] Booting Linux on physical CPU 0x0`
- `[1.467228] Freeing unused kernel memory: 6144K` (**`1.47 s`** to finish probing all built-in
  drivers, free `6 MiB` of `__init` code, and launch PID 1!)
    
---

## Live Discoveries & Gotchas
- **Lab 2.5 (`Image` header `ARMd`):** `code0 = 0x148e0000` -> `b #37224448` (`0x2380000`, `35.5
  MiB` into `head.S`!), `text_offset = 0x80000`, `image_size = 54,751,232` B (`7.79 MiB` larger than
  `46,581,776` B file -> kernel `.bss` + early page tables!), `flags = 0xa` (`4K`, LE, anywhere).
- **Lab 2.4 (`ramoops` live test):** `ramoops` IS attached (`0xB0000000`, `4 MiB`), **BUT** clean
  `adb reboot` triggers **`PMIC@SID0 Power-on reason: Hard Reset and 'cold' boot`**, wiping DRAM!
  `/sys/fs/pstore` comes up empty after normal reboot — panic warm-reset test moves safely to Phase 3
  (`fastboot boot`)! (`nproc` cleanly returned to `8`.)
- **Lab 2.3 (`dtb.img` -> `sweet.dts`):** `d0 0d fe ed` big-endian, `0x00054b16` = `346,902` B,
  **`17,079` lines** (`ufshc@1d84000` line `4400`, `dwc3@a600000` line `13889`,
  `qcom,kgsl-3d0@5000000` line `15146`). Confirmed `ABL` merges `boot.img` `cmdline` into
  `/proc/device-tree/chosen/bootargs`!
- **Lab 2.2 (`ramdisk.cpio.gz`):** Only **3 files** (`init` = **`3.30 MiB` static ARM64**,
  `fstab.default`, `fstab.emmc`) + **7 empty dirs** (`debug_ramdisk`, `dev`, `metadata`, `mnt`,
  `proc`, `second_stage_resources`, `sys`). No `system/` in stage-1!
- **Lab 2.1 (`inspect_bootimg.py`):** Extracted real `kernel` (`18.4` MiB gz -> `46.6` MiB raw,
  `ARMd` @ `0x38`), `ramdisk.cpio.gz` (`1.56` MiB -> `3.47` MiB), `dtb.img` (`346,902` B, FDT v17).
- **Precedence trap (`+` beats `&` in BOTH Python & C!):** `(v >> 4) & 127 + 2000` computed
  `26 & 2127 = 10` instead of `2026`! Always parenthesize bitwise `&`!

## Q&A (Confusions Cleared Up)

- **Q: Are the nodes in `sweet.dts` (`CPU0`, `l2-cache`, `ufshc`) actual drivers?**
  **A:** **NO — zero executable code lives in a `.dts`/`.dtb`!**
  - **Driver** = compiled **C code** inside the Linux kernel (`vmlinux` or `.ko`).
  - **Device Tree (`.dts`/`.dtb`)** = pure **hardware data** (like JSON!) telling Linux *"here is
    the exact silicon wired into this board!"*
  - Decoding your `sweet.dts` top section:
    - **`/`:** The SoC itself (`SDMMAGPIE`, PMIC power chip `PM6150`).
    - **`#address-cells` / `#size-cells`:** How many 32-bit cells make up one address/size (`2` =
      64-bit!). `cpus` uses `#size-cells = <0>` because a core ID has no byte size.
    - **`CPU0: cpu@0 .. cpu@300`:** Physical cores (`reg` = ARM64 `MPIDR_EL1` core ID!).
    - **`enable-method = "psci"`:** *"Wake sleeping cores via `PSCI` (`smc #0` to TrustZone EL3!)."*
    - **`phandle`:** Numeric ID / pointer! Every core has its own `l2-cache` (`0x04`, `0x07`, `0x08`,
      `0x09`), and all point `next-level-cache = <0x06>` to the **single shared `L3_0` cache**!
    - **`capacity-dmips-mhz`:** Relative speed score for Linux's scheduler (`0x400` = `1024`).
    - **`compatible`:** Matching tag Linux compares against real driver C code (`of_match_table`)!

## Key Takeaways (Updated as Phase 2 Progresses)
- **Boot chain:** `PBL` -> `XBL` -> `TZ`/`Hyp` -> `ABL` -> `head.S` (`x0 = DTB`, `MMU OFF`) -> PID 1
  (`/init` in `EL0`!). `fastboot boot` hands `boot.img` to `ABL` in RAM — flash untouched!
- **`boot.img` v2:** `1,660` B header (`<8s10I16s512s32s1024sIQIIQ`), `4 KiB` aligned payloads;
  Android `16.0.0`, patch `2026-12` (caught `+` beats `&` precedence bug!).
- **Android stage-1 `ramdisk.cpio.gz`:** Just **3 files** (`3.30 MiB` static `/init`, 2 `fstab`s)
  + 7 empty dirs! Our Phase 3 C `/init` will be **~10 KiB (>300x smaller!)**.
- **Device Tree (`.dtb`/`.dts`):** Pure hardware address book (`d0 0d fe ed` big-endian, `17,079`
  lines); `phandle` links nodes (L2 -> shared L3!), `compatible` binds drivers; `ABL` merges
  `cmdline` into `/chosen/bootargs`.
- **Live `PSCI` & `ramoops` proofs:** Hot-unplugged `cpu1..7` live (`nproc = 1`, felt lag!); clean
  `adb reboot` triggers `PMIC Hard Reset / cold boot`, wiping `0xB0000000` (test panic warm-reset
  in Phase 3!).
- **`ARMd` header & privilege rings:** `code0 = 0x148e0000` (`b #37224448`), `7.79 MiB` `.bss`/
  pgtables, `4K` LE anywhere. `svc #0` -> `EL1`, `smc #0` -> `EL3` (`PSCI`); even `EL1` can't read
  `S-EL1` TrustZone keys!
