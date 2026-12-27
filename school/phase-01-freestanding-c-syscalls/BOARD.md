# Phase 1 — Freestanding C, ELF Internals & Raw ARM64 Syscalls (BOARD)

> **Status:** DONE (`13/13`)! · **Next Chapter:** Phase 1B (`school/phase-01b-embedded-c-gauntlet/`) ·
> **Updated:** 2026-12-27
> **Welcome to Class 1!** Open this board in your editor — everything we learn & build stays right
> here.

---

## Phase 1 Roadmap (7 Labs + 1.B Zoom-Out = 13 Checkboxes)

| Step | What You'll Build / Discover |
|---|---|
| **1.B** | Zoom out: compare `x86-64` vs `ARM64` vs `RISC-V` syscall rules & static vs dynamic linking |
| **Lab 1.1** | `hello_raw.c` — zero-`libc` ARM64 binary talking directly to the kernel with `svc #0` |
| **Lab 1.2** | Peek at the secret stack (`argc`, `argv`, `envp`, `auxv`) the kernel builds *before* your code even runs! |
| **Lab 1.3** | Build your own tiny reusable `minilib.h` (used across Phases 2–13!) + `my_ls` / `my_cat` |
| **Lab 1.4** | Custom linker script `link.ld` + compare `.text`/`.rodata`/`.data`/`.bss` against `/proc/self/maps` |
| **Lab 1.5** | Catch real ARM64 C traps (`char` signedness, struct padding, alignment) |
| **Lab 1.6** | Write `mini_readelf.c` — parse the binary header of an ELF64 executable from scratch! |
| **Lab 1.7** | Embedded C qualifier/pointer/bitwise drills + Python `elf_summary.py` |

---

## Big Picture — What `libc` Actually Does (No Fluffy Analogies!)

Your C code **cannot** touch the screen, files, or hardware directly. The CPU runs normal apps in a
locked-down mode called **`EL0` (user mode)** so one buggy app can't wreck the whole phone. Only the
Linux kernel runs in **`EL1` (kernel mode)**, where the real power lives.

So how does your program ask the kernel to print text to the screen?

**You can't call a normal C function inside the kernel** (your app can't even *see* the kernel's
memory addresses!). Instead, the CPU has one special trap instruction: **`svc #0`** (*Supervisor
Call*).
When the CPU executes `svc #0`:
1. It **freezes** your program (`EL0`).
2. It **jumps** into the Linux kernel (`EL1`).
3. The kernel reads **which request you want** from register `x8` (e.g., `64` = `write`), and the
   **inputs** from `x0, x1, x2`.
4. The kernel does the work (prints your text!), puts the **result** into `x0`, and jumps back to
   your program (`EL0`) on the very next instruction.

```
  What you think happens when you call write(1, msg, len):
    Your C code ---> magic? ---> text appears on screen

  What ACTUALLY happens inside libc's write():
    int write(int fd, const void *buf, size_t n) {
        x8 = 64;     // "I want the kernel's write function"
        x0 = fd;     // arg 1: where to write (1 = screen / stdout)
        x1 = buf;    // arg 2: address of the bytes
        x2 = n;      // arg 3: how many bytes
        svc #0;      // pause EL0 -> jump to Linux kernel (EL1) -> return!
        return x0;   // kernel left the answer in x0
    }
```

**That's literally ALL `libc` is doing for syscalls!** `printf()` formats your `%d`/`%s` into a text
buffer in ordinary C, and at the very end calls `write()` — which is just those 5 lines ending in
**`svc #0`**.

In **Phase 1**, we compile with `-nostdlib` (no `libc`!), which removes two things:
1. All those wrapper functions like `write()`, `malloc()`, `printf()` — so **we write the 5-line
   `svc #0` wrapper ourselves.**
2. The tiny hidden startup function **`_start`** (which normally runs first, calls your `main()`,
   and then calls `exit_group` when `main()` finishes) — so **we write `_start` ourselves!**

*(Plain fact: Linux **never** knows what `main()` is. It only knows the entry address stored in the
binary, which defaults to `_start`.)*

---

## 1.B Beyond Your Phone — Same `svc #0` Idea, Different CPUs

Every CPU family has its own trap instruction and register names for calling Linux:

| CPU Family (ISA) | Trap Instruction | Syscall Number | Arguments 1..6 | Return Value | Legacy `open`/`fork`? |
|---|---|---|---|---|---|
| **x86-64** (your Arch laptop) | `syscall` | `rax` | `rdi, rsi, rdx, r10, r8, r9` | `rax` | Yes (plus modern `*at`/`clone`) |
| **ARM64** (your `sweetin`) | **`svc #0`** | **`x8`** | **`x0..x5`** | **`x0`** | **No!** Only `*at` / `clone` |
| **RISC-V** (`RV64`) | `ecall` | `a7` | `a0..a5` | `a0` | No (modern generic table) |

*Note on return values:* In raw Linux syscalls there is **no `errno` variable**! If a syscall
succeeds, `x0` is the result (e.g., bytes written). If it fails, `x0` is a **negative number** (`-1`
to `-4095`, e.g., `-2` = file not found `-ENOENT`, `-38` = bad syscall number `-ENOSYS`).

**Also part of 1.B (easy to miss!):**
- **Data models:** **LP64** (Linux 64-bit: `int`=32b, `long`=64b, pointers=64b) vs **LLP64**
  (Windows 64-bit: `long` stays **32b**!).
- **Endianness:** Little-endian (`x86-64`, modern `ARM64` — least significant byte first) vs
  big-endian (network byte order!).
- **Static vs Dynamic linking:** Normal binaries carry `PT_INTERP` telling Linux to launch
  `ld-linux-*.so` first to load shared libraries (`libc.so`, etc.) and fill **GOT** (Global Offset
  Table) / **PLT** (Procedure Linkage Table) entries. Our `hello_raw` has **no `PT_INTERP`** —
  compare `readelf -l /bin/ls` on Arch against `llvm-readelf -l hello_raw`!

---

## Active Scratchpad — Today's 2 Syscalls (Verified from `asm-generic/unistd.h`)

```
  EL0 (User Space)                          EL1 (Linux Kernel)
  ----------------                          ------------------
  x8 = 64  (SYS_write)         --svc #0-->  writes x2 bytes from pointer x1 to fd x0
  x0 = 1   (stdout)                         returns bytes written (or -errno) in x0
  x1 = msg pointer
  x2 = length

  x8 = 94  (SYS_exit_group)    --svc #0-->  destroys this process cleanly with status x0
  x0 = 42  (exit code!)                     (never returns!)
```

*(Note the `register ... __asm__("x8")` syntax in C: it forces Clang to place each variable into
that exact hardware register right before `svc #0`!)*

---

### Lab 1.1 — `hello_raw.c` `[DONE!]`
- Ran zero-libc `hello_raw` (`1,304` B total, `76` B `.text`) -> printed text, `exit=42`!
- Tested **Failure Mode A** (removed `exit_group` + `__builtin_unreachable()`) -> Clang emitted `add
  sp, sp, #0x30; ret` jumping to `x30 = 0x0`!
- Tested **Failure Mode B** (`SYS_write = 9999`, passed return `r` to `exit_group`) ->
  **`exit=218`**!

---

### Lab 1.2 — `show_stack.c` `[DONE!]`
- Compiled cleanly (`2,728` B!) and ran directly on Snapdragon 732G!
- **Predictions `[BOTH NAILED!]`:**
  1. `type 6` (`AT_PAGESZ`) = **`0x1000` = `4096`!** (4 KiB pages — matches
     `CONFIG_ARM64_4K_PAGES=y`!)
  2. `argc = 3`, `argv[0] = /data/local/tmp/show_stack` (program path, then `"hello"`, `"world"`!)

