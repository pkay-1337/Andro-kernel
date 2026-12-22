# Phase 0 — Lab Setup, Safety & The Map of the House (BOARD)

> **Status:** DONE (9/9) · **Completed:** 2026-12-22 · **Next:** `school/phase-01-freestanding-c-syscalls/`!
> **Welcome to Class 0!** Keep this file open in your editor. I'll write diagrams, explanations, and experiments right here — and keep chat short.

---

## Big Picture — Why Learning on a Phone Feels Weird at First (and Why It's Awesome)

Think of a normal **computer** like a house you rent with a standard breaker box:
- On your **Arch laptop (PC)**, there's a BIOS/UEFI menu, a screen that prints text before the OS even starts, a keyboard plugged right in, and a big drive with `GPT` partitions.
- On your **phone (`sweetin`)**, imagine a sleek apartment where the doors are sealed shut, there's **no screen text mode yet**, **no plug-in keyboard**, and **one tiny hallway** — the USB-C cable!

The good news? Someone already unlocked the front door (`orange` bootloader), and Qualcomm's bootloader gives us a **magic trick**: **`fastboot boot`**.

```
  Normal boot:     Power on -> Bootloader reads `boot` partition on flash -> runs Android
  fastboot boot:   Power on -> Bootloader grabs OUR image over USB -> puts it in RAM -> runs IT!
                                                                      ^
                                       Flash chip is NOT modified! Reboot = LineageOS is right back!
```

Think of **`fastboot boot`** like testing a blueprint as a **hologram in RAM** instead of knocking down a real wall in your house. If our hologram crashes? The phone dumps a **black-box recording (`ramoops` at `0xB0000000`)**, waits **5 seconds**, and wakes right back up into untouched LineageOS 23.2!

---

## 0.B Beyond Your Phone — Zooming Out to All Computers

Before we zoom in on `sweetin`, remember how the whole computing world splits up:

| Machine Type | Boot Firmware | Disk Layout | How OS Discovers Hardware |
|---|---|---|---|
| **Old PC** | `BIOS` (1981!) | `MBR` (max 4 primary partitions, 2 TiB limit) | Fixed legacy ports + `PCI` |
| **Your Arch Laptop** | `UEFI` | `GPT` (128+ partitions, huge drives, `/boot` ESP) | `PCIe` (plug-and-play) + **`ACPI`** tables |
| **Most Modern Phones** | Vendor ROM + `XBL`/`ABL` | `GPT` **A/B slots** (`boot_a` & `boot_b` for safe updates) | **`Device Tree (DTB)`** |
| **Your `sweetin`** | `PBL` -> `XBL` -> `ABL` | `GPT` **A-only** (1 `boot`, separate `recovery`!) | **`Device Tree (DTB)`** |
| **RISC-V Boards** | `ZSBL` -> `OpenSBI` | `GPT` / SD card | **`Device Tree (DTB)`** |

**CPU Families (ISAs) in one glance:**
- **`x86-64`** (your Arch laptop): Variable-length instructions, decades of PC history.
- **`ARM64` (`AArch64`)** (your phone, Apple Silicon, cloud Graviton servers): Fixed 32-bit instructions, super power-efficient.
- **`RISC-V`**: Open-source instruction set anyone can build chips with — spiritually very close to ARM64!

*(Everything you learn in Phases 1–16 transfers straight across all three!)*

---

## Partition Safety Map — Know Every Room Before Touching a Switch

Your phone's internal UFS flash chip is sliced into named partitions (`/dev/block/by-name/*`). Treat them like four colored zones:

```
  [RED — IRREPLACEABLE]   modemst1, modemst2, persist, fsg, cdt
                          Factory IMEI, radio & sensor calibration unique to YOUR phone.
                          If lost, nobody on Earth can download a replacement.
                          RULE: BACK UP NOW. NEVER WRITE, ERASE, OR FORMAT.

  [RED — BOOTLOADER]      xbl*, abl*, aop*, tz, cmnlib*, keymaster
                          The hardware boot chain before Linux even wakes up.
                          Breaking these = hard brick (special EDL 9008 recovery).
                          RULE: NEVER TOUCH.

  [YELLOW — BOOT/RESCUE]  boot (sde49, 128M), dtbo (sde45, 32M),
                          vbmeta* (128K each), recovery (sda30, 128M = OrangeFox!)
                          RULE: BACK UP. Use `fastboot boot` in RAM, NOT `fastboot flash`!

  [GREEN — ANDROID OS]    super (8.5G), userdata (~107G encrypted), cache (384M)
                          LineageOS 23.2 lives here.
                          RULE: Leave untouched while experimenting in RAM.
```

