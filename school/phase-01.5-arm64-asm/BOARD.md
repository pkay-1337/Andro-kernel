# Phase 1.5 — ARM64 Assembly Crash Course (`x86-64` -> `AArch64` Bridge) (BOARD)

> **Status:** DONE (`7/7`)! · **Next Chapter:** Phase 2 (`school/phase-02-boot-chain-dtb-ramoops/`) ·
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

### Verbose Breakdown of Every Group Above (No Rushing!)

#### 1. ARM64 Register Roles (`AAPCS64` — Who Owns What?)
| Registers | Role | x86-64 Cousin |
|---|---|---|
| `x0` – `x7` | Function args 1..8 (return value in `x0`!) | `rdi, rsi, rdx, rcx, r8, r9` |
| `x8` | Linux syscall number (for `svc #0`!) | `rax` |
| `x9` – `x15` | Temp / scratch (caller-saved; callee can trash them!) | `r10, r11` |
| `x16` – `x17` | Linker / PLT scratch (`ip0`, `ip1`) | — |
| `x18` | Platform-reserved (Linux/Android shadow call stack) | — |
| `x19` – `x28` | **Callee-saved** (if a function uses them, it MUST restore them!) | `rbx, r12..r15` |
| `x29` (`fp`) | **Frame pointer** (linked list for panic backtraces!) | `rbp` |
| `x30` (`lr`) | **Link register** (holds return address after `bl`!) | *(pushed on stack by `call`)* |
| `sp` | Stack pointer — **MUST stay 16-byte aligned!** | `rsp` |
| `xzr` / `wzr` | Hardwired zero (reads `0`, writes discarded!) | *(none!)* |

#### 2. `stp` & `ldp` — ARM64's Pairwise "Push" and "Pop" (With Stack Diagrams!)
ARM64 has **no `push` or `pop`**. Because `sp` must stay **16-byte aligned**, pushing 1 single
8-byte register would leave `sp` misaligned! So ARM64 moves **pairs** of 8-byte registers in ONE
4-byte instruction: **`stp`** (*STore Pair*) and **`ldp`** (*LoaD Pair*)!

Watch the **3 addressing styles** (imagine `sp` starts at **`0x7000`**; stack grows DOWN!):
```text
  (A) PRE-INDEX — stp x29, x30, [sp, #-16]!    (notice the '!' = UPDATE sp FIRST!)
      Step 1: sp = 0x7000 - 16 = 0x6FF0
      Step 2: store x29 -> [0x6FF0..0x6FF7],  x30 -> [0x6FF8..0x6FFF]
      Result: sp is now 0x6FF0!  (exact ARM64 equivalent of `push x29; push x30`!)

      RAM after stp:
        0x7000:  (previous caller's frame)
        0x6FF8:  [ saved x30 (return addr!) ]
        0x6FF0:  [ saved x29 (old frame!)   ]  <-- sp points here!

  (B) POST-INDEX — ldp x29, x30, [sp], #16     ('#16' OUTSIDE [] = UPDATE sp AFTER!)
      Step 1: load x29 <- [0x6FF0..0x6FF7],  x30 <- [0x6FF8..0x6FFF]
      Step 2: sp = 0x6FF0 + 16 = 0x7000
      Result: sp is back at 0x7000!  (exact ARM64 equivalent of `pop x30; pop x29`!)

  (C) PLAIN OFFSET — stp x29, x30, [sp, #16]   (NO '!', offset INSIDE [] = sp UNCHANGED!)
      Writes x29 to [sp+16], x30 to [sp+24]; sp stays 0x6FF0! (Saw this in link_a_O0.o!)
```