**Real decoded `auxv` from YOUR `sweetin`:**
| Type | Name | Your Value | Meaning |
|---|---|---|---|
| `33` | `AT_SYSINFO_EHDR` | `0x7c13928000` | The **vDSO** page mapped by Linux (fast clock without `svc #0`!) |
| `16` | `AT_HWCAP` | **`0x00119fff`** | **Exact 16-bit match** to `/proc/cpuinfo` `Features`! *(see below!)* |
| `6` | `AT_PAGESZ` | `0x1000` (`4096`) | Memory page size in bytes |
| `17` | `AT_CLKTCK` | `0x64` (`100`) | Clock ticks/sec (`USER_HZ`) |
| `3/4/5` | `AT_PHDR`/`PHENT`/`PHNUM` | `0x200040`, `56`, `5` | Where Linux mapped your ELF Program Headers! |
| `7` | `AT_BASE` | **`0x0`** | **No dynamic linker loaded** (100% static binary!) |
| `9` | `AT_ENTRY` | `0x2101e0` | Your `_start` address! |
| `11–14` | `UID`/`EUID`/`GID`/`EGID` | `0x7d0` (`2000`) | Android `shell` user ID! |
| `25` | `AT_RANDOM` | `0x7ff8f98618` | 16 fresh random bytes on your 39-bit user stack (`0x7f...`!) |
| `31` | `AT_EXECFN` | `0x7ff8f99fdd` | Pointer to `"/data/local/tmp/show_stack"` |

- **`0x119fff` bit-by-bit decode = exact match to `/proc/cpuinfo`:**
  - `0`=`fp`, `1`=`asimd`, `2`=`evtstrm`, `3`=`aes`, `4`=`pmull`, `5`=`sha1`, `6`=`sha2`,
    `7`=`crc32`, `8`=`atomics`, `9`=`fphp`, `10`=`asimdhp`, `11`=`cpuid`, `12`=`asimdrdm`,
    `15`=`lrcpc`, `16`=`dcpop`, `20`=`asimddp`
  - *(Notice bit `8` = **`atomics`**! Your Kryo 470 cores support ARMv8.1 LSE hardware atomics —
    huge preview for Phase 6!)*

---

## Current Experiment — Lab 1.3 (`minilib.h` + `my_cat` + `my_ls`) `[SAFE-RAM]`

**Goal:** Build your own tiny zero-dependency standard library **`minilib.h`** — you'll reuse this
header straight through **Phase 3 (PID 1!)**, **Phase 4 (USB NCM shell!)**, **Phase 5**, **Phase
6**, **Phase 8**, **Phase 9**, and **Phase 13**!

### Part A — What goes in `school/phase-01-freestanding-c-syscalls/minilib.h`
1. **Types & constants:** `u8`, `u16`, `u32`, `u64`, `i64`, `AT_FDCWD (-100)`, verified `SYS_*`
   numbers (from Appendix C of `SWEET_OS_SYLLABUS.md` — remember no `open`/`fork`/`stat` on ARM64!).
2. **Syscall primitives:** `sys0` .. `sys6` (`x8`=nr, `x0..x5`=args, `svc #0`, return `x0`).
3. **String/memory helpers:** `m_strlen`, `m_strcmp`, `m_strncmp`, `m_memcpy`, `m_memset`,
   `m_memmove`, `m_memcmp`.
   - **SNEAKY CLANG TRAP (`-fno-builtin`!):** Even with `-nostdlib`, at `-O2` Clang recognizes a
     `for` loop copying bytes and replaces it with `bl memcpy` — which crashes the linker with
     `undefined symbol: memcpy` (or infinite recursion inside `m_memcpy`!). Compile with
     **`-fno-builtin`**!
4. **Formatting & parsing:** `m_utoa`, `m_itoa`, `m_hex`, `m_printf(int fd, const char *fmt, ...)`
   (using Clang's built-in `__builtin_va_list` — works even with `-nostdlib`!), `m_atou64`,
   `m_parse_hex`.
5. **Syscall wrappers:** `m_openat`, `m_close`, `m_read`, `m_write`, `m_lseek`, `m_fstat`,
   `m_getdents64`, `m_mmap`, `m_munmap`, `m_mkdirat`, `m_mknodat`, `m_mount`, `m_umount2`,
   `m_symlinkat`, `m_unlinkat`, `m_clone`, `m_execve`, `m_wait4`, `m_kill`, `m_nanosleep`,
   `m_ioctl`, `m_reboot`.

### Part B — Two tiny test tools using ONLY `minilib.h`!
- **`my_cat.c`:** Open `argv[1]` with `openat(AT_FDCWD, path, O_RDONLY, 0)`, loop `read()` ->
  `write(1, ...)` until `0` (EOF) or `< 0` (print `-errno`!).
- **`my_ls.c`:** Open directory with `openat(..., O_RDONLY | O_DIRECTORY, 0)`, call
  **`SYS_getdents64 (61)`** into a 4 KiB buffer, walk variable-length `struct linux_dirent64`
  records, and print every entry name!

```c
/* Exact kernel layout returned by SYS_getdents64 (61): */
struct linux_dirent64 {
    unsigned long  d_ino;      /* inode number */
    long           d_off;      /* offset to next dirent */
    unsigned short d_reclen;   /* ACTUAL byte length of THIS entry! */
    unsigned char  d_type;     /* 4 = dir, 8 = regular file, 10 = symlink */
    char           d_name[];   /* NUL-terminated filename (variable length!) */
};
/* Walk to next record: pos += d->d_reclen;  (NOT pos += sizeof(*d)!) */
```

- **Prediction Box `[NAILED IT!]`:**
  Why can't we just do `pos += sizeof(struct linux_dirent64)` when stepping through `getdents64`
  results — why must we use `d->d_reclen` instead?
  > **Your guess:** *"Because the d_name is variable length, and there is no padding so that each
  > struct is not the same lenght probably."*
  >
  > **Spot on!** A filename `"a"` vs `"my-super-long-kernel-filename.c"` changes the record's byte
  > size (`sizeof(struct linux_dirent64)` only knows the fixed header!). *(One tiny bonus fact: the
  > kernel **does** pad each record up to the next **8-byte boundary** so the next `d_ino` stays
  > aligned — and `d_reclen` includes both `d_name` + NUL + that tiny padding!)*

### Lab 1.3 — `minilib.h`, `my_cat.c` & `my_ls.c` `[DONE!]`
- Fixed all 4 bugs cleanly!
- Live proof on `sweetin`:
  - `my_ls /system/bin` = **`450`** vs `ls -a /system/bin` = **`450`** (EXACT match — including `./`
    and `../`!)
  - `my_cat /data/local/tmp` exited cleanly instead of looping forever on `(usize)-21`! *(Optional
    polish: print `n` if `n < 0` so you see `-21` = `-EISDIR`!)*

---

### Lab 1.4 — `link.ld` + `layout.c` + `/proc/self/maps` `[DONE!]`
- Matched every single section address (`.text`, `.rodata`, `.data`, `.bss`, `[stack]`) straight to
  `/proc/self/maps`!
- Verified `.bss` takes 0 bytes on disk (`FileSiz = 0x4`, `MemSiz = 0x1004`), and caught `lld`'s 64
  KiB alignment padding (`-Wl,-z,max-page-size=4096`).
- **Prediction 2 `[SURPRISE -> EUREKA!]`:** Writing `42` into `ro_val` crashed with **segfault
  (`SIGSEGV`)** — *"ohh because it's a read only memory and we are trying to write to ittt"*!
  Hardware MMU page table (`r--p`) enforced it!

---

### Lab 1.5 — `traps.c` vs `traps_x86.c` (ARM64 vs x86-64 C Traps!) `[DONE!]`

**Big Idea:** C code that "works fine" on your Arch laptop can silently break on an ARM64 phone (and
vice versa!). We'll compile the **exact same test** on both CPUs and compare:
1. **`char` signedness:** Is `char` signed (`-128..127`) or unsigned (`0..255`)?
2. **Struct padding:** Why `sizeof(struct { char a; long b; char c; })` isn't `10` bytes (and how
   `__attribute__((packed))` removes padding at a performance/alignment cost!).
3. **Unaligned 64-bit load:** Does Kryo 470 allow reading a `u64` from an odd address (`buf + 1`),
   or does it fault (`SIGBUS`)?

**Save to** `/home/pk/sweet-flash/school/phase-01-freestanding-c-syscalls/traps.c`:

