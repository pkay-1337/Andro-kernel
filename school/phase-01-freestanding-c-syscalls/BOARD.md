# Phase 1 — Freestanding C, ELF Internals & Raw ARM64 Syscalls (BOARD)

> **Status:** In Progress · **Current Lab:** Lab 1.5 (`traps.c` — ARM64 vs x86-64 C Traps!) · **Updated:** 2026-12-23
> **Welcome to Class 1!** Open this board in your editor — everything we learn & build stays right here.

---

## Phase 1 Roadmap (6 Labs + 1.B Zoom-Out = 12 Checkboxes)

| Step | What You'll Build / Discover |
|---|---|
| **1.B** | Zoom out: compare `x86-64` vs `ARM64` vs `RISC-V` syscall rules & static vs dynamic linking |
| **Lab 1.1** | `hello_raw.c` — zero-`libc` ARM64 binary talking directly to the kernel with `svc #0` *(we are here!)* |
| **Lab 1.2** | Peek at the secret stack (`argc`, `argv`, `envp`, `auxv`) the kernel builds *before* your code even runs! |
| **Lab 1.3** | Build your own tiny reusable `minilib.h` (used across Phases 2–13!) + `my_ls` / `my_cat` |
| **Lab 1.4** | Custom linker script `link.ld` + compare `.text`/`.rodata`/`.data`/`.bss` against `/proc/self/maps` |
| **Lab 1.5** | Catch real ARM64 C traps (`char` signedness, struct padding, alignment) |
| **Lab 1.6** | Write `mini_readelf.c` — parse the binary header of an ELF64 executable from scratch! |

---

## Big Picture — What `libc` Actually Does (No Fluffy Analogies!)

Your C code **cannot** touch the screen, files, or hardware directly. The CPU runs normal apps in a locked-down mode called **`EL0` (user mode)** so one buggy app can't wreck the whole phone. Only the Linux kernel runs in **`EL1` (kernel mode)**, where the real power lives.

So how does your program ask the kernel to print text to the screen?

**You can't call a normal C function inside the kernel** (your app can't even *see* the kernel's memory addresses!). Instead, the CPU has one special trap instruction: **`svc #0`** (*Supervisor Call*).
When the CPU executes `svc #0`:
1. It **freezes** your program (`EL0`).
2. It **jumps** into the Linux kernel (`EL1`).
3. The kernel reads **which request you want** from register `x8` (e.g., `64` = `write`), and the **inputs** from `x0, x1, x2`.
4. The kernel does the work (prints your text!), puts the **result** into `x0`, and jumps back to your program (`EL0`) on the very next instruction.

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

**That's literally ALL `libc` is doing for syscalls!** `printf()` formats your `%d`/`%s` into a text buffer in ordinary C, and at the very end calls `write()` — which is just those 5 lines ending in **`svc #0`**.

In **Phase 1**, we compile with `-nostdlib` (no `libc`!), which removes two things:
1. All those wrapper functions like `write()`, `malloc()`, `printf()` — so **we write the 5-line `svc #0` wrapper ourselves.**
2. The tiny hidden startup function **`_start`** (which normally runs first, calls your `main()`, and then calls `exit_group` when `main()` finishes) — so **we write `_start` ourselves!**

*(Plain fact: Linux **never** knows what `main()` is. It only knows the entry address stored in the binary, which defaults to `_start`.)*

---

## 1.B Beyond Your Phone — Same `svc #0` Idea, Different CPUs

Every CPU family has its own trap instruction and register names for calling Linux:

| CPU Family (ISA) | Trap Instruction | Syscall Number | Arguments 1..6 | Return Value | Legacy `open`/`fork`? |
|---|---|---|---|---|---|
| **x86-64** (your Arch laptop) | `syscall` | `rax` | `rdi, rsi, rdx, r10, r8, r9` | `rax` | Yes (plus modern `*at`/`clone`) |
| **ARM64** (your `sweetin`) | **`svc #0`** | **`x8`** | **`x0..x5`** | **`x0`** | **No!** Only `*at` / `clone` |
| **RISC-V** (`RV64`) | `ecall` | `a7` | `a0..a5` | `a0` | No (modern generic table) |

*Note on return values:* In raw Linux syscalls there is **no `errno` variable**! If a syscall succeeds, `x0` is the result (e.g., bytes written). If it fails, `x0` is a **negative number** (`-1` to `-4095`, e.g., `-2` = file not found `-ENOENT`, `-38` = bad syscall number `-ENOSYS`).