*(Bonus: your **238 GiB microSD card** at `/dev/block/mmcblk0p1` is `exfat` and holds existing files — we will never wipe or repartition it either!)*

---

## Active Experiment — Class 0 Kickoff (Lab 0.1 + Prediction for Lab 0.2)

### Lab 0.1 — Host Laptop Tools (Already Verified Earlier!)
- Ready on Arch Linux: `clang 23.1.5` (`aarch64` target), `lld`, `llvm-*`, `mkbootimg`, `dtc`, `cpio`, `gzip`, `python3`, `make`, `ccache`, `adb`, `fastboot`, `nc`, `ip`, `strace`, `gdb`.
- Laptop limits: **2C/4T**, **7.5 GiB RAM**, **~84 GiB free disk** -> plenty for custom OS (`< 2 GiB`) and Linux `4.14` kernel (`~8–14 GiB`). Too small for full Android/LineageOS (`250–350 GiB`).
- Nothing extra needs installing right now!

### Coming Up Next — Lab 0.2 (Your Golden Backups)
In a moment we will dump exact byte-for-byte backups of `boot`, `recovery`, `dtbo`, `vbmeta`, `modemst1`, `modemst2`, and `persist` into:
`/home/pk/sweet-flash/school/phase-00-lab-setup/backups/`

We'll run commands shaped like:
```bash
adb exec-out 'su -c "dd if=/dev/block/by-name/boot bs=4M 2>/dev/null"' > boot.img
```

- **Prediction Box `[NAILED IT!]`:**
  Why are we using **`adb exec-out`** (and **`2>/dev/null`**) instead of plain **`adb shell`** when saving a raw `.img` binary file?
  *(Think: what does an interactive terminal/shell love to do to text bytes or progress messages?)*
  > **Your guess:** *"maybe apply some changes to style the text? ... also they output to 3 diffrent file descriptors, stdin, stdout and stderr. are we worried that some data may leak into them?"*
  >
  > **You got BOTH bugs dead-on!**
  > 1. **Text "styling" (PTY corruption):** Plain `adb shell` (especially in older/interactive modes) wraps the connection in a **PTY** (pseudo-terminal) meant for human text. A PTY's terminal driver loves turning every newline byte `0x0A` (`\n`) into **two bytes** `0x0D 0x0A` (`\r\n`)! Inside a raw kernel image, `0x0A` isn't a newline — it's real machine code or compressed data. One extra `0x0D` byte wrecks the entire backup! **`adb exec-out`** skips the PTY and gives a raw, untouched byte pipe.
  > 2. **Stream leaking (`stderr` mixing into `stdout`):** When a PTY is active, `stderr` (fd 2) gets merged with `stdout` (fd 1)! `dd` always prints `"32+0 records in\n32+0 records out..."` to `stderr`. Without `2>/dev/null`, that human message gets **glued onto the end (or middle) of your binary `.img` file**. Even 50 extra text bytes corrupt a partition image!
  >
  > *One tiny note on your phrasing:* programs get **3 streams** (`0` stdin, `1` stdout, `2` stderr) — `exec-out` keeps the output pipe raw, and `2>/dev/null` throws away fd `2` so only pure partition bytes hit `boot.img`!

### Lab 0.2 — Golden Backups `[DONE!]`
Target folder: `/home/pk/sweet-flash/school/phase-00-lab-setup/backups/` (all `.img` files locked read-only with `chmod 400`, checksums saved in `SHA256SUMS`!).

- **Your batch (done!):** `boot.img`, `dtbo.img`, `vbmeta.img`, `running.config`, `running.cmdline`, `running.iomem`
- **My batch (done!):** `recovery.img`, `modemst1.img`, `modemst2.img`, `persist.img`, `SHA256SUMS`, `chmod 400`, magic-header checks!

*(Tip for later: copy `modemst1.img`, `modemst2.img`, and `persist.img` to a second place like a USB stick — those 3 are unique to your physical phone!)*

### Lab 0.3 — Fastboot & Rescue Muscle Memory `[DONE!]`
- Tested `adb reboot bootloader` -> `fastboot devices` -> `fastboot reboot` — works cleanly!

