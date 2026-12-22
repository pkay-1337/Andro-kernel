# Phase 1 — Freestanding C, ELF Internals & Raw ARM64 Syscalls (BOARD)

> **Status:** In Progress · **Current Lab:** Lab 1.2 (`show_stack`) · **Updated:** 2026-12-22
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

## Current Experiment — Lab 1.2 (`show_stack.c` — Spying on the Kernel's Secret Stack!) `[SAFE-RAM]`

**Big Idea:** Before Linux jumps to `_start()`, **where do `argc`, `argv[]`, environment variables (`PATH=...`), and CPU info come from?** Linux pushes all of them onto your stack — `sp` points straight to this layout the *exact instant* `_start` runs:

```
  [sp + 0x00]   argc        (64-bit integer: how many args)
  [sp + 0x08]   argv[0]     (char * -> "./show_stack")
  [sp + 0x10]   argv[1]     (char * -> "hello")
  ...           NULL        (8 zero bytes marking end of argv)
  ...           envp[0]     (char * -> "PATH=...")
  ...           NULL        (8 zero bytes marking end of envp)
  ...           auxv[0]     (two u64s: type, value)  <-- bonus secret facts from kernel!
  ...           (0, 0)      (AT_NULL marks end of auxv)
```

*(Why a tiny 2-instruction assembly `_start`? Because a C function prologue might move `sp` before we read it! So `_start` grabs `x0 = sp` FIRST and branches straight to `c_entry(u64 *sp)`.)*

**Save to** `/home/pk/sweet-flash/school/phase-01-freestanding-c-syscalls/show_stack.c`:

```c
typedef long i64;
typedef unsigned long u64;

#define SYS_write       64
#define SYS_exit_group  94

static inline i64 sys1(i64 nr, i64 a0) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8) : "memory", "cc");
    return x0;
}

static inline i64 sys3(i64 nr, i64 a0, i64 a1, i64 a2) {
    register i64 x8 __asm__("x8") = nr;
    register i64 x0 __asm__("x0") = a0;
    register i64 x1 __asm__("x1") = a1;
    register i64 x2 __asm__("x2") = a2;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory", "cc");
    return x0;
}

static void puts_raw(const char *s) {
    u64 n = 0;
    while (s[n]) n++;
    sys3(SYS_write, 1, (i64)s, (i64)n);
}

static void put_u64(u64 v) {
    char buf[24];
    int i = 23;
    buf[i] = '\0';
    if (v == 0) buf[--i] = '0';
    while (v) { buf[--i] = (char)('0' + (v % 10)); v /= 10; }
    puts_raw(&buf[i]);
}

static void put_hex(u64 v) {
    const char *h = "0123456789abcdef";
    char buf[19];
    buf[0] = '0'; buf[1] = 'x';
    for (int i = 0; i < 16; i++) buf[2 + i] = h[(v >> ((15 - i) * 4)) & 0xf];
    buf[18] = '\0';
    puts_raw(buf);
}

void c_entry(u64 *sp) {
    u64 argc = sp[0];
    puts_raw("argc = "); put_u64(argc); puts_raw("\n");

    char **argv = (char **)&sp[1];
    for (u64 i = 0; i < argc; i++) {
        puts_raw("argv["); put_u64(i); puts_raw("] = ");
        puts_raw(argv[i]); puts_raw("\n");
    }

    char **envp = &argv[argc + 1];
    u64 e = 0;
    while (envp[e]) {
        if (e < 5) {
            puts_raw("envp["); put_u64(e); puts_raw("] = ");
            puts_raw(envp[e]); puts_raw("\n");
        }
        e++;
    }
    puts_raw("total envp = "); put_u64(e); puts_raw("\n");

    u64 *auxv = (u64 *)&envp[e + 1];
    puts_raw("--- auxv (key = value) ---\n");
    for (u64 i = 0; auxv[i] != 0; i += 2) {
        puts_raw("  type "); put_u64(auxv[i]);
        puts_raw(" = "); put_hex(auxv[i + 1]); puts_raw("\n");
    }

    sys1(SYS_exit_group, 0);
    __builtin_unreachable();
}

/* Grab the untouched stack pointer into x0 BEFORE any C prologue runs! */
__asm__(
    ".global _start\n"
    "_start:\n"
    "    mov x0, sp\n"
    "    b c_entry\n"
);
```

Compile, push, and run with two extra arguments:
```bash
clang -target aarch64-linux-elf -nostdlib -ffreestanding -fno-stack-protector \
      -fno-pie -no-pie -static -O2 -Wall -Wextra -fuse-ld=lld -Wl,-e,_start \
      show_stack.c -o show_stack
adb push show_stack /data/local/tmp/show_stack
adb shell 'chmod +x /data/local/tmp/show_stack; /data/local/tmp/show_stack hello world'
```

- **Prediction Box `[PENDING]`:**
  1. Look for **`type 6`** (`AT_PAGESZ`) in the `auxv` output — what hex value do you expect (`0x1000` = 4096, `0x10000` = 65536, something else)?
  2. What will `argv[0]` be? What will `argc` be?
- **Key `auxv` types to spot in your output (from the syllabus):**
  - `6` = `AT_PAGESZ` (page size in bytes)
  - `16` = `AT_HWCAP` (CPU hardware features bitmask — compare with `/proc/cpuinfo` `Features`!)
  - `25` = `AT_RANDOM` (16 random bytes from kernel for stack canaries/ASLR!)
  - `31` = `AT_EXECFN` (exact path string passed to `execve`)
  - `33` = `AT_SYSINFO_EHDR` (address of the **vDSO** — tiny fake shared library injected by Linux!)


---

## Live Discoveries & Gotchas (Verified on `sweetin`)
- **`hello_raw` size:** `1,304` bytes total (`ELF 64-bit LSB executable, ARM aarch64, statically linked`)!
  - `.text` (actual code): **`76` bytes (`0x4c`)** — literally 19 instructions!
  - `.rodata` (string): **`41` bytes (`0x29`)**
  - Rest: ELF header (64 B), 5 program headers, 8 section headers, `.symtab`, `.strtab`, BuildID, `.comment`.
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