```c
#include "minilib.h"

#define OFFSETOF(T, field) ((usize)&(((T *)0)->field))

struct padded {
    char a;   /* 1 byte */
    long b;   /* 8 bytes — wants 8-byte alignment! */
    char c;   /* 1 byte */
};

struct __attribute__((packed)) packed_s {
    char a;
    long b;
    char c;
};

int app_main(int argc, char **argv, char **envp) {
    (void)argc; (void)argv; (void)envp;

    char c = (char)-1;
    m_printf(1, "sizeof(int)=%lu sizeof(long)=%lu sizeof(void*)=%lu\n",
             (u64)sizeof(int), (u64)sizeof(long), (u64)sizeof(void *));
    m_printf(1, "(int)(char)-1 = %d  (is c < 0? %s)\n", (int)c, (c < 0) ? "YES" : "NO");

    m_printf(1, "padded: sizeof=%lu  off(a)=%lu off(b)=%lu off(c)=%lu\n",
             (u64)sizeof(struct padded),
             (u64)OFFSETOF(struct padded, a),
             (u64)OFFSETOF(struct padded, b),
             (u64)OFFSETOF(struct padded, c));

    m_printf(1, "packed: sizeof=%lu  off(a)=%lu off(b)=%lu off(c)=%lu\n",
             (u64)sizeof(struct packed_s),
             (u64)OFFSETOF(struct packed_s, a),
             (u64)OFFSETOF(struct packed_s, b),
             (u64)OFFSETOF(struct packed_s, c));

    /* Unaligned 64-bit load test (address offset +1 — NOT divisible by 8!) */
    u8 raw[16] = {0, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    u64 copied = 0;
    m_memcpy(&copied, raw + 1, 8);
    volatile u64 *unaligned = (volatile u64 *)(raw + 1);
    m_printf(1, "memcpy unaligned    = 0x%lx\n", copied);
    m_printf(1, "direct unaligned    = 0x%lx\n", *unaligned);

    return 0;
}

MINILIB_START(app_main)
```

*(Compile for `sweetin` with `clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin
-fno-stack-protector -fno-pie -no-pie -static -O2 -fuse-ld=lld -Wl,-e,_start traps.c -o traps`, and
for Arch `x86-64` use `traps_x86.c` with standard headers `<stddef.h>`, `<stdint.h>`, `<stdio.h>`,
`<string.h>`!)*

**Quick plain-English walkthrough of `traps.c`:**
1. **`#define OFFSETOF(T, field) ((usize)&(((T *)0)->field))`**
   - Pretend a `struct T` lives at address **`0x0`**. Take the address of `.field` (`&...->field`) —
     it never *reads* address `0`, it just asks Clang *"how many bytes from the start of `T` does
     `field` sit?"* (For example, if `b` sits 8 bytes past the start, `OFFSETOF` gives `8`!)
2. **`struct padded` vs `struct __attribute__((packed)) packed_s`**
   - Normal C aligns every field to a multiple of its own size (`long` = 8 bytes -> wants an address
     divisible by 8!), inserting invisible **padding** bytes — AND pads the *end* of the struct too
     so arrays stay aligned!
   - `__attribute__((packed))` tells Clang: *"NO invisible gaps — glue every field right next to
     each other!"*
3. **`char c = (char)-1; ... (int)c`**
   - `-1` in 8-bit binary is **`1111 1111` (`0xFF`)**. When widened to 32-bit `int`: if `char` is
     **signed**, it fills upper bits with `1`s (`-1`); if `char` is **unsigned**, it fills upper
     bits with `0`s (`255`)!
4. **`raw + 1` unaligned `u64` load test**
   - `raw` starts at an aligned address, so `raw + 1` is at an **odd address** (NOT divisible by
     8!).
   - **`m_memcpy(&copied, raw + 1, 8)`** copies safely 1 byte at a time (always works on every
     CPU!).
   - **`volatile u64 *unaligned = (volatile u64 *)(raw + 1); *unaligned`** forces the CPU to execute
     a real 8-byte `ldr x0, [x...]` from an odd address — testing whether Kryo 470 handles it in
     hardware or faults (`SIGBUS`)!

**Your Prediction Box:**
1. What will `(int)(char)-1` print on **`sweetin` (ARM64)** vs your **Arch laptop (x86-64)**?
   > *on x86 i think char is signed, soo it should go to 0xffffffff maybe on arch64 it'll be 255*
2. What will `sizeof(struct padded)` be (`10`, `16`, or `24`)?
   > *16*
3. Will `*unaligned` (reading a `u64` from `raw + 1`) **succeed** on Kryo 470 or **crash with
   `SIGBUS`**?
   > *should suceed i think*

**Results (Side-by-Side):**
I fixed `traps_x86.c` to use standard C headers (`stddef.h`, `stdint.h`, `stdio.h`, `string.h`)
instead of ARM64-only `minilib.h`, compiled it, and ran it next to your `sweetin` binary:

| Test | Arch Laptop (`x86-64`) | `sweetin` (`ARM64` / Kryo 470) |
|---|---|---|
| `sizeof(int) / long / void*` | `4 / 8 / 8` (LP64) | `4 / 8 / 8` (LP64) |
| `(int)(char)-1` (`c < 0`?) | **`-1` (`YES`, signed!)** | **`255` (`NO`, unsigned!)** |
| `struct padded` size & offsets | **`24` B** (`0, 8, 16`) | **`24` B** (`0, 8, 16`) |
| `struct packed_s` size & offsets | `10` B (`0, 1, 9`) | `10` B (`0, 1, 9`) |
| `memcpy` unaligned (`raw + 1`) | `0x8877665544332211` | `0x8877665544332211` |
| direct `*unaligned` (`raw + 1`) | `0x8877665544332211` | `0x8877665544332211` (`exit=0`) |

**Prediction verdicts:**
1. **`char` signedness `[NAILED IT!]`** — Exact match: `-1` on `x86-64`, **`255`** on `ARM64`!
   Classic real-world bug: `char c = read_byte(); if (c == -1)` is *always false* on ARM64!
2. **`sizeof(struct padded)` `[SURPRISE -> GOTCHA!]`** — You guessed `16`; actual is **`24` B**!
   Layout: `a` (1 B) + **7 B pad** + `b` (8 B) + `c` (1 B) + **7 B tail pad** = `24` B!
   Why the tail pad? So in `struct padded arr[2]`, `arr[1].b` still sits at an 8-byte boundary!
3. **Unaligned `u64` load `[NAILED IT!]`** — Kryo 470 ran it cleanly (normal memory in EL0 allows
   unaligned loads). *Bonus:* `{0x11, 0x22, ..., 0x88}` read back as `0x8877665544332211`, proving
   **little-endian** byte order on both chips!

*(Tiny note: your `traps` binary is saved in this folder, though `traps.c` wasn't saved — totally
fine; keep future `.c` files saved so they go into Git!)*

---

### Lab 1.6 — `mini_readelf.c` `[PORTFOLIO-REPO: sweet-minilib]` `[DONE!]`

**Big Idea:** Read an ELF64 executable's raw bytes straight from disk using `m_openat` +
`m_lseek(SEEK_END)` + `m_mmap` — zero `libc`, zero `<elf.h>`! These exact two structs are what
Linux's own `fs/binfmt_elf.c` (`load_elf_binary`) reads every time you run a program!

**Save to** `/home/pk/sweet-flash/school/phase-01-freestanding-c-syscalls/mini_readelf.c`:

```c
#include "minilib.h"

/* Standard ELF64 structs (SysV ABI — exact byte layout!) */
typedef struct {
    u8  e_ident[16];    /* [0..3] = 0x7f 'E' 'L' 'F', [4] = 2 (ELF64) */
    u16 e_type;         /* 2 = ET_EXEC, 3 = ET_DYN (PIE/shared) */
    u16 e_machine;      /* 183 (0xb7) = EM_AARCH64, 62 = x86-64 */
    u32 e_version;
    u64 e_entry;        /* virtual address of _start */
    u64 e_phoff;        /* file offset to Program Header table */
    u64 e_shoff;        /* file offset to Section Header table */
    u32 e_flags;
    u16 e_ehsize;       /* 64 bytes */
    u16 e_phentsize;    /* 56 bytes */
    u16 e_phnum;        /* how many program headers */
    u16 e_shentsize;
    u16 e_shnum;
    u16 e_shstrndx;
} Elf64_Ehdr;

typedef struct {
    u32 p_type;         /* 1 = PT_LOAD, 3 = PT_INTERP, 4 = PT_NOTE... */
    u32 p_flags;        /* 1 = X, 2 = W, 4 = R */
    u64 p_offset;       /* offset in file */
    u64 p_vaddr;        /* target virtual address in RAM */
    u64 p_paddr;
    u64 p_filesz;       /* bytes read from disk */
    u64 p_memsz;        /* bytes in RAM (> p_filesz means .bss!) */
    u64 p_align;
} Elf64_Phdr;

#define PT_LOAD   1
#define PT_INTERP 3
#define PF_X      1
#define PF_W      2
#define PF_R      4
```