#### 3. Loads, Stores & Width Suffixes (`ldr` / `str`)
- `ldr x0, [x1]` -> load **8 bytes** (`u64`/`i64`) into `x0`.
- `ldr w0, [x1]` -> load **4 bytes** (`u32`/`i32`) into `w0` (zeros top 32 bits of `x0`!).
- `ldrh` / `strh` -> **2 bytes** (`halfword`, `u16`).
- `ldrb` / `strb` -> **1 byte** (`u8`, zero-extends!).
- `ldrsb` / `ldrsh` / `ldrsw` -> **sign-extending** loads (fills upper bits with sign bit!).
- `[x1, #8]` -> read from address `x1 + 8` (byte offset `#8` — just like `[rbx + 8]`!).

#### 4. Calls, Jumps & Flags (`bl`, `b`, `cmp`, `cbz`, `tbnz`)
- **`b label`** = unconditional jump (`jmp`). Does **NOT** touch `x30`.
- **`bl label`** = **Branch with Link** (`call`): saves `PC + 4` (next instruction!) into **`x30`**,
  then jumps to `label`. **Trap (we break this in Lab 1.5B!):** `bl` does **NOT** push onto the
  stack! If `main` calls `bl foo`, `x30` holds the return address inside `main`. When `foo` runs
  `bl bar`, **`foo`'s `bl` overwrites `x30`** — unless `foo` saved `x30` with `stp x29, x30, ...`!
- **`ret`** = jump to the address inside `x30` (`ret x1` jumps to `x1` if specified!).
- **`cmp x0, x1`** = secretly runs `subs xzr, x0, x1` (subtracts, discards result into `xzr`, sets
  `NZCV` flags: Negative, Zero, Carry, oVerflow!). Follow with **`b.eq`**, `b.ne`, `b.lt`, `b.le`,
  `b.gt`, `b.ge` (signed) or `b.lo`/`b.hi` (unsigned)!
- **`cbz w0, lbl` / `cbnz w0, lbl`** = Compare & Branch on Zero / Not Zero — skips `cmp` completely!
- **`tbz w0, #3, lbl` / `tbnz w0, #3, lbl`** = Test Bit #3 & Branch on Zero / Not Zero — single
  instruction to check any single flag bit (0..63)!

#### 5. Privileged & Multicore Instructions (Preview for Phases 2, 6, 11!)
- **`brk #0`** = software breakpoint (like `int3` — triggers debugger trap!).
- **`wfi`** = *Wait For Interrupt* (puts a CPU core to sleep until an IRQ wakes it — kernel idle!).
- **`dmb ish` / `dsb ish` / `isb`** = memory & instruction barriers (stop ARM64 from reordering
  reads/writes across cores or stale-fetching instructions after modifying page tables/JIT code!).
- **`mrs x0, ttbr0_el1` / `msr ttbr0_el1, x0`** = read/write **special system registers** (only
  allowed in `EL1` kernel mode — trying in `EL0` crashes with `SIGILL`! Controls MMU page-table
  pointer `ttbr0_el1`, vector table `vbar_el1`, timer `cntfrq_el0` which IS readable in `EL0`!).
- **`eret`** = *Exception Return* (kernel's `iretq`): atomically jumps `EL1 -> EL0` (or back from
  an IRQ), restoring `PC` from `ELR_EL1` and flags/mode from `SPSR_EL1`!

---

## Lab 1.5A — `hello_asm.S` (Zero C!) `[DONE!]`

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

