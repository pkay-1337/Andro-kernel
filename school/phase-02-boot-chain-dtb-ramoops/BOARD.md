# Phase 2 — Boot Chain Forensics, `boot.img` v2, Device Trees & `ramoops` (BOARD)

> **Status:** In Progress · **Current Lab:** Lab 2.1 (`inspect_bootimg.py` — Crack Open `boot.img`!) ·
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

## Current Experiment — Lab 2.1 (`inspect_bootimg.py`) `[SAFE-RAM]`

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

---

## Live Discoveries & Gotchas
*(Will fill in as we dissect `boot.img`, `ramdisk`, `dtb.img`, and test `ramoops`!)*

## Q&A (Confusions Cleared Up)
*(Will grow as questions come up!)*

## Key Takeaways (Updated as Phase 2 Progresses)
*(Will distill each lab's proof right here!)*