**Also part of 1.B (easy to miss!):**
- **Data models:** **LP64** (Linux 64-bit: `int`=32b, `long`=64b, pointers=64b) vs **LLP64** (Windows 64-bit: `long` stays **32b**!).
- **Endianness:** Little-endian (`x86-64`, modern `ARM64` — least significant byte first) vs big-endian (network byte order!).
- **Static vs Dynamic linking:** Normal binaries carry `PT_INTERP` telling Linux to launch `ld-linux-*.so` first to load shared libraries (`libc.so`, etc.) and fill **GOT** (Global Offset Table) / **PLT** (Procedure Linkage Table) entries. Our `hello_raw` has **no `PT_INTERP`** — compare `readelf -l /bin/ls` on Arch against `llvm-readelf -l hello_raw`!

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

*(Note the `register ... __asm__("x8")` syntax in C: it forces Clang to place each variable into that exact hardware register right before `svc #0`!)*

---

### Lab 1.1 — `hello_raw.c` `[DONE!]`
- Ran zero-libc `hello_raw` (`1,304` B total, `76` B `.text`) -> printed text, `exit=42`!
- Tested **Failure Mode A** (removed `exit_group` + `__builtin_unreachable()`) -> Clang emitted `add sp, sp, #0x30; ret` jumping to `x30 = 0x0`!
- Tested **Failure Mode B** (`SYS_write = 9999`, passed return `r` to `exit_group`) -> **`exit=218`**!

---

### Lab 1.2 — `show_stack.c` `[DONE!]`
- Compiled cleanly (`2,728` B!) and ran directly on Snapdragon 732G!
- **Predictions `[BOTH NAILED!]`:**
  1. `type 6` (`AT_PAGESZ`) = **`0x1000` = `4096`!** (4 KiB pages — matches `CONFIG_ARM64_4K_PAGES=y`!)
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
  - `0`=`fp`, `1`=`asimd`, `2`=`evtstrm`, `3`=`aes`, `4`=`pmull`, `5`=`sha1`, `6`=`sha2`, `7`=`crc32`, `8`=`atomics`, `9`=`fphp`, `10`=`asimdhp`, `11`=`cpuid`, `12`=`asimdrdm`, `15`=`lrcpc`, `16`=`dcpop`, `20`=`asimddp`
  - *(Notice bit `8` = **`atomics`**! Your Kryo 470 cores support ARMv8.1 LSE hardware atomics — huge preview for Phase 6!)*

---

## Current Experiment — Lab 1.3 (`minilib.h` + `my_cat` + `my_ls`) `[SAFE-RAM]`

**Goal:** Build your own tiny zero-dependency standard library **`minilib.h`** — you'll reuse this header straight through **Phase 3 (PID 1!)**, **Phase 4 (USB NCM shell!)**, **Phase 5**, **Phase 6**, **Phase 8**, **Phase 9**, and **Phase 13**!

### Part A — What goes in `school/phase-01-freestanding-c-syscalls/minilib.h`
1. **Types & constants:** `u8`, `u16`, `u32`, `u64`, `i64`, `AT_FDCWD (-100)`, verified `SYS_*` numbers (from Appendix C of `SWEET_OS_SYLLABUS.md` — remember no `open`/`fork`/`stat` on ARM64!).
2. **Syscall primitives:** `sys0` .. `sys6` (`x8`=nr, `x0..x5`=args, `svc #0`, return `x0`).
3. **String/memory helpers:** `m_strlen`, `m_strcmp`, `m_strncmp`, `m_memcpy`, `m_memset`, `m_memmove`, `m_memcmp`.
   - **SNEAKY CLANG TRAP (`-fno-builtin`!):** Even with `-nostdlib`, at `-O2` Clang recognizes a `for` loop copying bytes and replaces it with `bl memcpy` — which crashes the linker with `undefined symbol: memcpy` (or infinite recursion inside `m_memcpy`!). Compile with **`-fno-builtin`**!
