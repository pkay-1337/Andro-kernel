# Phase 1.5 — ARM64 Assembly Crash Course (`x86-64` -> `AArch64` Bridge) (BOARD)

> **Status:** In Progress · **Current Lab:** Lab 1.5A (`hello_asm.S` — Zero-C ARM64 Binary!) ·
> **Updated:** 2026-12-28
> **Goal:** Turn your `x86-64` intuition into fluent ARM64 reading & writing in 1–2 fun sessions!

---

## Phase 1.5 Roadmap (3 Labs = 7 Checkboxes)

| Step | What You'll Build / Prove |
|---|---|
| **Lab 1.5A** | `hello_asm.S` — pure ARM64 assembly printing straight via `svc #0` (zero C, zero `libc`!) |
| **Lab 1.5B** | `fib_asm.S` — loop (`1..10 = 55`) + recursive `fact(5) = 120` + **break `x30` on purpose!** |
| **Lab 1.5C** | Read Clang `-S` (`-O0` vs `-O2`) + decode real kernel entry syntax (`mrs`/`msr`/`eret`) |

---

## Big Picture — Why Learning ARM64 Asm Right Now Pays Off Everywhere

In Phases 2–14, you're going to stare at **real ARM64 instructions** constantly:
- Phase 2: Linux's `arch/arm64/kernel/head.S` — the very first code that wakes up after ABL jumps
  with `x0 = DTB`!
- Phase 6: Memory-ordering barriers (`ldar`, `stlr`, `dmb ish`) fixing real Kryo 470 race bugs!
- Phase 11–12: Reading **kernel oops / `ramoops` crash dumps** (`pc : ...`, `lr : ...`, `Call
  trace:`) so you can spot *exact* crashing lines without guessing!

**Good news:** Because you already know some `x86-64` assembly, **ARM64 is genuinely *simpler* and
cleaner!** Five things that immediately make you smile:
1. **Every instruction is always 4 bytes** (32 bits fixed! x86 ranges from 1 to 15 bytes!).
2. **31 clean uniform registers (`x0`–`x30`) + hardware zero (`xzr`/`wzr`):**
   - `x0`–`x30` = full **64-bit** registers; `w0`–`w30` = bottom **32-bit** halves (writing `w0`
     automatically **zeros** the top 32 bits of `x0`, just like `mov eax, 1` zeros top of `rax`!).
   - **`xzr`/`wzr`** = reads always return `0`, writes vanish! (No `xor eax, eax` needed!)
   - **`x29`** = frame pointer (`rbp`), **`x30`** = **link register** (`lr`, holds return address!).
3. **Strict Load/Store design:** You can **never** do `add [x0], x1`! Memory is ONLY touched by
   load/store instructions (`ldr`, `str`, `ldp`, `stp`). Math happens strictly in registers!
