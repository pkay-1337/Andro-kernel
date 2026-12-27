# Phase 1B — Embedded C & Bitwise Gauntlet (BOARD)

> **Status:** In Progress · **Current Lab:** Lab 1B.1 (Qualifiers & Linkage Under `llvm-nm` & `-O2`) ·
> **Updated:** 2026-12-27
> **Flashcard Companion:** `anki/c_tricky_cards.tsv` (`197` cards!)

---

## Phase 1B Roadmap (4 Labs + `1B.B` Zoom-Out = 9 Checkboxes)

| Step | What You'll Build / Prove |
|---|---|
| **1B.B** | Zoom out: translation units, `nm` symbol visibility, strict aliasing, signed-overflow UB, `restrict` |
| **Lab 1B.1** | `const` + `static`/`extern` across 2 `.o` files under `llvm-nm` + `-O2` `volatile` poll-loop disassembly |
| **Lab 1B.2** | `int (*p)[4]` vs `int *p[4]` + Linux `file_operations`-style function-pointer dispatch table |
| **Lab 1B.3** | Reusable `bitops.h` (`BIT`, `FIELD_GET/SET`, `ALIGN_UP/DOWN`, `~(4096u-1u)` bug, `bswap32/64`) |
| **Lab 1B.4** | Zero-`libc` whiteboard trio (overlapping `memmove`, endianness, ptr `strlen`/`strcmp`) + `container_of` |

---

## Big Picture — Why C Qualifiers & Linkage Matter in Real Kernels

A big C program like the Linux kernel has **tens of thousands of `.c` files**. The compiler compiles
each `.c` file (**translation unit**) completely alone into an `.o` object file — it has *no idea*
what lives in other `.c` files until the linker (`lld`/`ld`) stitches all `.o` files together!

So C gives you keywords to control **three completely separate questions**:
1. **Visibility (Linkage):** Can *other* `.c` files see this function or variable?
   - Default (global) -> **YES** (`llvm-nm` shows **UPPERCASE**: `T` in `.text`, `D` in `.data`,
     `B` in `.bss`).
   - **`static` at file scope** -> **NO**! Private to this `.c` file only (`llvm-nm` shows
     **lowercase**: `t`, `d`, `b`). Two drivers can both define `static int init(void)` without
     colliding!
   - **`extern`** -> *"Trust me, compiler — this variable/function lives in **another** `.o` file!
     Leave a blank slot (`U` = undefined) and let the linker plug in the real address later!"*
2. **Lifetime (Storage Duration):** Does this variable vanish when the function returns (stack), or
   survive for the whole program (`.data`/`.bss`)?
   - Normal local variable -> lives on the **stack**, dies on `return`.
   - **`static` inside a function** -> scope stays inside the function, **but it lives in `.data`
     or `.bss` forever**! Next call remembers the old value!
3. **Optimization & Read-Only Rules:**
   - **`const`** -> compile-time lock (plus `.rodata` MMU lock for global/static `const`!).
   - **`volatile`** -> tells the compiler: *"This memory can change **behind your back** (like a
     hardware MMIO register!). Do NOT cache it in a CPU register or delete repeated reads/writes —
     emit a real `ldr`/`str` every single time!"*
   - **Critical truth:** `volatile` is **NOT** atomic and **NOT** a CPU memory barrier! It only
     restrains the *compiler*, never the ARM64 CPU cores reordering reads/writes (we'll break
     that live on Kryo 470 in Phase 6!).

---

## Current Experiment — Lab 1B.1 (Qualifiers & Linkage Proof!) `[SAFE-RAM]`

### Part A — `const` Pointer Trio *(Already explored in Phase 1 `BOARD.md`!)*
You already have `const.c` from Phase 1 — verify all 3 combinations (`const int *p`, `int *const p`,
`const int *const p`) with `clang -fsyntax-only -Wall -Wextra`. Double-check one extra line:
```c
int a = 1;
const int *p = &a;
a = 9;   /* Does THIS compile? (Spoiler: YES — a itself is writable stack RAM!) */
```

### Part B — Two-File `static` vs `extern` Under `llvm-nm` (`link_a.c` + `link_b.c`)
Save both files inside `school/phase-01b-embedded-c-gauntlet/`:

**`link_a.c`:**
```c
int shared_var = 42;                 /* global -> UPPERCASE 'D' */
static int private_var = 99;         /* file-private -> lowercase 'd' */

static int private_helper(int x) {   /* file-private -> lowercase 't' */
    return x + private_var;
}

int counter_fn(void) {
    static int hits = 0;             /* lives in .bss, NOT on stack! */
    int stack_local = 123;           /* lives on stack, reborn every call */
    hits++;
    (void)stack_local;
    return private_helper(hits);
}
```

**`link_b.c`:**
```c
extern int shared_var;               /* 'U' until linked with link_a.o! */
extern int counter_fn(void);
/* Try uncommenting later (link error!): extern int private_var; */

int use_both(void) {
    return shared_var + counter_fn();
}
```

Compile to object files (no linking yet!) and inspect symbols with `llvm-nm`:
```bash
cd /home/pk/sweet-flash/school/phase-01b-embedded-c-gauntlet
clang -target aarch64-linux-elf -c -O2 -Wall -Wextra link_a.c -o link_a.o
clang -target aarch64-linux-elf -c -O2 -Wall -Wextra link_b.c -o link_b.o
llvm-nm link_a.o link_b.o
```

### Part C — Watching `-O2` Break a Non-`volatile` Poll Loop (`volatile_test.c`)
Real drivers wait for hardware bits like: *"keep reading USB status register `0x0a60c100` until bit
`0` turns `1`."* Save **`volatile_test.c`**:

```c
void wait_plain(int *flag) {
    while (*flag == 0) { }
}

void wait_volatile(volatile int *flag) {
    while (*flag == 0) { }
}
```

Compile at **`-O2`** and disassemble both functions side by side:
```bash
clang -target aarch64-linux-elf -c -O2 -Wall -Wextra volatile_test.c -o volatile_test.o
llvm-objdump -d volatile_test.o
```

- **Prediction Box `[PENDING]`:**
  1. In `llvm-nm link_a.o`, what **single letter** (`D`/`d`/`T`/`t`/`b`/`U`) will appear next to
     `shared_var`, `private_var`, `private_helper`, and `counter_fn.hits`?
  2. In `llvm-objdump -d volatile_test.o`, how will `wait_plain` differ from `wait_volatile` at
     `-O2`? *(Which instruction stays INSIDE the loop in `wait_volatile`, and where does it go in
     `wait_plain`?)*

---

## Live Discoveries & Gotchas
*(Will fill in as we run Lab 1B.1–1B.4!)*

## Q&A (Confusions Cleared Up)
*(Will grow as questions come up!)*

## Key Takeaways (Updated as Phase 1B Progresses)
*(Will distill each lab's proof right here!)*