### (c) Prediction Box `[VERIFIED!]`
1. In `hello_asm.S` below, how many **total machine instructions** will be in `.text`? (Compare to
   Clang's `hello_raw`, which had `76` bytes = `19` instructions!)
   > *9 only* — **EXACT!** (`36` bytes total, **`1,224` B** ELF — beat Clang's `hello_raw`!)
2. What exact number will `msg_len = . - msg` evaluate to at assemble time (and why does `.` mean
   "current byte position right here")?
   > *the address where msg_len is stored at.*
   > **Close!** `.` is the current address right after `"\n"`, and subtracting `msg` (start address)
   > gives the **length = `32` (`0x20`)**! (Not stored in RAM — baked straight into `mov x2, #0x20`!)
3. Look at `mov x8, #64` and `mov x8, #94`: if you forgot the last 3 lines (`exit_group`), what
   would `hello_asm` print and what exit code would the shell show?
   > *It would print the message but UB after that, most probably segfault* — **RIGHT!** Without even
   > a `ret`, the CPU falls off `.text` into zero bytes (`0x00000000` = invalid ARM64 opcode `UDF`)
   > -> `SIGILL` (`132`) or `SIGSEGV` (`139`)!

**Verified Output (`hello_asm` = `1,224` B, `exit=7` on Snapdragon 732G!):**
```asm
000000000020119c <_start>:
  20119c: d2800020  mov x0, #0x1            // fd = stdout
  2011a0: d503201f  nop                     // lld relaxed adrp -> nop!
  2011a4: 10ff7ec1  adr x1, 0x20017c <msg>  // msg is only 4,136 B away (< 1 MiB)!
  2011a8: d2800402  mov x2, #0x20           // len = 32
  2011ac: d2800808  mov x8, #0x40           // SYS_write = 64
  2011b0: d4000001  svc #0
  2011b4: d28000e0  mov x0, #0x7            // exit code = 7
  2011b8: d2800bc8  mov x8, #0x5e           // SYS_exit_group = 94
  2011bc: d4000001  svc #0
```

---

## Lab 1.5B — `fib_asm.S` (Loops, Recursion & Breaking `x30`!) `[DONE!]`

### (a) Real-World Problem & Context FIRST
Every function in Linux either:
- **Leaf function** (calls *nobody* — like `sum10` below): `x30` is never touched, so it needs **zero
  stack memory** and just ends with `ret`!
- **Non-leaf function** (calls another function or itself — like recursive `fact(5)`): its own `bl`
  **overwrites `x30`**! If it forgets to save `x29`/`x30` on the stack (`stp x29, x30, [sp, #-32]!`)
  — AND forgets to save local values like `n` in callee-saved **`x19`** — returning jumps straight
  back into *itself* forever!

### (b) Step-by-Step Stack & Register Trace (`fact(3)`!)
```text
  _start runs `bl fact` (x0=3, x30 = addr inside _start)
    |
    +-- fact(3): stp x29, x30, [sp, #-32]!  (saves _start's return addr!)
    |            str x19, [sp, #16]         (saves caller's x19)
    |            mov x19, x0                (x19 = 3)
    |            sub x0, x0, #1             (x0 = 2)
    |            bl fact                    (x30 = addr of `mul` inside fact!)
    |     |
    |     +-- fact(2): saves fact's x29/x30, saves x19=3, sets x19=2, calls fact(1)
    |     |     |
    |     |     +-- fact(1): 1 <= 1 -> x0 = 1 -> pops & `ret` -> back to `mul` in fact(2)!
    |     |
    |     +-- fact(2): mul x0, 1, 2 (=2) -> pops x19=3 & old x30 -> `ret` -> `mul` in fact(3)!
    |
    +-- fact(3): mul x0, 2, 3 (=6) -> pops _start's x30 -> `ret` -> back to _start!
```
*(Notice why `x19` is saved in `fact` AND not `x0`: `x0` gets **clobbered** by the return value of
the recursive call `fact(n - 1)`!)*

### (c) Prediction Box `[PENDING]`
1. What exact `exit=$?` value will `_start` return when adding **`sum10()` (`1..10`)** +
   **`fact(5)`**?
2. **Failure Mode:** If you delete `stp x29, x30, [sp, #-32]!` and `ldp x29, x30, [sp], #32` from
   `fact` (leaving `bl fact` to overwrite `x30`!), what happens when you run it on `sweetin` —
   infinite loop (hang), `SIGSEGV`, or wrong number?
3. Why did `sum10` NOT need `stp x29, x30` or `sp` at all?

### (d) Code & Run — `school/phase-01.5-arm64-asm/fib_asm.S`
```asm
/* Leaf loop (sum10 = 55) + recursive non-leaf (fact(5) = 120) -> exit 175! */
.section .text
.global _start

/* Leaf function: never calls `bl`, so x30 stays untouched — zero stack! */
sum10:
    mov  x0, xzr                /* sum = 0 */
    mov  x1, #1                 /* i = 1 */
.Lloop:
    add  x0, x0, x1             /* sum += i */
    add  x1, x1, #1             /* i++ */
    cmp  x1, #10                /* compare i vs 10 (subs xzr, x1, #10) */
    b.le .Lloop                 /* loop while i <= 10 */
    ret

/* Non-leaf recursive function: MUST save x29, x30, and callee-saved x19! */
fact:
    stp  x29, x30, [sp, #-32]!  /* sp -= 32 (16-byte aligned!); save fp & lr */
    mov  x29, sp                /* frame pointer links call stack */
    str  x19, [sp, #16]         /* save caller's x19 */

    cmp  x0, #1
    b.le .Lbase                 /* if (n <= 1) return 1 */

    mov  x19, x0                /* keep n safe across recursive `bl` */
    sub  x0, x0, #1             /* arg = n - 1 */
    bl   fact                   /* x0 = fact(n - 1); OVERWRITES x30! */
    mul  x0, x0, x19            /* x0 = fact(n - 1) * n */
    b    .Ldone

.Lbase:
    mov  x0, #1

.Ldone:
    ldr  x19, [sp, #16]         /* restore caller's x19 */
    ldp  x29, x30, [sp], #32    /* restore fp & lr; sp += 32 */
    ret

_start:
    bl   sum10                  /* x0 = 55 */
    mov  x19, x0                /* save 55 (ok in _start: never returns!) */
    mov  x0, #5                 /* arg = 5 */
    bl   fact                   /* x0 = 120 */
    add  x0, x0, x19            /* x0 = 120 + 55 = 175 */
    mov  x8, #94                /* SYS_exit_group */
    svc  #0
```

Assemble, push & run on `sweetin`:
```bash
clang -target aarch64-linux-elf -nostdlib -static \
  -fuse-ld=lld -Wl,-e,_start -Wl,-z,max-page-size=4096 \
  fib_asm.S -o fib_asm
adb push fib_asm /data/local/tmp/fib_asm
adb shell 'chmod +x /data/local/tmp/fib_asm; /data/local/tmp/fib_asm; echo "exit=$?"'
```
*(Then run the **Failure Mode**: replace `stp x29, x30, [sp, #-32]!` with `sub sp, sp, #32` and
`ldp x29, x30, [sp], #32` with `add sp, sp, #32` so ONLY saving `x30` breaks — rebuild as
`fib_asm_bad`, and run `adb shell 'timeout 2 /data/local/tmp/fib_asm_bad; echo "exit=$?"'`!)*

**Verified Win (Student Wrote `fib_asm.S` From Scratch — `exit=175` on `sweetin`!):**
- `sum10` (`55`) + recursive `fact(5)` (`120`) = **`exit=175`**!
- **Bonus organic discovery:** On the first draft, forgetting `ldp x19, x20` + `ldp x29, x30` in
  `end:` caused the **exact** `x30` infinite-return loop live on `sweetin` (plus uninitialized `x1`
  and `b.ne` stopping at `9` instead of `10` in `sum10`)! Fixed cleanly with LIFO `ldp` pops +
  `mov x1, xzr` + `b.le`! *(Optional tiny polish: add `mov x29, sp` after saving `x29, x30` to
  complete the panic `Call trace:` linked list!)*

---

## Lab 1.5C — Read Clang `-S` & Real Kernel Entry Syntax! `[DONE!]`

### (a) Real-World Problem & Context FIRST
Most of the time you will **READ** ARM64 assembly rather than write it — either:
1. Checking what Clang `-O2` actually emitted from your C code (`-S` flag — no disassembler needed!)
2. Reading the very first lines of Linux booting in **`arch/arm64/kernel/head.S`** (Phase 2!) and
   **`entry.S`** (the exception vector table that catches EVERY `svc #0`, IRQ, and `SIGSEGV`!).

### (b) One Single Story That Explains ALL 4 Kernel-Entry Instructions!

Watch what happens inside your Snapdragon 732G during a single `svc #0` syscall (every single
instruction below snaps right into place!):

```text
  Your app (EL0) runs `svc #0`
       |
       v  (1) CPU hardware FREEZES your app, saves:
       |        - next instruction addr (PC + 4)  -->  ELR_EL1
       |        - current mode (EL0) & NZCV flags -->  SPSR_EL1
       |      Then CPU reads VBAR_EL1 (must be 2 KiB-aligned -> `.align 11`!)
       |      and jumps to slot #8 (+0x400 bytes inside the 2,048-byte table!).
       |
       v  (2) Linux kernel runs in EL1!
       |      (At boot, head.S plugged that table's address in using:
       |         adr  x0, vectors
       |         msr  vbar_el1, x0   <-- write system knob!
       |         isb                 <-- flush prefetched pipeline!)
       |
       v  (3) Kernel runs sys_write() and drops the result in x0.
       |
       v  (4) Kernel runs `eret`:
                atomically sets PC = ELR_EL1 AND PSTATE = SPSR_EL1 (EL1 -> EL0!)
                Your app resumes right after `svc #0` with the answer in x0!
```

Now zoom in on each of the 5 items:

1. **`.align 11` & the Exception Vector Table (`VBAR_EL1`):**
   - When something urgent interrupts the CPU (`svc #0`, hardware timer IRQ, `SIGSEGV` Data Abort,
     illegal instruction), the CPU has **16 fixed jump slots** laid back-to-back in RAM — the
     **Exception Vector Table** (`4` situations x `4` event types: Sync, IRQ, FIQ, SError).
   - **Each slot is exactly `128` bytes (`0x80` = 32 instructions)** -> `16 x 128 = 2,048` bytes!
   - **Why `.align 11`?** On ARM64, `.align N` means align to **`2^N` bytes** (`2^11 = 2,048` =
     `0x800`!). Hardware *literally ignores the bottom 11 bits* of `VBAR_EL1` (assumes they're `0`)!
     So the table **must** start at an address ending in `00000000000` in binary (like `...000` or
     `...800` in hex)!

2. **`mrs` & `msr` (Touching CPU Control Knobs):**
   - Normal `x0`–`x30` hold your C data; **system registers** (`vbar_el1`, `ttbr0_el1`, `elr_el1`,
     `spsr_el1`, `currentel`, `cntfrq_el0`) are **silicon control knobs** inside the CPU itself!
   - Normal `mov` can't touch them — you need two dedicated instructions (destination on the LEFT,
     just like `mov`!):
     - **`mrs x0, ttbr0_el1`** — **M**ove **R**egister from **S**ystem reg (**READ** a knob!)
     - **`msr vbar_el1, x0`** — **M**ove **S**ystem reg from **R**egister (**WRITE** a knob!)
   - **Privilege tip in the name:** ending in **`_el1`** = kernel-only (`EL0` gets `SIGILL`!);
     ending in **`_el0`** (like `cntfrq_el0` timer freq!) = readable by normal apps!

3. **`isb` (*Instruction Synchronization Barrier*):**
   - Modern CPUs **prefetch** instructions 10+ steps ahead while earlier instructions are still
     finishing! If you flip a critical knob with `msr vbar_el1, x0` (or turn on the MMU!), the CPU
     may already have pre-fetched the next lines using the **old** setting!
   - **`isb`** says: *"Stop! Throw away everything prefetched in the pipeline and fetch fresh from
     scratch **after** my `msr` finishes!"*

4. **`eret` (*Exception Return* — Why Kernel Can't Use `ret`!):**
   - Normal `ret` ONLY sets `PC = x30` — it would leave the CPU stuck in **`EL1` kernel mode**
     (giving your app full god-mode control of the whole phone — catastrophic security hole!).
   - **`eret`** does two things **atomically in one instruction**:
     1. Restores **`PC = ELR_EL1`** (exact line right after `svc #0`!)
     2. Restores **`PSTATE = SPSR_EL1`** (drops **`EL1 -> EL0`** and restores saved `NZCV` flags!)

5. **Reading `clang -S` (Why So Many Lines Start With `.`):**
   - Lines starting with a dot (`.file`, `.loc`, `.cfi_startproc`, `.size`, `.ident`) are **NOT
     CPU instructions** — they're just sticky notes for the assembler and `gdb` debugger!
   - Stripping them out with `grep -vE` leaves just clean labels + ARM64 instructions you already
     recognize!

### (c) Prediction Box `[VERIFIED — AWESOME CATCHES!]`
1. Compare `my_ls.c` compiled with `clang -target aarch64-linux-elf -S -O0` vs **`-O2`**:
   > *what is this line? `"sub sp, sp, #1, lsl #12"` / stp does sp #-96 in O2 vs sub sp in O0 /
   > lot's of ldr in O0 / Where is svc #0 in O0???? / adrp used for stack canary + lo12*
   - **`sub sp, sp, #1, lsl #12`:** `lsl #12` = left shift by `12` (`1 << 12 = 4,096`!) — that's
     **`i8 buf[4096]`** in `my_ls.c`! `sub`'s immediate only holds `0..4095` (12 bits), so `4096` is
     encoded as `1 << 12`!
   - **`svc #0` count:** `my_ls_O0.s` = **only `3`** (hidden inside un-inlined `sys1`/`sys3`/`sys4`
     functions!); `my_ls_O2.s` = **`17`** (inlined straight into `app_main`!).
   - **`stp x29, x30, [sp, #-96]!` (`-O2`):** Reserving room for `x19`–`x26` + `x28` upfront so
     variables stay in registers instead of constant `str`/`ldr` spills to the stack (`-O0`)!
   - **`__stack_chk_guard` (`adrp :got:`):** Because Lab 1.5C omitted `-fno-stack-protector`, Clang
     injected stack canaries automatically (saved at `[x29, #-8]`)!
   - **Line counts:** `my_ls_O0.s` = `1,372` lines vs `my_ls_O2.s` = `1,386` lines (inlining
     `m_printf` made text slightly longer for much faster execution!).
2. `.align 11` (`2,048` B) divided into `16` slots -> how many bytes / instructions per slot?
   > *32* — **EXACT!** (`2,048 / 16 = 128` bytes = **`32` four-byte instructions** per slot!)
3. Executing `mrs x0, ttbr0_el1` in `EL0`:
   > *sigkill* — **Close!** It's **`SIGILL`** (Illegal Instruction, exit `132` = `128 + 4`), NOT
   > `SIGKILL` (`9`). The CPU hardware itself traps privileged instructions in `EL0`!
### (d) Hands-On Commands (Arch Laptop — Fast & Fun!)
1. **Generate & compare `-O0` vs `-O2` assembly from your OWN `my_ls.c`:**
   ```bash
   cd /home/pk/sweet-flash/school/phase-01.5-arm64-asm
   clang -target aarch64-linux-elf -I../phase-01-freestanding-c-syscalls \
     -ffreestanding -fno-builtin -S -O0 ../phase-01-freestanding-c-syscalls/my_ls.c -o my_ls_O0.s
   clang -target aarch64-linux-elf -I../phase-01-freestanding-c-syscalls \
     -ffreestanding -fno-builtin -S -O2 ../phase-01-freestanding-c-syscalls/my_ls.c -o my_ls_O2.s
   wc -l my_ls_O0.s my_ls_O2.s
   grep -vE '^\s*\.(cfi|loc|file|ident|addrsig)' my_ls_O2.s | head -n 60
   ```
   *(Try spotting `svc #0`, `stp x29, x30`, `adrp`, `cbz`, and `ldrb`/`ldrh` inside `my_ls_O2.s`!)*

2. **Bonus `sweetin` live check (read `cntfrq_el0` — ALLOWED from `EL0`!):**
   Remember we said `ttbr0_el1` is `EL1`-only, while **`cntfrq_el0`** (the hardware timer tick rate!)
   ends in **`_el0`** so normal apps CAN read it! Try reading it in a 5-line `.S` file later (or
   we'll measure it right in Phase 5!).

---

## Live Discoveries & Gotchas
- **Lab 1.5B (`fib_asm`, `exit=175`):** Student wrote leaf `sum10` + recursive `fact(5)` from
  skeleton! Organically hit & fixed the real `x30` infinite-return bug (missing LIFO `ldp`), plus
  `x1` init and `b.ne` -> `b.le` off-by-one!
- **Lab 1.5A (`hello_asm` = `1,224` B, `36` B `.text`, `exit=7`):** Beat Clang's `hello_raw`
  (`1,304` B / `76` B `.text`) by more than **2x smaller code**!
- **`lld` `adrp`+`add` -> `nop`+`adr` relaxation:** Because `<msg>` at `0x20017c` was only
  `4,136` bytes away (`< ±1 MiB`), `lld` automatically replaced `adrp`+`add` with `nop` + single
  PC-relative `adr x1, 0x20017c`!

## Q&A (Confusions Cleared Up)

- **Q: How does `cmp x0, x1; b.eq lbl` actually work inside the CPU?**
  **A:** It's a **two-step handshake** through 4 hidden 1-bit flags called **`NZCV`** (in `PSTATE`):
  1. **`cmp x0, x1`** is literally an alias for **`subs xzr, x0, x1`** — it computes `x0 - x1`,
     throws the numeric result away into `xzr`, and updates the 4 flags:
     - **`N`** (*Negative*): top bit of result is `1` (result `< 0`)
     - **`Z`** (*Zero*): result was **`0`** (meaning `x0 == x1`!)
     - **`C`** (*Carry* / not-borrow) & **`V`** (*oVerflow*, signed)
  2. **`b.eq lbl`** checks **`Z == 1`**. If true, jump to `lbl` (`PC = lbl`); if false, fall through
     to the next instruction (`PC + 4`)!
  - Same exact idea as x86-64 `cmp rdi, rsi; je lbl` (`ZF` flag)!
  - Other common suffixes: `b.ne` (`!=`), **signed:** `b.lt`/`b.le`/`b.gt`/`b.ge`, **unsigned:**
    `b.lo`/`b.ls`/`b.hi`/`b.hs`! *(Unlike x86 `sub`, ARM64 `sub` leaves flags alone — only `subs`
    or `cmp` updates `NZCV`!)*

## Key Takeaways (Updated as Phase 1.5 Progresses)
- **ARM64 basics:** Fixed 4-byte insns, `x0`–`x30` + `xzr`, strict load/store, `sp` 16-byte aligned.
- **`stp`/`ldp`:** Pairwise push/pop (`[sp, #-16]!` updates BEFORE; `[sp], #16` updates AFTER!).
- **Link register `x30`:** `bl` saves `PC+4` in `x30` (NOT on stack) -> non-leaf functions MUST save
  `(x29, x30)` and pop in LIFO order! Leaf functions (`sum10`) need zero stack.
- **8-bit exit wrap:** `fact(10) = 3,628,800 = 0x375F00` -> `echo $?` showed **`0`**!
- **Linker & optimizer wins:** `lld` relaxed `adrp`+`add` -> `nop`+`adr` (`< 1 MiB`); `-O2`
  inlined `svc #0` from `3` -> `17` occurrences and kept locals in `x19..x26`!
- **Kernel entry (`VBAR_EL1`):** `.align 11` (`2,048` B, `16 x 128` B = `32` insns/slot); `mrs`/
  `msr` touch CPU knobs (`EL1`-only -> `SIGILL` in `EL0`!); `isb` flushes pipeline; `eret` restores
  `PC = ELR_EL1` AND `PSTATE = SPSR_EL1` (`EL1 -> EL0`!).