4. **Formatting & parsing:** `m_utoa`, `m_itoa`, `m_hex`, `m_printf(int fd, const char *fmt, ...)` (using Clang's built-in `__builtin_va_list` — works even with `-nostdlib`!), `m_atou64`, `m_parse_hex`.
5. **Syscall wrappers:** `m_openat`, `m_close`, `m_read`, `m_write`, `m_lseek`, `m_fstat`, `m_getdents64`, `m_mmap`, `m_munmap`, `m_mkdirat`, `m_mknodat`, `m_mount`, `m_umount2`, `m_symlinkat`, `m_unlinkat`, `m_clone`, `m_execve`, `m_wait4`, `m_kill`, `m_nanosleep`, `m_ioctl`, `m_reboot`.

### Part B — Two tiny test tools using ONLY `minilib.h`!
- **`my_cat.c`:** Open `argv[1]` with `openat(AT_FDCWD, path, O_RDONLY, 0)`, loop `read()` -> `write(1, ...)` until `0` (EOF) or `< 0` (print `-errno`!).
- **`my_ls.c`:** Open directory with `openat(..., O_RDONLY | O_DIRECTORY, 0)`, call **`SYS_getdents64 (61)`** into a 4 KiB buffer, walk variable-length `struct linux_dirent64` records, and print every entry name!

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
  Why can't we just do `pos += sizeof(struct linux_dirent64)` when stepping through `getdents64` results — why must we use `d->d_reclen` instead?
  > **Your guess:** *"Because the d_name is variable length, and there is no padding so that each struct is not the same lenght probably."*
  >
  > **Spot on!** A filename `"a"` vs `"my-super-long-kernel-filename.c"` changes the record's byte size (`sizeof(struct linux_dirent64)` only knows the fixed header!). *(One tiny bonus fact: the kernel **does** pad each record up to the next **8-byte boundary** so the next `d_ino` stays aligned — and `d_reclen` includes both `d_name` + NUL + that tiny padding!)*

### Lab 1.3 — `minilib.h`, `my_cat.c` & `my_ls.c` `[DONE!]`
- Fixed all 4 bugs cleanly!
- Live proof on `sweetin`:
  - `my_ls /system/bin` = **`450`** vs `ls -a /system/bin` = **`450`** (EXACT match — including `./` and `../`!)
  - `my_cat /data/local/tmp` exited cleanly instead of looping forever on `(usize)-21`! *(Optional polish: print `n` if `n < 0` so you see `-21` = `-EISDIR`!)*

---

### Lab 1.4 — `link.ld` + `layout.c` + `/proc/self/maps` `[DONE!]`
- Matched every single section address (`.text`, `.rodata`, `.data`, `.bss`, `[stack]`) straight to `/proc/self/maps`!
- Verified `.bss` takes 0 bytes on disk (`FileSiz = 0x4`, `MemSiz = 0x1004`), and caught `lld`'s 64 KiB alignment padding (`-Wl,-z,max-page-size=4096`).
- **Prediction 2 `[SURPRISE -> EUREKA!]`:** Writing `42` into `ro_val` crashed with **segfault (`SIGSEGV`)** — *"ohh because it's a read only memory and we are trying to write to ittt"*! Hardware MMU page table (`r--p`) enforced it!

---

## Current Experiment — Lab 1.5 (`traps.c` — ARM64 vs x86-64 C Traps!) `[SAFE-RAM]`

**Big Idea:** C code that "works fine" on your Arch laptop can silently break on an ARM64 phone (and vice versa!). We'll compile the **exact same test** on both CPUs and compare:
1. **`char` signedness:** Is `char` signed (`-128..127`) or unsigned (`0..255`)?
2. **Struct padding:** Why `sizeof(struct { char a; long b; char c; })` isn't `10` bytes (and how `__attribute__((packed))` removes padding at a performance/alignment cost!).
3. **Unaligned 64-bit load:** Does Kryo 470 allow reading a `u64` from an odd address (`buf + 1`), or does it fault (`SIGBUS`)?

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

*(Bonus: run `clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-builtin -fno-stack-protector -fno-pie -no-pie -static -O2 -fuse-ld=lld -Wl,-e,_start traps.c -o traps` for `sweetin` — AND test `(int)(char)-1` on your x86-64 laptop with a 3-line `stdio.h` program or `python3` / `gcc`!)*

- **Prediction Box `[PENDING]`:**
  1. What will `(int)(char)-1` print on **`sweetin` (ARM64)** vs your **Arch laptop (x86-64)**?
  2. What will `sizeof(struct padded)` be (`10`, `16`, or `24`)?
  3. Will `*unaligned` (reading a `u64` from `raw + 1`) **succeed** on Kryo 470 or **crash with `SIGBUS`**?

---

## Live Discoveries & Gotchas (Verified on `sweetin`)
- **`hello_raw` size:** `1,304` bytes total (`ELF 64-bit LSB executable, ARM aarch64, statically linked`)!
  - `.text` (actual code): **`76` bytes (`0x4c`)** — literally 19 instructions!
  - `.rodata` (string): **`41` bytes (`0x29`)**
  - Rest: ELF header (64 B), 5 program headers, 8 section headers, `.symtab`, `.strtab`, BuildID, `.comment`.
- **ARM64 `O_DIRECTORY` trap:** `1 << 14` on ARM64 vs `1 << 16` on x86-64 (`1 << 16` on ARM64 is `O_DIRECT`!).
- **`layout` real `/proc/self/maps` (exact match to `link.ld`!):**
  ```
  00400000-00401000 r-xp 00010000 /data/local/tmp/layout   <- .text   (app_main  = 0x400008)
  00401000-00402000 r--p 00011000 /data/local/tmp/layout   <- .rodata (ro_val    = 0x4010e8)
  00402000-00403000 rw-p 00012000 /data/local/tmp/layout   <- .data   (data_val  = 0x402000)
  00403000-00404000 rw-p 00000000 (no file — zero-filled!) <- .bss    (bss_val   = 0x403000)
  7d576a8000-7d576a9000 r--p [vvar]  |  7d576a9000-7d576aa000 r-xp [vdso]
  7fd2059000-7fd207b000 rw-p [stack]                       <- stack_val = 0x7fd207912c
  ```
- **Why `layout` was 74 KB on disk:** `lld` used `Align=0x10000` (64 KiB file padding!) — NOT `big_bss` (which `-O2` dropped because unused!). Pass `-Wl,-z,max-page-size=4096` to shrink it!
- **`my_ls` & `my_cat`:** both work with zero `libc` (`5.0 KB` / `5.4 KB`)! Testing `my_ls` on `/system/bin` caught `132` vs `448` -> fixed with `while` loop -> **`450 == 450`** exact match with `ls -a`!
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
  Notice `ldp q0, q1` + `stp q0, q1`? Because `const char msg[]` is a *local array*, Clang copied the 41-byte string from `.rodata` onto the stack using 128-bit SIMD registers (`q0..q2`)! (Changing it to `static const char msg[]` avoids the copy!)

## Bugs & Crash Autopsies
- **Failure Mode A — `_start()` without `exit_group` (`add sp, sp, #0x30; ret`):**
  ```asm
  2101e4: d4000001     svc #0             // prints Hello!
  2101e8: 9100c3ff     add sp, sp, #0x30  // unwinds the 48-byte stack copy of msg[]
  2101ec: d65f03c0     ret                // sets PC = x30 (0x0!) -> SIGSEGV!
  ```
  - **Expect on phone:** prints `"Hello from bare EL0 on Snapdragon 732G!"`, then crashes with **`Segmentation fault`** and **`exit=139`** (`128 + 11`, where `11` = `SIGSEGV`)!
- **Lab 1.4 — Writing to `.rodata` (`ro_val` at `0x4010e8`) triggered `SIGSEGV`!**
  - Even after casting away `const` in C, the page table entry for `0x401000–0x402000` is marked **`r--p` (NO write bit!)** — the Snapdragon MMU hardware trapped the `str` instruction and killed the process!
- **Failure Mode B — `SYS_write = 9999` returned `exit=218`!**
  - Why `218`?! Linux saw syscall `9999` doesn't exist, returned **`-38` (`-ENOSYS`)** in `x0`!
  - You passed `-38` to `exit_group(r)`. Unix exit codes only keep the **lowest 8 bits** (`unsigned char`): **`(-38) & 0xff = 256 - 38 = 218`**!
  - **You literally proved two's-complement 8-bit wrap-around AND Linux's raw `-errno` ABI on real silicon!**

## Q&A (Confusions Cleared Up)
- **Q: What does `__asm__ volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory", "cc");` mean?**
  **A:** It's GCC/Clang's **extended inline assembly** — a contract telling the compiler *"emit this raw CPU instruction, and here's what it reads and changes so your optimizer doesn't break my code!"*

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
  - **`__asm__`** — Embed raw assembly right inside C (`asm` works too; `__asm__` always works even in strict `-std=c11`).
  - **`volatile`** — *"Do NOT delete, skip, or move this instruction even if you think nobody uses the result!"* (Without `volatile`, `-O2` could say *"nobody checks the return value of `write`, delete it!"*!)
  - **`"+r"(x0)`** — `"r"` = put variable `x0` in a general-purpose register (we already pinned it to hardware `x0` with `register i64 x0 __asm__("x0")`). The **`+`** means **read AND write**: `x0` goes *into* `svc #0` as arg 1, and the kernel **overwrites** `x0` with the return value! *(Compare: `"=r"` = write-only output; `"+r"` = read+write!)*
  - **`"r"(x8)`** — Input only: the kernel reads syscall number `x8` and promises not to modify it.
  - **`"memory"`** (clobber) — *"The kernel might read or modify ANY memory in our process!"* (Think: `write` reads `msg[]` from memory; `read` fills your buffer in memory!) Without `"memory"`, the optimizer might assume `msg[]` is unused or move writes *after* `svc #0`!
  - **`"cc"`** (clobber) — Condition codes (`NZCV` flags like zero/carry) may be changed — stops the compiler from reusing old comparison flags across `svc #0`.

  **Why does `register ... __asm__("x0")` matter too?** `"r"` alone just says *"any register"*. Combining it with `register i64 x0 __asm__("x0")` guarantees Clang uses the **exact** register the Linux kernel expects (`x0`, not `x9`!).

- **Q: Why was `ret` (and `add sp, sp, #0x30`) NOT in the first disassembly?**
  **A:** Because of **`__builtin_unreachable();`**!
  - Clang doesn't know what `svc #0` with `x8 = 94` does — to Clang, `svc #0` is just an opaque black-box instruction.
  - When `__builtin_unreachable();` was there, we promised Clang: *"The CPU will NEVER reach the closing `}` of `_start()`."* So Clang skipped generating the cleanup (`add sp, sp, #0x30`) and `ret` — saving 8 bytes!
  - Once you deleted `__builtin_unreachable();`, Clang treated `_start()` like a normal `void` function that might return to its caller, so it dutifully emitted `add sp, sp, #0x30; ret`.
  - *(Fun fact: if you keep `exit_group` AND delete `__builtin_unreachable()`, Clang emits `ret` even though it can never actually run because the kernel kills the process inside `svc #0`!)*

- **Q: What is `auxv` (Auxiliary Vector)?**
  **A:** It's just a tiny array of `(type, value)` integer pairs (two `u64`s per entry, ending with `(0, 0)`) that Linux puts right after `envp[]` whenever it starts any program.

  Compare the 3 things on your starting stack:
  | Array | Who wrote it? | What's inside? |
  |---|---|---|
  | `argv[]` | Whoever ran the command (you/shell) | Text arguments: `"/data/local/tmp/show_stack"`, `"hello"`, `"world"` |
  | `envp[]` | Parent process (shell/Android) | Text settings: `"PATH=..."`, `"TERM=..."` |
  | **`auxv[]`** | **The Linux kernel itself** | **Binary hardware/runtime facts only the kernel knows!** |

  For example: `AT_PAGESZ` (`6`) tells `libc` the memory page size (`4096`), `AT_HWCAP` (`16`) is a bitmask of CPU instructions this Snapdragon chip supports (AES, SHA2, CRC32, atomics), `AT_RANDOM` (`25`) points to 16 fresh random bytes (used for stack canaries without an extra syscall!), and `AT_SYSINFO_EHDR` (`33`) points to the **vDSO** (a tiny kernel-mapped page letting `gettimeofday()` run fast in `EL0` without `svc #0`!).

## Key Takeaways (Updated as Phase 1 Progresses)
- Linux jumps to `_start`, NOT `main()`.
- `libc`'s syscall functions (like `write()`) are just thin wrappers that load registers and execute `svc #0` (ARM64), `syscall` (x86-64), or `ecall` (RISC-V).
- Raw Linux syscalls return **`-errno` directly in `x0`** (e.g., `-38` = `-ENOSYS`); exit codes truncate to lowest 8 bits (`-38 -> 218`).
- `__builtin_unreachable()` tells Clang no code runs after `exit_group`, skipping the dead `ret` epilogue.
- Linux hands `argc`, `argv`, `envp`, and `auxv` (including `AT_PAGESZ=4096`, `AT_HWCAP=0x119fff`, `AT_BASE=0` for static, vDSO) straight on the starting stack before `_start`.
- Memory permissions (`r`, `w`, `x`) are enforced **per 4,096-byte page by the CPU's MMU hardware** — writing to `.rodata` (`r--p`) raises `SIGSEGV`, and `.bss` takes **0 bytes on disk**.