> **CRITICAL HARDWARE LIMITATION (PERMANENT SAFETY RULE):**
> **Your physical Volume Up / Volume Down keys are broken!**
> - You **CANNOT** hold **Power + Volume Down** (fastboot) or **Power + Volume Up** (OrangeFox recovery) manually!
> - **Our upgraded rule:** **NEVER `fastboot flash boot` or `fastboot flash recovery`!** Always use **`fastboot boot`** (RAM-only!).
> - **Your real rescue flow:**
>   1. If a RAM-booted test panics -> `PANIC_TIMEOUT=5` auto-reboots straight back to untouched LineageOS!
>   2. If a RAM-booted test hangs silently -> hold **Power alone (~10s)** to force-restart back to untouched LineageOS!
>   3. Once in LineageOS -> `adb reboot bootloader` or `adb reboot recovery` works 100% in software!
> - **Design bonus for later phases:** In **Phase 8** & **Phase 16 (`sweetboot`)**, we'll drive all menus using the **touchscreen (`goodix_ts`, `event4`)** (and Power button), NOT `gpio-keys` volume buttons!

- **Prediction Box `[NAILED IT!]`:**
  Once the phone shows **`FASTBOOT`**, why does **`adb devices`** suddenly show an empty list while **`fastboot devices`** sees `6e8b3405`?
  > **Your guess:** *"ADB is a tool to communicate with the Android system, which is not in RAM currently while we are in fastboot, and fastboot command is used to communicate with fastboot mode on the phone."*
  >
  > **100% spot on!** `adbd` (the phone side of `adb`) is just a normal Linux program running inside Android (or Recovery!). In `FASTBOOT`, **Linux isn't even loaded yet** — you're talking directly to **ABL** over a completely separate, tiny USB protocol called `fastboot`!

### Lab 0.4 — Baseline Snapshot & `ramoops` Flight Recorder `[DONE!]`
Verified live after reboot back to LineageOS:
- Kernel: `4.14.357-openela-dvstrg-kns-g7a173ea96171`
- `/sys/fs/pstore/` is mounted (empty right now because our last reboot was clean, not a panic — wait until Phase 3 when we trigger one on purpose!).
- `ramoops`: `mem_address=2952790016` (`0xB0000000`), `mem_size=4 MiB`, `console_size=2 MiB`, `pmsg_size=2 MiB`, `dump_oops=1`.