**What those 2 structs actually are (how Linux reads any executable):**
When you run a program, Linux opens the file and treats it as a raw array of bytes. These 2 structs
are the **only** roadmap the kernel needs to turn that file into a running process:

```
  File on disk (e.g., layout)
  +-----------------------------------+  byte 0
  | Elf64_Ehdr (64 bytes)             |  <- "What file is this, and where do I start?"
  |   magic: \x7fELF, 64-bit, ARM64   |
  |   e_entry = 0x400000 (_start!)    |
  |   e_phoff = 64  (right after me!) |-----+
  |   e_phnum = 5                     |     |
  +-----------------------------------+  <--+  byte 64 (eh.e_phoff)
  | Elf64_Phdr[0] (56 bytes)          |  <- "Copy file[off..+filesz] -> RAM[vaddr..+memsz]"
  | Elf64_Phdr[1] (56 bytes)          |     with permissions R/W/X (p_flags)
  | ...                               |
  | Elf64_Phdr[4] (56 bytes)          |
  +-----------------------------------+
  | Actual code (.text), strings      |  <- raw bytes that Phdrs point to!
  | (.rodata), globals (.data)...     |
  +-----------------------------------+
```

1. **`Elf64_Ehdr` (ELF Header — 64 bytes, always at byte `0`):**
   - Think of it as the **ID card + jump address** of the file.
   - `e_ident[16]` — first 4 bytes are `\x7f 'E' 'L' 'F'` (proves it's an ELF binary). Byte `[4]`
     is `2` (64-bit; `1` = 32-bit). Byte `[5]` is `1` (little-endian).
   - `e_type` — `2` = fixed-address executable (`ET_EXEC`, like our `layout` at `0x400000`), `3` =
     position-independent / shared lib (`ET_DYN`, like `/system/bin/ls` for ASLR!).
   - `e_machine` — CPU architecture (`183` = ARM64, `62` = x86-64). If wrong, Linux refuses to run
     it!
   - `e_entry` — the exact virtual address of `_start` where the CPU jumps first.
   - `e_phoff`, `e_phentsize`, `e_phnum` — **where** the `Elf64_Phdr` array starts in the file, how
     big each entry is (`56` bytes), and how many entries exist.
   - `e_shoff`, `e_shnum`, `e_shstrndx` — info about *sections* (`.text`, `.symtab`, debug info).
     Linkers and `objdump` use those — **the Linux kernel completely ignores them!**

2. **`Elf64_Phdr` (Program Header — 56 bytes each, an array at byte `eh.e_phoff`):**
   - Think of each entry as **one loading instruction** for the kernel's `load_elf_binary()`.
   - `p_type` — *what* this entry means:
     - `1` (`PT_LOAD`): map this slice of the file into the process's virtual memory!
     - `3` (`PT_INTERP`): path to a dynamic loader (like `/system/bin/linker64`) if NOT static.
   - `p_flags` — page permissions for the MMU (bitmask!): `PF_R` (`4`) = read, `PF_W` (`2`) = write,
     `PF_X` (`1`) = execute. Combine them (e.g., `5` = `R+X` for `.text`, `6` = `R+W` for `.data`).
   - `p_offset` & `p_filesz` — **where** in the file to start reading and **how many bytes** exist
     on disk.
   - `p_vaddr` & `p_memsz` — **where** in virtual RAM to put them and **how many bytes** to reserve
     in RAM. When `p_memsz > p_filesz`, Linux **zero-fills the extra bytes** (that's `.bss`!).
   - `p_paddr` — legacy physical-address field (ignored by Linux user-space programs).
   - `p_align` — required alignment (e.g., `0x1000` = 4 KiB page boundary — remember Lab 1.4!).

*(Cool Lab 1.5 connection: notice `p_flags` sits **second** right after `p_type`! That packs two
`u32`s into 8 bytes so every `u64` after them lands naturally on an 8-byte boundary — **zero
padding bytes** inside either struct!)*

**Your build checklist (fill in `app_main` + `MINILIB_START(app_main)`):**
1. Check `argc >= 2` (print usage & return `1`).
2. `i64 fd = m_openat(AT_FDCWD, argv[1], O_RDONLY, 0);` (check `fd < 0`).
3. `i64 size = m_lseek(fd, 0, SEEK_END);` (check `size < (i64)sizeof(Elf64_Ehdr)`).
4. Map it read-only:
   `u8 *buf = (u8 *)m_mmap(NULL, (usize)size, PROT_READ, MAP_PRIVATE, (int)fd, 0);`
   Check failure: `if ((i64)buf < 0 && (i64)buf >= -4095)` -> print error, return `1`!
5. Validate magic: `buf[0] == 0x7f && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F'`, and
   `buf[4] == 2` (ELF64).
6. Copy header safely (no strict-aliasing/alignment UB!):
   `Elf64_Ehdr eh; m_memcpy(&eh, buf, sizeof(eh));`
   Print `e_type`, `e_machine`, `e_entry`, `e_phoff`, `e_phnum`.
7. Bounds-check `eh.e_phoff + (u64)eh.e_phnum * sizeof(Elf64_Phdr) <= (u64)size`, then loop `i`
   from `0` to `eh.e_phnum - 1`, `m_memcpy` each `Elf64_Phdr`, and print every `PT_LOAD` (`offset`,
   `vaddr`, `filesz`, `memsz`, `R/W/X` flags) — bonus: print the `PT_INTERP` string too if found!
8. `m_munmap(buf, (usize)size); m_close((int)fd); return 0;`

**Compile, push & verify against `llvm-readelf`:**
```bash
clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin \
  -fno-stack-protector -fno-pie -no-pie -static -O2 -Wall -Wextra \
  -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
  mini_readelf.c -o mini_readelf
adb push mini_readelf /data/local/tmp/mini_readelf
adb shell 'chmod +x /data/local/tmp/mini_readelf; /data/local/tmp/mini_readelf /data/local/tmp/layout'
llvm-readelf -h -l layout
```
*(Bonus: also run `/data/local/tmp/mini_readelf /system/bin/ls` on `sweetin`!)*

- **Prediction Box `[VERIFIED!]`:**
  1. When you run `mini_readelf` on `/system/bin/ls`, what extra `p_type` appears that is missing
     from our static `layout` binary (and what does it point to)?
     > *found INTREP p_type, /system/bin/linker64*
     > **NAILED IT!** `PT_INTERP (3)` -> **`/system/bin/linker64`** (Android's dynamic linker)!
  2. In `mini_readelf` output on `layout`, which `PT_LOAD` segment has `memsz > filesz`, and what C
     section causes that gap?
     > *last one, just to pad a page table?*
     > **Right segment — awesome eureka!** It's segment 2 (`vaddr=0x402000`, `filesz=4`,
     > `memsz=4100`), and the extra `4,096` bytes aren't page-table padding — they're our **`.bss`
     > section** (zero-initialized globals take **0 bytes on disk**, so Linux zero-fills them in
     > RAM when loading!).

**Verified Results on `sweetin` (`mini_readelf` = `6,136` B, zero `libc`, `exit=0`!):**
| Check | `llvm-readelf -h -l layout` | Your `mini_readelf /data/local/tmp/layout` |
|---|---|---|
| Header | `EXEC`, `AArch64`, `0x400000`, `phoff=64`, `phnum=4` | `e_type=2`, `183`, `0x400000`, `64`, `4` |
| Seg 0 (`.text`) | `off=0x1000`, `va=0x400000`, `f=0xf08`, `m=0xf08`, `R E` | `4096`, `400000`, `3848`, `3848`, `flags=5` |
| Seg 1 (`.rodata`) | `off=0x2000`, `va=0x401000`, `f=0x104`, `m=0x104`, `R` | `8192`, `401000`, `260`, `260`, `flags=4` |
| Seg 2 (`.data+.bss`) | `off=0x3000`, `va=0x402000`, `f=0x4`, `m=0x1004`, `RW` | `12288`, `402000`, `4`, `4100`, `flags=6` |

- **`/system/bin/ls` output:** `e_type=3` (`ET_DYN` PIE for ASLR!), `e_entry=0x30000`,
  `e_phnum=12`, **`INTERP: /system/bin/linker64`**, plus 4 `PT_LOAD` segments!
- **1-line hardening tip (optional polish):** check `eh.e_phentsize == sizeof(ph)` before
  `m_memcpy(&ph, ..., sizeof(ph))` and check `buf[ph.p_offset + ph.p_filesz - 1] == '\0'` before
  printing `PT_INTERP` with `%s` — protects against malformed/untrusted ELF files!
  *(Also add `(void)envp;` to silence unused-param warning!)*

---

## Current Experiment — Lab 1.7 (Python `elf_summary.py`) `[DONE!]`

> **Update (2026-12-26):** The C qualifier, declaration, bitwise, and whiteboard drills below have
> been promoted into their own dedicated chapter: **`Phase 1B — Embedded C & Bitwise Gauntlet`**
> (`school/phase-01b-embedded-c-gauntlet/`), so **Lab 1.7** is now just **`elf_summary.py`**!
> *(Keeping all original Part A notes & the `const` deep dive intact right here for reference!)*

**Big Idea:** Two things Qualcomm/Linux BSP interviews test **constantly**: (1) sharp C pointer,
qualifier, and bitwise habits, and (2) quick Python scripts to inspect binary artifacts at scale!

### Part A — Embedded C Drill (`c_drills.c`, run on `sweetin` OR Arch laptop!)
Write short checks & answers for each item (you can compile with `minilib.h` on `sweetin`!):
1. **Qualifiers & tricky declarations** (explain in 1 line each!):
   - `const int *p` vs `int *const p` vs `const int *const p`
   - `static` at file scope vs inside a function · `extern`
   - `volatile` (for MMIO register polling — *NOT* thread synchronization!)
   - `int (*p)[4]` (pointer to 4-int array) vs `int *p[4]` (array of 4 int pointers)
2. **Bitwise toolkit** (macros or inline helpers — test on `0xdeadbeef` / `0x12345678`):
   - Set bit `k`, clear bit `k`, toggle bit `k`, test bit `k`
   - Extract bitfield `(val >> shift) & ((1u << width) - 1u)`
   - Power-of-2 check `(x && !(x & (x - 1)))`
   - Endianness swap (`bswap32` / `bswap64`) + why C bitfields are **unsafe** for wire/MMIO structs
     (compiler-dependent layout — use shifts + masks instead!)
3. **Classic whiteboard trio (zero `libc`!):**
   - Safe `memmove` (handles overlapping `dst` and `src` — hint: `dst > src` copies backward!)
   - Runtime **endianness detector** (`u32 x = 1; *(u8 *)&x`)
   - Pointer-only `p_strlen` / `p_strcmp` (zero array `[]` indexing!)

### Part B — Python Binary Automation (`elf_summary.py`, run on Arch laptop!)
Write a ~25-line Python script using `struct.unpack_from` + `pathlib` (no `llvm-readelf` shellout!)
that scans every compiled binary in `school/phase-01-freestanding-c-syscalls/` and prints a clean
table: `file`, `total_bytes`, `e_type`, `e_machine`, `e_entry`, `total_filesz`, `total_memsz`,
`bss_bytes` (`memsz - filesz`)!

- **Exact `struct.unpack_from` formats (matching Lab 1.6's C structs byte-for-byte!):**
  - `EHDR_FMT = "<16sHHIQQQIHHHHHH"` (`64` bytes, `<` = little-endian!):
    `e_ident, e_type, e_machine, e_version, e_entry, e_phoff, e_shoff, e_flags, e_ehsize,`
    `e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx`
  - `PHDR_FMT = "<IIQQQQQQ"` (`56` bytes):
    `p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align`
- **Quick Python checklist:**
  1. Loop over `sorted(Path(__file__).parent.glob("*"))`, skipping directories and files smaller
     than `64` bytes.
  2. Read raw bytes with `data = path.read_bytes()`, check `data[:4] == b"\x7fELF"` and
     `data[4] == 2` (ELF64). (Skip non-ELF files like `.c`, `.h`, `.ld`, `.md`, `.py`!)
  3. Unpack `Elf64_Ehdr` at offset `0`. Check `e_phentsize == 56` and bounds before looping `i` in
     `range(e_phnum)` at `e_phoff + i * e_phentsize`.
  4. For every `p_type == 1` (`PT_LOAD`), accumulate `total_filesz += p_filesz` and
     `total_memsz += p_memsz`. Compute `bss_bytes = total_memsz - total_filesz`.
  5. Print one aligned row per binary — notice which row has `e_machine = 62` instead of `183`!

- **Prediction Box `[VERIFIED!]`:**
  1. In `elf_summary.py`, which binary in Phase 1 will have the **biggest `bss_bytes`**?
     > *layout has bss*
     > **NAILED IT!** `layout` = **`4,096` B** of `.bss` (from our 4 KiB uninitialized buffer in
     > `layout.c`). *Bonus catch:* `traps_x86` ALSO has **`8` B** of `.bss` from `glibc`'s startup
     > glue — verified live at offset `0x3018` right beside `.comment`!
  2. When you scan the whole folder, which binary will show **`e_machine = 62`** instead of `183`,
     and which binary will be the **smallest** total file size?
     > **`traps_x86`** (`mach=62`, `type=3` PIE, `phnum=15`, `15,992` B — **12.3x larger** than
     > `hello_raw`!) and **`hello_raw`** (**`1,304` B** smallest!).

**Verified Phase 1 Binary Summary (All 8 Binaries, from `elf_summary.py`!):**
| Binary | Disk Size | `e_type` | `e_machine` | `e_entry` | `filesz` | `memsz` | `bss` | Mode |
|---|---:|---:|---:|---|---:|---:|---:|---|
| `hello_raw` | `1,304` | `2` (`EXEC`) | `183` (`ARM64`) | `0x2101a8` | `493` | `493` | `0` | `STATIC` |
| `show_stack` | `2,728` | `2` (`EXEC`) | `183` (`ARM64`) | `0x2101e0` | `1,886` | `1,886` | `0` | `STATIC` |
| `my_cat` | `5,104` | `2` (`EXEC`) | `183` (`ARM64`) | `0x2101c4` | `4,163` | `4,163` | `0` | `STATIC` |
| `my_ls` | `5,240` | `2` (`EXEC`) | `183` (`ARM64`) | `0x2101c4` | `4,300` | `4,300` | `0` | `STATIC` |
| `traps` | `5,296` | `2` (`EXEC`) | `183` (`ARM64`) | `0x21029c` | `4,354` | `4,354` | `0` | `STATIC` |
| `mini_readelf` | `6,136` | `2` (`EXEC`) | `183` (`ARM64`) | `0x2012bc` | `5,195` | `5,195` | `0` | `STATIC` |
| `layout` | `13,392` | `2` (`EXEC`) | `183` (`ARM64`) | `0x400000` | `4,112` | `8,208` | **`4,096`** | `STATIC` |
| `traps_x86` | `15,992` | `3` (`DYN`) | `62` (`x86-64`) | `0x1040` | `3,305` | `3,313` | **`8`** | `DYN` |

*(Cool accidental x-ray: leaving `print()` inside the `for i in range(e_phnum):` loop printed the
live running sum — literally showing `traps_x86` flip `STATIC -> DYN` at `phdr[1]` (`PT_INTERP`)
and jump to `bss=8` at `phdr[5]` (`PT_LOAD`)!)*

**Deep Dive — How to Read & Test the 3 `const` Pointers (Lab 1.7 Part A.1):**

When you declare a pointer in C, there are actually **two separate boxes in memory**:

```
  p (sitting at 0x2000)         a (sitting at 0x1000)       b (sitting at 0x1004)
  +--------------------+        +--------------------+      +--------------------+
  |  value: 0x1000     | -----> |  value: 1          |      |  value: 2          |
  +--------------------+        +--------------------+      +--------------------+
    ^                             ^
    "p" (the address stored       "*p" (the int sitting at
     inside the pointer box)       the end of the arrow)
```

So you can perform **two different writes**:
1. **`*p = 9;`** — follow the arrow to `0x1000` and overwrite `a` (changes the **target box**; `p`
   still holds `0x1000`).
2. **`p = &b;`** — overwrite `p` itself at `0x2000` so it holds `0x1004` instead (changes the
   **pointer box**; `a` stays untouched at `1`).

`const` locks **whichever box it sits next to**. **Golden rule: read RIGHT TO LEFT**, using `*` as
the divider between the two boxes!

| Declaration | Read right-to-left | Change `*p` (value)? | Change `p` (address)? |
|---|---|---|---|
| `const int *p` | pointer to a `const int` | **NO** (compile error!) | **YES** |
| `int *const p` | `const` pointer to an `int` | **YES** | **NO** (compile error!) |
| `const int *const p` | `const` pointer to a `const int` | **NO** (compile error!) | **NO** (compile error!) |

1. **`const int *p = &a;`** *(identical to `int const *p = &a;` — both put `const` LEFT of `*`!)*
   - Lock is on the **target (`*p`)**, NOT on `p` itself.
   - `*p = 9;` -> **COMPILE ERROR!** `p = &b;` -> **OK!**
   - *Real systems use:* read-only string/buffer args like `m_puts_fd(int fd, const char *s)` and
     `m_memcpy(void *dst, const void *src, usize n)` in `minilib.h`. The function can walk `s++`,
     but it promises not to overwrite your bytes!

2. **`int *const p = &a;`**
   - Lock is on the **pointer (`p`)**, right next to `p` on the RIGHT of `*`.
   - `*p = 9;` -> **OK!** `p = &b;` -> **COMPILE ERROR!** (Must be initialized at declaration!)
   - *Real driver use:* fixed MMIO register addresses! On `sweetin`, USB `a600000.dwc3` sits at
     `0x0a60c100`: `volatile u32 *const usb_reg = (volatile u32 *)0x0a60c100;` lets you write
     control bits (`*usb_reg = ...`) while blocking accidental `usb_reg++` or `usb_reg = ...`!

3. **`const int *const p = &a;`**
   - Lock is on **BOTH sides of `*`** — neither `*p` nor `p` can change!
   - *Real driver use:* read-only hardware chip-ID / status registers (often combined with
     `volatile`: `volatile const u32 *const chip_id = ...;` — hardware may change it behind your
     back, your code may only read it, and its address never moves!).

- **Interview Trap — Compile-Time `const` vs Hardware MMU `.rodata` (ties back to Lab 1.4!):**
  - If `int a = 1; const int *p = &a;`, **`a` is still read-write stack memory**! Writing `a = 9;`
    directly compiles and works fine — `const` on `p` only says *"you can't write `a` **via `p`**."*
    It is a **compiler guardrail**, NOT read-only RAM.
  - Only a global/static `const` variable itself (like `const int ro_val = 99;` in Lab 1.4) goes
    into `.rodata` (`r--p`), where the Snapdragon **MMU hardware** traps writes with **`SIGSEGV`**!

- **How to prove all 4 errors in 5 seconds** (save to `const_test.c`, no phone needed!):
  ```c
  void test_const(void) {
      int a = 1, b = 2;
      const int *p1 = &a;       *p1 = 9; p1 = &b;  /* 1st errors, 2nd OK */
      int *const p2 = &a;       *p2 = 9; p2 = &b;  /* 1st OK, 2nd errors */
      const int *const p3 = &a; *p3 = 9; p3 = &b;  /* BOTH error! */
  }
  ```
  Run:
  ```bash
  clang -fsyntax-only -Wall -Wextra school/phase-01-freestanding-c-syscalls/const_test.c
  ```
  `-fsyntax-only` runs Clang's parser + type-checker without linking or emitting a binary, so you
  immediately see all 4 exact errors!

---

## Live Discoveries & Gotchas (Verified on `sweetin`)
- **Lab 1.6 (`mini_readelf`, `6,136` B):** Byte-for-byte match to `llvm-readelf -h -l layout`!
  `/system/bin/ls` came back `ET_DYN` (`e_type=3`, ASLR) with `PT_INTERP=/system/bin/linker64` and
  4 `PT_LOAD` segments (`layout` is `ET_EXEC` with 3 `PT_LOAD` segments, no `PT_INTERP`).
- **`hello_raw` size:** `1,304` bytes total (`ELF 64-bit LSB executable, ARM aarch64, statically
  linked`)!
  - `.text` (actual code): **`76` bytes (`0x4c`)** — literally 19 instructions!
  - `.rodata` (string): **`41` bytes (`0x29`)**
  - Rest: ELF header (64 B), 5 program headers, 8 section headers, `.symtab`, `.strtab`, BuildID,
    `.comment`.
- **Lab 1.5 (`traps` vs `traps_x86`):**
  - `(int)(char)-1` = **`-1`** on Arch `x86-64` vs **`255`** on `sweetin` (`ARM64` unsigned `char`!).
  - `struct padded` = **`24` B** (7 B mid-pad + 7 B tail-pad for array alignment); `packed_s` = `10`
    B.
  - Direct unaligned `u64` load on Kryo 470 succeeded (`0x8877665544332211`), proving little-endian
    byte order and unaligned EL0 access enabled!
- **ARM64 `O_DIRECTORY` trap:** `1 << 14` on ARM64 vs `1 << 16` on x86-64 (`1 << 16` on ARM64 is
  `O_DIRECT`!).
- **`layout` real `/proc/self/maps` (exact match to `link.ld`!):**
  ```
  00400000-00401000 r-xp 00010000 /data/local/tmp/layout   <- .text   (app_main  = 0x400008)
  00401000-00402000 r--p 00011000 /data/local/tmp/layout   <- .rodata (ro_val    = 0x4010e8)
  00402000-00403000 rw-p 00012000 /data/local/tmp/layout   <- .data   (data_val  = 0x402000)
  00403000-00404000 rw-p 00000000 (no file — zero-filled!) <- .bss    (bss_val   = 0x403000)
  7d576a8000-7d576a9000 r--p [vvar]  |  7d576a9000-7d576aa000 r-xp [vdso]
  7fd2059000-7fd207b000 rw-p [stack]                       <- stack_val = 0x7fd207912c
  ```
- **Why `layout` was 74 KB on disk:** `lld` used `Align=0x10000` (64 KiB file padding!) — NOT
  `big_bss` (which `-O2` dropped because unused!). Pass `-Wl,-z,max-page-size=4096` to shrink it!
- **`my_ls` & `my_cat`:** both work with zero `libc` (`5.0 KB` / `5.4 KB`)! Testing `my_ls` on
  `/system/bin` caught `132` vs `448` -> fixed with `while` loop -> **`450 == 450`** exact match
  with `ls -a`!
- **Sneaky Clang detail visible in `llvm-objdump -d hello_raw`:**
  ```asm
  2101d4: mov w0, #0x1     // fd = 1 (stdout)
  2101dc: mov x1, sp       // buf = stack copy of msg[]!
  2101e0: mov w8, #0x40    // 0x40 = 64 (SYS_write)
  2101e4: svc #0           // jump EL0 -> EL1!
  2101e8: mov w0, #0x2a    // 0x2a = 42 (exit code)
  2101ec: mov w8, #0x5e    // 0x5e = 94 (SYS_exit_group)
  2101f0: svc #0           // jump EL0 -> EL1!
  ```
  Notice `ldp q0, q1` + `stp q0, q1`? Because `const char msg[]` is a *local array*, Clang copied
  the 41-byte string from `.rodata` onto the stack using 128-bit SIMD registers (`q0..q2`)!
  (Changing it to `static const char msg[]` avoids the copy!)

## Bugs & Crash Autopsies
- **Failure Mode A — `_start()` without `exit_group` (`add sp, sp, #0x30; ret`):**
  ```asm
  2101e4: d4000001     svc #0             // prints Hello!
  2101e8: 9100c3ff     add sp, sp, #0x30  // unwinds the 48-byte stack copy of msg[]
  2101ec: d65f03c0     ret                // sets PC = x30 (0x0!) -> SIGSEGV!
  ```
  - **Expect on phone:** prints `"Hello from bare EL0 on Snapdragon 732G!"`, then crashes with
    **`Segmentation fault`** and **`exit=139`** (`128 + 11`, where `11` = `SIGSEGV`)!
- **Lab 1.4 — Writing to `.rodata` (`ro_val` at `0x4010e8`) triggered `SIGSEGV`!**
  - Even after casting away `const` in C, the page table entry for `0x401000–0x402000` is marked
    **`r--p` (NO write bit!)** — the Snapdragon MMU hardware trapped the `str` instruction and
    killed the process!
- **Failure Mode B — `SYS_write = 9999` returned `exit=218`!**
  - Why `218`?! Linux saw syscall `9999` doesn't exist, returned **`-38` (`-ENOSYS`)** in `x0`!
  - You passed `-38` to `exit_group(r)`. Unix exit codes only keep the **lowest 8 bits** (`unsigned
    char`): **`(-38) & 0xff = 256 - 38 = 218`**!
  - **You literally proved two's-complement 8-bit wrap-around AND Linux's raw `-errno` ABI on real
    silicon!**

## Q&A (Confusions Cleared Up)
- **Q: What does `__asm__ volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory", "cc");` mean?**
  **A:** It's GCC/Clang's **extended inline assembly** — a contract telling the compiler *"emit this
  raw CPU instruction, and here's what it reads and changes so your optimizer doesn't break my
  code!"*

  Four parts, separated by colons (`:`):
  ```c
  __asm__ volatile(
      "svc #0"           // 1. Assembly instruction text to emit
      : "+r"(x0)         // 2. OUTPUTS   (what the instruction WRITES)
      : "r"(x8)          // 3. INPUTS    (what the instruction READS)
      : "memory", "cc"   // 4. CLOBBERS  (hidden side effects!)
  );
  ```
  Piece by piece:
  - **`__asm__`** — Embed raw assembly right inside C (`asm` works too; `__asm__` always works even
    in strict `-std=c11`).
  - **`volatile`** — *"Do NOT delete, skip, or move this instruction even if you think nobody uses
    the result!"* (Without `volatile`, `-O2` could say *"nobody checks the return value of `write`,
    delete it!"*!)
  - **`"+r"(x0)`** — `"r"` = put variable `x0` in a general-purpose register (we already pinned it
    to hardware `x0` with `register i64 x0 __asm__("x0")`). The **`+`** means **read AND write**:
    `x0` goes *into* `svc #0` as arg 1, and the kernel **overwrites** `x0` with the return value!
    *(Compare: `"=r"` = write-only output; `"+r"` = read+write!)*
  - **`"r"(x8)`** — Input only: the kernel reads syscall number `x8` and promises not to modify it.
  - **`"memory"`** (clobber) — *"The kernel might read or modify ANY memory in our process!"*
    (Think: `write` reads `msg[]` from memory; `read` fills your buffer in memory!) Without
    `"memory"`, the optimizer might assume `msg[]` is unused or move writes *after* `svc #0`!
  - **`"cc"`** (clobber) — Condition codes (`NZCV` flags like zero/carry) may be changed — stops the
    compiler from reusing old comparison flags across `svc #0`.

  **Why does `register ... __asm__("x0")` matter too?** `"r"` alone just says *"any register"*.
  Combining it with `register i64 x0 __asm__("x0")` guarantees Clang uses the **exact** register the
  Linux kernel expects (`x0`, not `x9`!).

- **Q: Why was `ret` (and `add sp, sp, #0x30`) NOT in the first disassembly?**
  **A:** Because of **`__builtin_unreachable();`**!
  - Clang doesn't know what `svc #0` with `x8 = 94` does — to Clang, `svc #0` is just an opaque
    black-box instruction.
  - When `__builtin_unreachable();` was there, we promised Clang: *"The CPU will NEVER reach the
    closing `}` of `_start()`."* So Clang skipped generating the cleanup (`add sp, sp, #0x30`) and
    `ret` — saving 8 bytes!
  - Once you deleted `__builtin_unreachable();`, Clang treated `_start()` like a normal `void`
    function that might return to its caller, so it dutifully emitted `add sp, sp, #0x30; ret`.
  - *(Fun fact: if you keep `exit_group` AND delete `__builtin_unreachable()`, Clang emits `ret`
    even though it can never actually run because the kernel kills the process inside `svc #0`!)*

- **Q: What is `auxv` (Auxiliary Vector)?**
  **A:** It's just a tiny array of `(type, value)` integer pairs (two `u64`s per entry, ending with
  `(0, 0)`) that Linux puts right after `envp[]` whenever it starts any program.

  Compare the 3 things on your starting stack:
  | Array | Who wrote it? | What's inside? |
  |---|---|---|
  | `argv[]` | Whoever ran the command (you/shell) | Text arguments: `"/data/local/tmp/show_stack"`, `"hello"`, `"world"` |
  | `envp[]` | Parent process (shell/Android) | Text settings: `"PATH=..."`, `"TERM=..."` |
  | **`auxv[]`** | **The Linux kernel itself** | **Binary hardware/runtime facts only the kernel knows!** |

  For example: `AT_PAGESZ` (`6`) tells `libc` the memory page size (`4096`), `AT_HWCAP` (`16`) is a
  bitmask of CPU instructions this Snapdragon chip supports (AES, SHA2, CRC32, atomics), `AT_RANDOM`
  (`25`) points to 16 fresh random bytes (used for stack canaries without an extra syscall!), and
  `AT_SYSINFO_EHDR` (`33`) points to the **vDSO** (a tiny kernel-mapped page letting
  `gettimeofday()` run fast in `EL0` without `svc #0`!).

- **Q: What does `u8 *buf = (u8 *)m_mmap(NULL, (usize)size, PROT_READ, MAP_PRIVATE, (int)fd, 0);`
  do?**
  **A:** Instead of allocating a `char[]` buffer and calling `read()` to copy the whole file into
  it, **`mmap` (`SYS_mmap = 222`) asks the kernel to map the file straight into your process's
  virtual memory** — so you can read the file like a normal C byte array (`buf[0]`, `buf[1]`, ...)!

  ```
  read() way:    disk ---> kernel page cache ---> copy into your buffer[]
  mmap() way:    disk ---> kernel page cache <--- buf[i] points straight here! (no extra copy!)
  ```

  Each argument, one by one:
  | Argument | Value | Meaning |
  |---|---|---|
  | `addr` | `NULL` | *"Kernel, you pick any free virtual address!"* |
  | `len` | `(usize)size` | How many bytes of the file to map (kernel rounds up to 4 KiB pages) |
  | `prot` | `PROT_READ` (`0x1`) | MMU permission: read-only (`r--p` — writing triggers `SIGSEGV`!) |
  | `flags` | `MAP_PRIVATE` (`0x2`) | Private mapping (even if writable, changes won't alter the file) |
  | `fd` | `(int)fd` | Open file descriptor from `m_openat()` |
  | `offset` | `0` | Start mapping at byte `0` of the file (must be a 4 KiB multiple) |

  - **Why cast to `(u8 *)`?** `m_mmap` returns `void *`. Casting to `u8 *` lets us index byte by
    byte (`buf[0]` = `0x7f`, `buf + eh.e_phoff` jumps exactly `eh.e_phoff` bytes!).
  - **Why check `(i64)buf < 0 && (i64)buf >= -4095`?** On error, raw `SYS_mmap` returns `-errno`
    (e.g., `-22` = `-EINVAL`, NOT `libc`'s `MAP_FAILED = (void *)-1`). Valid ARM64 `EL0` user
    addresses are positive 39-bit numbers (`< 2^39`), so `-1..-4095` is unambiguously an error!
  - **Preview of Phase 5:** Right after `mmap()`, the file isn't even loaded yet — the CPU pulls
    each 4 KiB page from storage only when your code first touches `buf[i]` (*demand paging*)!

- **Q: What do `EHDR_FMT = "<16sHHIQQQIHHHHHH"` and `PHDR_FMT = "<IIQQQQQQ"` mean in Python?**
  **A:** They are **byte-for-byte blueprints** telling Python's `struct.unpack_from()` how to slice
  raw file bytes into integers — the exact Python equivalent of `m_memcpy(&eh, buf, sizeof(eh))` in
  Lab 1.6!

  1. **The leading `<` (most important symbol!):**
     - Means **two things** at once: (a) **little-endian** byte order (`0x11 0x22` -> `0x2211`, just
       like Lab 1.5!), AND (b) **standard exact sizes with ZERO hidden padding bytes**!
     - *Subtle trap:* If you forget `<`, Python switches to *native C struct alignment* and can
       silently insert padding bytes between fields just like `struct padded` did in Lab 1.5!
     - *(Phase 2 preview: DTB files are **big-endian**, so in Phase 2 we'll swap `<` for `>` to
       unpack magic `0xd00dfeed`!)*

  2. **The format letters (lowercase = signed, UPPERCASE = unsigned!):**
     | Code | Bytes | C Equivalent | Meaning |
     |---|---|---|---|
     | `16s` | `16` | `u8[16]` | Raw 16-byte `bytes` slice (`e_ident`) |
     | `B` | `1` | `u8` | Unsigned 8-bit integer |
     | `H` | `2` | `u16` | Unsigned 16-bit integer (*halfword*) |
     | `I` | `4` | `u32` | Unsigned 32-bit integer |
     | `Q` | `8` | `u64` | Unsigned 64-bit integer (*quadword*) |

  3. **`EHDR_FMT = "<16sHHIQQQIHHHHHH"` -> exact 64 bytes (`Elf64_Ehdr`):**
     ```
     Byte  0..15 : 16s  e_ident[16]  (magic \x7fELF, class=2, endian=1)
     Byte 16..17 : H    e_type       (2 = ET_EXEC, 3 = ET_DYN)
     Byte 18..19 : H    e_machine    (183 = ARM64, 62 = x86-64)
     Byte 20..23 : I    e_version
     Byte 24..31 : Q    e_entry      (_start virtual address)
     Byte 32..39 : Q    e_phoff      (offset to Elf64_Phdr table)
     Byte 40..47 : Q    e_shoff      (offset to section table)
     Byte 48..51 : I    e_flags
     Byte 52..53 : H    e_ehsize     (64)
     Byte 54..55 : H    e_phentsize  (56)
     Byte 56..57 : H    e_phnum
     Byte 58..59 : H    e_shentsize  (64)
     Byte 60..61 : H    e_shnum
     Byte 62..63 : H    e_shstrndx
     -------------------------------------------------------------------
     Total       : 16 + 2 + 2 + 4 + 8 + 8 + 8 + 4 + 2*6 = 64 bytes!
     ```

  4. **`PHDR_FMT = "<IIQQQQQQ"` -> exact 56 bytes (`Elf64_Phdr`):**
     ```
     Byte  0..3  : I  p_type    (1 = PT_LOAD, 3 = PT_INTERP)
     Byte  4..7  : I  p_flags   (4=R, 2=W, 1=X)
     Byte  8..15 : Q  p_offset  (offset in file)
     Byte 16..23 : Q  p_vaddr   (virtual address in RAM)
     Byte 24..31 : Q  p_paddr   (physical address, unused by Linux EL0)
     Byte 32..39 : Q  p_filesz  (bytes on disk)
     Byte 40..47 : Q  p_memsz   (bytes in RAM; > filesz => .bss!)
     Byte 48..55 : Q  p_align   (alignment, e.g., 4096)
     -------------------------------------------------------------------
     Total       : 4 + 4 + 8*6 = 56 bytes!
     ```
     *(Tip: verify anytime in Python with `struct.calcsize(EHDR_FMT)` -> `64` and
     `struct.calcsize(PHDR_FMT)` -> `56`!)*

- **Q: What segments (`p_type`) can an ELF64 binary carry? (Verified from `/usr/include/elf.h`!)**
  **A:** Every `Elf64_Phdr` entry has a `p_type` telling Linux or the dynamic linker what that
  region is for (remember: **sections** like `.text` are for linkers/debuggers; **segments** are
  what actually get loaded at runtime!):

  | `p_type` | Value | Who Reads It? | Plain-English Job |
  |---|---|---|---|
  | `PT_LOAD` | `1` | Kernel | Map file bytes into RAM with `R/W/X` (`p_memsz > p_filesz` => `.bss`) |
  | `PT_DYNAMIC` | `2` | `ld-linux` / `linker64` | Lists needed `.so` libs (`libc.so`), `GOT`/`PLT`, init/fini tables |
  | `PT_INTERP` | `3` | Kernel | Path to dynamic linker (`/lib64/ld-linux-x86-64.so.2`, `linker64`) |
  | `PT_NOTE` | `4` | Tools / loader | Metadata tags (BuildID hash, Linux ABI version, CPU feature notes) |
  | `PT_PHDR` | `6` | `ld-linux` / `libc` | Where the Program Header table itself sits in virtual memory |
  | `PT_TLS` | `7` | `ld-linux` / `libc` | Template for per-thread variables (`_Thread_local` / `errno`!) |
  | `PT_GNU_EH_FRAME` | `0x6474e550` | Unwinder / C++ | Fast lookup table for stack traces & C++ exceptions |
  | `PT_GNU_STACK` | `0x6474e551` | Kernel | Stack permissions (`RW` = **non-executable stack**, NX exploit defense!) |
  | `PT_GNU_RELRO` | `0x6474e552` | `ld-linux` | Marks `.got`/`.dynamic` **read-only after startup** (stops GOT hijack!) |
  | `PT_GNU_PROPERTY` | `0x6474e553` | Kernel / `ld-linux` | Modern CPU security flags (Intel CET / ARM64 BTI & PAC!) |
  | `PT_GNU_SFRAME` | `0x6474e554` | Profiler / unwinder | Compact stack-unwinding table (seen on newer Arch Linux binaries!) |

  *Notice your own binaries:* `layout` has just **4** (`3x PT_LOAD` + `GNU_STACK`), `hello_raw` has
  **5** (`PHDR`, `2x LOAD`, `GNU_STACK`, `NOTE`), and `traps_x86` has **15** (adds `INTERP`,
  `DYNAMIC`, `GNU_RELRO`, `EH_FRAME`, `SFRAME`, `PROPERTY`, extra `NOTE`s — AND `0x250-0x248 = 8` B
  of `.bss` from glibc's startup glue!).

- **Q: What sections live inside an ELF64 binary (and how do they differ from segments)?**
  **A:** **Sections** are for linkers, debuggers (`gdb`), and humans (`objdump`). The **Linux
  kernel ignores section headers when running an ELF** — it only reads **segments** (`Elf64_Phdr`),
  each of which bundles 1+ sections sharing the same `R/W/X` permissions!
  *(Notice `[26] .bss` in `traps_x86` is `NOBITS` at offset `0x3018`, size `0x8` — and `[27]
  .comment` starts at the EXACT same offset `0x3018`! Zero bytes on disk!)*

  | Group | Section | Purpose |
  |---|---|---|
  | **Code** | `.text` | Your compiled CPU instructions (`AX` = alloc + execute) |
  | **Code (startup/exit)** | `.init`, `.fini`, `.init_array`, `.fini_array` | Run constructors before `main()` and destructors after |
  | **Read-only data** | `.rodata` | String literals & global `const` data (`A` = alloc, read-only) |
  | **Writable data** | `.data` | Initialized globals (`int g = 7;`) stored on disk (`WA`) |
  | **Zero data** | `.bss` | Uninitialized/zero globals (`NOBITS` — **0 bytes on disk!**) |
  | **Dynamic linking** | `.interp`, `.dynamic`, `.dynsym`, `.dynstr`, `.gnu.hash`, `.gnu.version*` | Dynamic linker path, needed `.so` libs & exported/imported symbols |
  | **Relocations & stubs** | `.rela.dyn`, `.rela.plt`, `.got`, `.got.plt`, `.plt` | Address patch lists + lookup table + jump stubs for shared libs |
  | **Unwinding & notes** | `.eh_frame`, `.eh_frame_hdr`, `.sframe`, `.note.*` | Stack unwinding, BuildID hash, ABI tag, BTI/PAC/CET properties |
  | **Debug/symbol metadata** | `.symtab`, `.strtab`, `.shstrtab`, `.comment` | Not loaded into RAM (no `A` flag!); `strip` removes `.symtab`/`.strtab`! |

  *Your binaries live:* `hello_raw` has just **8** sections total (`.note.gnu.build-id`, `.rodata`,
  `.text`, `.comment`, `.symtab`, `.shstrtab`, `.strtab` + dummy `[0] NULL`); `traps_x86` has
  **31**!

## Key Takeaways (Updated as Phase 1 Progresses)
- Linux jumps to `_start`, NOT `main()`.
- `libc`'s syscall functions (like `write()`) are just thin wrappers that load registers and execute
  `svc #0` (ARM64), `syscall` (x86-64), or `ecall` (RISC-V).
- Raw Linux syscalls return **`-errno` directly in `x0`** (e.g., `-38` = `-ENOSYS`); exit codes
  truncate to lowest 8 bits (`-38 -> 218`).
- `__builtin_unreachable()` tells Clang no code runs after `exit_group`, skipping the dead `ret`
  epilogue.
- Linux hands `argc`, `argv`, `envp`, and `auxv` (including `AT_PAGESZ=4096`, `AT_HWCAP=0x119fff`,
  `AT_BASE=0` for static, vDSO) straight on the starting stack before `_start`.
- Memory permissions (`r`, `w`, `x`) are enforced **per 4,096-byte page by the CPU's MMU hardware**
  — writing to `.rodata` (`r--p`) raises `SIGSEGV`, and `.bss` takes **0 bytes on disk**.