4. **3-operand math:** `add x0, x1, x2` means `x0 = x1 + x2` (destination is **first**, just like
   Intel x86 syntax — and it doesn't destroy `x1`!).
5. **No `push` / `pop`!** Instead, ARM64 moves **pairs** of registers (keeping `sp` **16-byte
   aligned**!):
   - `stp x29, x30, [sp, #-16]!` -> `sp -= 16; store x29, x30` (`!` = update `sp` before storing!)
   - `ldp x29, x30, [sp], #16`   -> `load x29, x30; sp += 16` (no `!` — updates `sp` *after* load!)

---

## Your `x86-64` -> `ARM64` Rosetta Stone

| Operation | `x86-64` (Intel syntax) | `ARM64` (`AArch64`) | Plain-English Note |
|---|---|---|---|
| Copy / immediate | `mov rax, rbx` / `mov eax, 42` | `mov x0, x1` / `mov w0, #42` | `dst` first! `#` = constant |
| Zero a register | `xor eax, eax` | `mov x0, xzr` | Hardware zero register! |
| Load / Store RAM | `mov rax, [rbx + 8]` | `ldr x0, [x1, #8]` / `str ...` | `ldrb`/`strb` = 1 byte! |
| Address of label | `lea rax, [rip + msg]` | `adrp x0, msg` + `add x0, x0, :lo12:msg` | 4 KiB page + low 12-bit offset! |
| Arithmetic | `add rax, rbx` | `add x0, x1, x2` | `x0 = x1 + x2` (3-operand!) |
| Compare + jump | `cmp rax, rbx; je lbl` | `cmp x0, x1; b.eq lbl` | Also `b.ne`, `b.lt`, `b.le`, `b.gt` |
| Zero check + jump | `test eax, eax; jz lbl` | `cbz w0, lbl` / `cbnz w0, lbl` | **1 instruction!** (Saw in Lab 1B.1!) |
| Bit test + jump | `test eax, 1; jnz lbl` | `tbnz w0, #0, lbl` / `tbz` | **1 instruction!** |
| Call / Return | `call fn` / `ret` | `bl fn` / `ret` | `bl` puts return PC in **`x30`!** |
| Push / Pop pair | `push rbp; push rbx` | `stp x29, x30, [sp, #-16]!` | Reverse: `ldp x29, x30, [sp], #16` |
| Syscall | `syscall` (`rax`, `rdi..`) | `svc #0` (`x8`, `x0..x5`) | Return in `x0`! |
| Break / Wait IRQ | `int3` / `hlt` | `brk #0` / `wfi` | Debugger trap / CPU sleep |
| Memory fence | `mfence` | `dmb ish` / `dsb ish` / `isb` | Phase 6 multicore safety! |
| System reg (EL1) | `mov rax, cr3` | `mrs x0, ttbr0_el1` / `msr` | Kernel MMU, timers, `VBAR_EL1` |
| Trap return (EL1) | `iretq` | `eret` | Restores `PC = ELR_EL1`! |

---

## Current Experiment — Lab 1.5A (`hello_asm.S` — Zero C!) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST
Every OS kernel starts life in **pure assembly** before a single line of C can run (no stack yet,
no `.bss` zeroed yet, no `libc`!). In `Lab 1.5A`, we write a **complete executable in pure ARM64
assembly** — no C compiler logic, no hidden stack copies (`q0..q2`!), literally **every single
instruction hand-picked by you**!

### (b) Step-by-Step Walkthrough — How `adrp` + `add` Finds `msg`
Why doesn't ARM64 have a single `mov x1, #full_64bit_addr` instruction?
Because **every ARM64 instruction is only 32 bits wide!** You physically *cannot* cram a 64-bit
memory address inside a 32-bit instruction! So ARM64 uses **2 instructions** to load any label:
```text
  Suppose `msg` lives at virtual address 0x0000_0000_0020_0123:
    adrp x1, msg              -> loads 4 KiB PAGE base:  0x0000_0000_0020_0000 (bottom 12 bits = 0)
    add  x1, x1, :lo12:msg    -> adds bottom 12 bits:    +              0x0123
                                                         ---------------------
                                 x1 = exact address:     0x0000_0000_0020_0123!
```
*(Exact same reason `hello_raw` had `msg` copied on `sp` in Lab 1.1 — now `x1` points **straight
into `.rodata`**!)*

### (c) Prediction Box `[PENDING]`
1. In `hello_asm.S` below, how many **total machine instructions** will be in `.text`? (Compare to
   Clang's `hello_raw`, which had `76` bytes = `19` instructions!)
2. What exact number will `msg_len = . - msg` evaluate to at assemble time (and why does `.` mean
   "current byte position right here")?
3. Look at `mov x8, #64` and `mov x8, #94`: if you forgot the last 3 lines (`exit_group`), what
   would `hello_asm` print and what exit code would the shell show?

### (d) Code & Run — `school/phase-01.5-arm64-asm/hello_asm.S`
```asm
/* Pure ARM64 Linux executable — zero C, zero libc, zero crt1.o! */
.section .rodata
msg:
    .ascii "Hello from pure ARM64 assembly!\n"
    .equ msg_len, . - msg          /* '.' = current offset; subtracts start of msg! */

.section .text
.global _start
_start:
    /* write(fd=1, buf=msg, len=msg_len) */
    mov  x0, #1                    /* x0 = stdout (1) */
    adrp x1, msg                   /* x1 = 4 KiB page containing msg */
    add  x1, x1, :lo12:msg         /* x1 += offset of msg within that 4 KiB page */
    mov  x2, #msg_len              /* x2 = byte count */
    mov  x8, #64                   /* x8 = SYS_write (64) */
    svc  #0                        /* trap EL0 -> EL1! */

    /* exit_group(code=7) */
    mov  x0, #7                    /* x0 = exit status 7 */
    mov  x8, #94                   /* x8 = SYS_exit_group (94) */
    svc  #0                        /* trap EL0 -> EL1 (never returns!) */
```

Assemble, inspect, push & run on `sweetin`:
```bash
cd /home/pk/sweet-flash/school/phase-01.5-arm64-asm
clang -target aarch64-linux-elf -nostdlib -static \
  -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
  hello_asm.S -o hello_asm
ls -lh hello_asm
llvm-objdump -d hello_asm
adb push hello_asm /data/local/tmp/hello_asm
adb shell 'chmod +x /data/local/tmp/hello_asm; /data/local/tmp/hello_asm; echo "exit=$?"'
```

---

## Live Discoveries & Gotchas
*(Will fill in as we run Labs 1.5A–1.5C on `sweetin`!)*

## Q&A (Confusions Cleared Up)
*(Will grow as questions come up!)*

## Key Takeaways (Updated as Phase 1.5 Progresses)
*(Will distill each lab's proof right here!)*