- **Prediction Box `[SURPRISE! — AWESOME MOMENT!]`:**
  **Why does `ramoops` survive a software reboot/panic even though RAM normally wipes when power turns off?**
  > **Your guess:** ~~*"It must not be in actual RAM, maybe it writes it in a partition my device flash?"*~~
  >
  > **Surprise — it really IS in ordinary DRAM (`0xB0000000`)!** Here are the two clever tricks that make it work:
  > 1. **A software reboot/panic doesn't cut power to DRAM.** The CPU resets and starts `PBL -> XBL -> ABL -> Linux` all over again, *while the DRAM chips stay powered* (their tiny capacitors keep holding every bit!). Only a **full cold power-off** drains DRAM and wipes it.
  > 2. **Everyone agrees NOT to overwrite `0xB0000000`!** `ramoops_memreserve=4M` tells `ABL` and the fresh Linux kernel: *"Stay out of those 4 MiB — check there for a black-box log first!"*
  >
  > **Why NOT write panic logs to UFS flash instead?**
  > Because when the kernel is panicking, **the UFS driver, filesystem, or mutex locks might be the very thing that's broken or deadlocked!** Touching flash could hang or corrupt your OS. Dropping ASCII bytes straight into a raw RAM address needs *zero* filesystem, *zero* locks, and *zero* drivers — just copy bytes to memory!
  >
  > *(Fun connection: in **Phase 2**, we'll test this live — and in **Appendix G.1**, even a bare-metal OS with NO Linux at all can write straight to `0xB0000000` to talk to us!)*

### Final Box — `git init` + `.gitignore` `[DONE!]`
- Initialized git repo (`main`) at `/home/pk/sweet-flash/` so **syllabus, `PROGRESS.md`, `TUTOR.md`, and every `school/phase-XX-.../` folder** stay versioned together!
- `.gitignore` strictly blocks `backups/` (`modemst1`/`modemst2`/`persist` NEVER go to GitHub!), `*.img`, `*.zip`, `*.apk`, `*.ext4`, `kernel-src/`, `kernel-out/`, and build intermediates.
- `TUTOR.md` updated to auto `git commit` + `git push` (when `origin` is configured) after **every completed phase** or **end of session**.
- **Privacy tip:** When you create your GitHub repo, consider making it **Private** (since our docs record your device serial `6e8b3405` and local paths). Then run:
  ```bash
  git remote add origin <your-github-repo-url>
  git push -u origin main
  ```

---

## Live Discoveries & Gotchas (Verified on `sweetin`)

### Golden Backups Verified (2026-12-22 — Every Byte & Magic Header Matches!)
| File | Exact Bytes | First Bytes (Magic!) | What That Magic Proves |
|---|---|---|---|
| `boot.img` | `134,217,728` (128M) | `ANDROID!` | Real Android boot image header! |
| `recovery.img` | `134,217,728` (128M) | `ANDROID!` | Real recovery image header! |
| `dtbo.img` | `33,554,432` (32M) | `0xd7b7ab1e` | Real Android DTBO overlay table! |
| `vbmeta.img` | `131,072` (128K) | `AVB0` | Real Android Verified Boot header! |
| `modemst1.img` | `8,388,608` (8M) | `10 00 00 00 ...` | Qualcomm EFS slot 1 |
| `modemst2.img` | `8,388,608` (8M) | `11 00 00 00 ...` | Qualcomm EFS slot 2 |
| `persist.img` | `67,108,864` (64M) | `00..00` at `0x0`, **`0xef53` at `0x438`!** | Real **`ext4`** filesystem! (First 1024 B are blank padding reserved by `ext4`!) |

- Saved `ref/running.config` (`162,964` B), `ref/running.cmdline` (`964` B), `ref/running.iomem` (`2,192` B).
- All laptop `.img` files locked `chmod 400` (read-only so you can't accidentally overwrite a backup!).
- **Second safe copy verified on microSD:** `/storage/EA75-F009/sweet-os-backups/{backups,ref}` (**157 GiB free**, copied at **83.3 MB/s**, **7/7 `sha256sum -c` = OK!**).
  - *Cool mini-discovery:* Notice the SD card shows `-rwxrwx---` (`exfat` via `/dev/fuse`) — **`exfat` doesn't support Linux `chmod 400` permissions!** That's why in Phase 16 we store real Linux distros inside `.ext4` image files *on top of* `exfat`.
- **Cool real-world quirk:** `adb`'s background server on `tcp:5037` is shared between your terminal and mine — nice reminder that `adb` is actually a **client -> daemon -> USB** architecture!
- **Hardware defect noted:** Physical **Volume Up / Volume Down buttons are broken** (`Power` works). Always rely on `fastboot boot` (never flash `boot`/`recovery`), `adb reboot bootloader`/`recovery` from untouched LineageOS, and **touchscreen (`goodix_ts`)** instead of volume keys for Phase 8/16 menus!

## Bugs & Crash Autopsies
- *(Clean slate so far!)*

## Q&A (Confusions Cleared Up)
- **Q: What are `XBL`, `ABL`, and `GPT`?**
  **A:** Great question! Two separate ideas — **the boot relay race (`PBL -> XBL -> ABL`)** and **the storage table of contents (`GPT`)**:

  **1. `PBL`, `XBL`, `ABL` = the 3-runner relay race that wakes up your phone**
  When you press Power, Linux isn't running yet. Even **RAM isn't turned on yet!** So small built-in programs wake up the chip one piece at a time:
  ```
  [Power pressed]
        |
        v
  PBL  (Primary Boot Loader)     Permanent code burned into silicon at the factory (Mask ROM).
        |  Job: "Wake up just enough to read storage, check XBL's signature, run it."
        v
  XBL  (eXtensible Boot Loader)  Qualcomm's low-level hardware setup stage (UEFI-based).
        |  Job: "Turn ON the 6 GiB RAM chips! Set power voltages! Wake up UFS storage!
        |        Launch security/power mini-OSes (TZ, AOP). Then load ABL."
        v
  ABL  (Android Boot Loader)     The smart bootloader menu you actually talk to!
        |  Job: "Check if Vol-Down is held -> enter `fastboot` mode (where `fastboot boot` lives!).
        |        Otherwise, read `boot.img` from flash, unpack Linux + Device Tree, and jump!"
        v
  Linux Kernel -> Android (or OUR SweetOS!)
  ```
  *(On your Arch laptop, **UEFI firmware** does the job of `XBL`, and **GRUB / systemd-boot** does the job of `ABL`! Same exact pattern, different brand names.)*

  **2. `GPT` = the Table of Contents of a storage chip**
  A raw UFS chip (or SSD, or SD card) is just one giant empty row of numbered 4,096-byte boxes — it has no built-in idea of "where does `boot` end and `userdata` begin?"
  **`GPT` (GUID Partition Table)** is a tiny header written right at the start of the drive (with a backup copy at the very end!) that lists every slice:
  ```
  Start of drive -> [ GPT Table ]
                      "boot"     : boxes   1000 ..  33767  (128 MiB)
                      "recovery" : boxes  33768 ..  66535  (128 MiB)
                      "userdata" : boxes 500000 .. 28568859 (~107 GiB)
                      ...
  ```
  *(Why not old `MBR`? `MBR` was invented in 1983: only **4 primary partitions** and max **2 TiB** disks. Your phone alone has **50+ partitions** — `MBR` couldn't even hold the list!)*

  **Bonus connection to your earlier question:** That's why `/dev/block/by-name/boot` works — the Linux kernel reads the **`GPT`**, sees a partition named `"boot"`, and links `/dev/block/by-name/boot` -> `/dev/block/sde49`!

- **Q: What do the Lab 0.2 backup commands actually do, piece by piece?**
  **A:** Let's dissect one line under a microscope — once you see each piece, there's zero magic left!

  ```bash
  adb exec-out 'su -c "dd if=/dev/block/by-name/boot bs=4M 2>/dev/null"' > boot.img
  ```
  - **`adb exec-out ...`** — Runs a command on the phone and streams its raw `stdout` bytes back over USB with **no PTY** (so bytes like `0x0A` stay `0x0A`!).
  - **Single quotes `'...'`** — Tells *your laptop's shell* "don't touch anything inside — send this string literally to the phone!"
  - **`su -c "..."`** — On the phone, KernelSU switches from `shell` (`uid=2000`) to `root` (`uid=0`, because normal users aren't allowed to read raw disk partitions!) and runs the command inside `"..."`.
  - **`dd`** — Ancient Unix "raw byte copier" (stands for *data duplicator* — jokes say *disk destroyer* because a typo in `of=` wipes a drive!). Here we gave **no `of=`**, so `dd` copies straight to `stdout` (fd `1`).
  - **`if=/dev/block/by-name/boot`** — `if` = *input file*. In Linux, **even a raw flash partition looks like a file!** Reading it reads raw bytes straight off the UFS chip.
  - **`bs=4M`** — *Block size* = read 4 MiB chunks at a time instead of tiny 512-byte bites (way faster over USB!).
  - **`2>/dev/null`** — Throw away `stderr` (fd `2`, where `dd` prints `"32+0 records in..."`) into the black hole `/dev/null` so no text leaks into our `.img`!
  - **`> boot.img`** — Notice this sits **outside** the quotes! So *your laptop's shell* catches the raw byte stream coming out of `adb exec-out` and saves it straight to `boot.img` on your NVMe SSD.

  **And the 3 `ref/` commands:**
  - **`/proc/config.gz`** — Not a real file on disk! It's a **fake (virtual) file** generated live in RAM by the kernel, holding the exact `.config` flags it was compiled with (gzip-compressed). **`zcat`** decompresses it to plain text.
  - **`/proc/cmdline`** — The exact boot arguments `ABL` handed to Linux at startup.
  - **`/proc/iomem`** — The kernel's live map of **physical addresses**: where real RAM banks sit vs where hardware registers (like USB `dwc3` and GPU `kgsl`) live. *(Needs `su` so normal apps can't spy on kernel physical memory layouts!)*

## Key Takeaways (Updated as Phase 0 Progresses)
- `fastboot boot` runs our OS in RAM without modifying flash.
- `modemst1`, `modemst2`, and `persist` are unique to this physical phone — back up once, never touch.
- Always use `adb exec-out` + `2>/dev/null` for raw binary dumps (no PTY `\n->\r\n` corruption, no `stderr` leak).
- `PBL -> XBL -> ABL` is a hardware wake-up relay race (RAM isn't even alive until `XBL`!).
- `GPT` is the table of contents slicing one big storage chip into named partitions (`boot`, `recovery`, `userdata`, ...).
- `/proc/*` files aren't stored on flash — the kernel invents them on the fly when you `read()` them!
- In Linux, even a raw partition (`/dev/block/by-name/boot`) is just a file you can read byte-by-byte with `dd`.
- **Golden rule with `dd`:** check `if=` vs `of=` twice before pressing Enter!
- **`ramoops` lives in REAL DRAM (`0xB0000000`, 4 MiB)** — survives warm resets/panics because DRAM stays powered and everyone reserves that slice (cold power-off wipes it!).
- **Broken volume keys rule:** Never `fastboot flash boot`/`recovery` — RAM-only `fastboot boot` + untouched LineageOS keeps software `adb reboot bootloader`/`recovery` alive forever.
