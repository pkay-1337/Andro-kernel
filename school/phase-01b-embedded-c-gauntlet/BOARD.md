# Phase 1B — Embedded C & Bitwise Gauntlet (BOARD)

> **Status:** DONE (`9/9`)! · **Next Chapter:** Phase 1.5 (`school/phase-01.5-arm64-asm/`) ·
> **Updated:** 2026-12-28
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

## Lab 1B.1 — Qualifiers & Linkage Proof! `[DONE!]`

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
int shared_var = 42;   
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

- **Prediction Box `[NAILED IT!]`:**
  1. In `llvm-nm link_a.o`, what **single letter** (`D`/`d`/`T`/`t`/`b`/`U`) will appear next to
     `shared_var`, `private_var`, `private_helper`, and `counter_fn.hits`?
     *(Verified: `D`, `d` (`-O0`), `t` (`-O0`), `b`!)*
  2. In `llvm-objdump -d volatile_test.o`, how will `wait_plain` differ from `wait_volatile` at
     `-O2`? *(Which instruction stays INSIDE the loop in `wait_volatile`, and where does it go in
     `wait_plain`?)*
     > *will O2 completly remove wait plain?? maybeee / wait_volatile will be explicit*
     > **DEAD-ON!!** `wait_plain` collapsed straight to **`ret`** (didn't even load `*flag` ONCE!)
     > — because C11's forward-progress rule (`mustprogress`) treats a side-effect-free infinite
     > loop as UB! Only the function symbol + `ret` stayed so callers can still jump to it!
     > Meanwhile `wait_volatile` kept the exact 3-instruction ARM64 poll loop!

**Verified `volatile_test.o` Disassembly (`-O2`):**
```asm
wait_plain:
  0: d65f03c0   ret                         ; entire loop deleted (C11 mustprogress rule!)

wait_volatile:
  4: b9400008   ldr w8, [x0]                ; x86: mov eax, [rdi]  (read *flag!)
  8: 34ffffe8   cbz w8, 0x4 <wait_volatile> ; x86: test eax, eax; jz 0x4 (loop if 0!)
  c: d65f03c0   ret                         ; return once *flag != 0!
```

---

## Lab 1B.2 — Tricky Declarations & Function Pointers! `[DONE!]`

**Big Idea:** Two C patterns you will see **everywhere** in the Linux kernel (`Phase 11` drivers!):
1. **`int (*p)[4]` vs `int *p[4]`** — `()` and `[]` bind **tighter** than `*`!
   - `int *p[4]`: `p` binds to `[4]` first -> **array of 4 `int *` pointers** (`sizeof(p) = 32` B).
   - `int (*p)[4]`: `()` forces `*` first -> **pointer to a 4-`int` array** (`sizeof(p) = 8` B,
     and `p + 1` jumps **`16` B** = `4 * sizeof(int)`!).
2. **Function-pointer dispatch tables (`struct sweet_ops`):**
   When you call `read(fd, buf, n)` on a Linux driver (like `/dev/sweetring` in Phase 11!), the
   kernel calls **`f->f_op->read(...)`** — literally a struct full of function pointers!

**Save to `school/phase-01b-embedded-c-gauntlet/decls_ops.c` (run on Arch laptop!):**
```c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* 1. Driver-style vtable (exact pattern of Linux struct file_operations!) */
struct sweet_ops {
    const char *name;
    long (*read)(char *buf, size_t n);
    long (*write)(const char *buf, size_t n);
};

static char dev_mem[64];
static size_t dev_len = 0;

static long null_read(char *buf, size_t n) { (void)buf; (void)n; return 0; }
static long null_write(const char *buf, size_t n) { (void)buf; return (long)n; }

static long echo_read(char *buf, size_t n) {
    size_t k = (n < dev_len) ? n : dev_len;
    memcpy(buf, dev_mem, k);
    return (long)k;
}
static long echo_write(const char *buf, size_t n) {
    size_t k = (n < sizeof(dev_mem)) ? n : sizeof(dev_mem);
    memcpy(dev_mem, buf, k);
    dev_len = k;
    return (long)k;
}

static const struct sweet_ops null_ops = { "null", null_read, null_write };
static const struct sweet_ops echo_ops = { "echo", echo_read, echo_write };

int main(void) {
    int grid[2][4] = { {1,2,3,4}, {5,6,7,8} };
    int (*ptr_to_arr)[4] = grid;       /* pointer to array of 4 ints */
    int *arr_of_ptrs[4] = { &grid[0][0], &grid[0][1], &grid[0][2], &grid[0][3] };

    printf("ptr_to_arr:  sizeof=%zu  sizeof(*p)=%zu  stride=%td bytes\n",
           sizeof(ptr_to_arr), sizeof(*ptr_to_arr),
           (char *)(ptr_to_arr + 1) - (char *)ptr_to_arr);
    printf("arr_of_ptrs: sizeof=%zu  sizeof(*p)=%zu  stride=%td bytes\n",
           sizeof(arr_of_ptrs), sizeof(*arr_of_ptrs),
           (char *)(arr_of_ptrs + 1) - (char *)arr_of_ptrs);

    /* Swap "drivers" at runtime using the exact same caller code! */
    const struct sweet_ops *drv[2] = { &null_ops, &echo_ops };
    for (int i = 0; i < 2; i++) {
        char out[64] = {0};
        long w = drv[i]->write("hello driver!", 13);
        long r = drv[i]->read(out, sizeof(out) - 1);
        printf("drv=%-4s  wrote=%ld  read=%ld  data=\"%s\"\n", drv[i]->name, w, r, out);
    }
    return 0;
}
```

Compile & run on Arch:
```bash
clang -O2 -Wall -Wextra decls_ops.c -o decls_ops && ./decls_ops
```

- **Prediction Box `[VERIFIED!]`:**
  1. What are the 3 printed numbers (`sizeof`, `sizeof(*p)`, `stride`) for `ptr_to_arr` vs
     `arr_of_ptrs`?
     > *`8, 16, 16` / `4, 8, 4`*
     > **`ptr_to_arr` NAILED IT (`8, 16, 16`)!** For `arr_of_ptrs` (`int *p[4]`), actual is
     > **`32, 8, 8`** — because it's **4 separate 8-byte pointers** (`4 x 8 = 32` B total!), and
     > each element (`*p`) is an `8`-byte `int *` (not a `4`-byte `int`), so `p + 1` steps **`8` B**!
  2. Bonus right-to-left reading drill: in plain English, what is
     `void (*signal(int sig, void (*handler)(int)))(int);`?
     > *"signal is a function which takes an integer and handler (which is a pointer to a funtion
     > which take an integer and returns void.) which returns a pointer to a function which takes an
     > integer and returns void."*
     > **NAILED IT WORD-FOR-WORD!!** You just cracked the most notorious C declaration in history!

**Verified Output (`decls_ops`, zero warnings!):**
```text
ptr_to_arr:  sizeof=8  sizeof(*p)=16  stride=16 bytes
arr_of_ptrs: sizeof=32  sizeof(*p)=8  stride=8 bytes
drv=null  wrote=13  read=0  data=""
drv=echo  wrote=13  read=13  data="hello driver!"
```

---

## Lab 1B.3 — Reusable `bitops.h` Toolkit! `[DONE!]`

**Big Idea:** From Phase 2 through Phase 11, almost everything talks in **raw bits**:
- Phase 2: big-endian DTB magic `0xd00dfeed` -> **`bswap32()`**!
- Phase 5: 39-bit virtual addresses & `/proc/self/pagemap` flags -> **`FIELD_GET()` + `ALIGN_DOWN()`**!
- Phase 11: Snapdragon MMIO control registers -> **`SET_BIT()` / `CLR_BIT()` / `FIELD_SET()`**!

### Why Bit Manipulation Even Exists (The Real Problem First!)

In normal app C, if you want 4 settings, you just write 4 variables (`bool enabled`, `bool irq_en`,
`uint8_t packet_size`, `bool busy`). You have gigabytes of RAM — who cares if that uses 12 bytes?

**Hardware chips, the Linux kernel, and network packets do NOT work like that.**
Inside your Snapdragon 732G, a USB controller (`a600000.dwc3` at `0x0a60c100`) is physical wires
wired directly into **one 32-bit register** — where each bit is a different switch or indicator:

```text
  USB Control Register at 0x0a60c100 (ONE 32-bit number — NOT 4 separate variables!):
  [ 31..16: unused ] [ 15..8: packet_size ] [ 3: busy ] [ 2: irq_en ] [ 1: reset ] [ 0: enable ]
                         (8-bit dial)        (status)     (switch)      (pulse)      (switch)
```

You **cannot** write `irq_en = 1` — the CPU can only read/write the **entire 32-bit word**!
If you wrote `*reg = 4;` (`0b0100`) to flip `irq_en` on, you'd **accidentally turn `enable` (bit 0)
OFF and break USB!** Every helper in `bitops.h` exists to safely read/flip/change *just your bits*
without disturbing neighboring switches — the exact same trick Linux uses for:
- **MMIO hardware registers** (USB, timers, GPIOs, LEDs — Phase 11!)
- **64-bit page-table & `/proc/self/pagemap` entries** (physical frame + permission flags — Phase 5!)
- **Syscall flags** (`O_RDONLY | O_DIRECTORY`, remember `1 << 14` in `minilib.h`!)
- **Network / USB / DTB headers** (packed bytes, often big-endian -> `bswap32` — Phase 2 & 4!)

### Teaching Walkthrough — Every Bit Trick in Plain Binary!

1. **`BIT(k) = (1ULL << k)` — Why `ULL` Matters!**
   - `1ULL << 3` slides a single `1` left 3 slots: `0000 0001` -> `0000 1000` (bit `3`, value `8`).
   - Why **`ULL`** (64-bit unsigned) instead of plain `1` (32-bit *signed* `int`)?
     - `1 << 31` overflows signed 32-bit `int` (**Undefined Behavior!**), and `1 << 32` breaks!
     - `1ULL` works safely for every bit `0..63`!

2. **The 4 Single-Bit Moves** (imagine `x = 0b0101_0000`, target bit `k = 2`):
   - **SET (`x |= BIT(2)`):** OR with `0b0000_0100` -> forces bit `2` to `1`, leaves others alone!
   - **CLEAR (`x &= ~BIT(2)`):** `~` flips every bit -> `0b1111_1011`. AND forces bit `2` to `0`, keeps
     every other bit unchanged!
   - **TOGGLE (`x ^= BIT(2)`):** XOR flips only where the mask has `1` (`0->1`, `1->0`)!
   - **TEST (`(x >> 2) & 1ULL`):** slide bit `2` down to bit `0`, mask off everything else -> `0`/`1`!

3. **Multi-Bit Fields (`GEN_MASK`, `FIELD_GET`, `FIELD_SET`) — Full Bit-by-Bit Trace!**
   Imagine a 16-bit hardware register where bits **`11..8`** hold a 4-bit `speed_mode` dial (so
   `shift = 8`, `width = 4`), while bits `15..12` and `7..0` belong to completely different switches:
   ```text
     reg = 0b 1011  0110  1101  0010   (0xB6D2)
              ^^^^  ^^^^  ^^^^  ^^^^
            15..12 11..8  7..4  3..0
                    ^^^^
                    speed_mode = 0b0110 (6) — we want to READ it, then SET it to 0b1001 (9)!
   ```

   - **Building the ruler — `GEN_MASK(width) = (1ULL << width) - 1ULL`:**
     - Why does subtracting `1` give `width` straight `1`-bits? Watch `width = 4`:
       ```text
         1ULL << 4     = 0b 0001_0000  (16 — one '1' sitting at bit 4)
         minus 1       = 0b 0000_1111  (15 — borrows down into FOUR straight '1's!)
       ```
     - *(Tiny edge case: for `width = 64`, `1ULL << 64` overflows 64 bits (UB) — real Linux uses
       `GENMASK(h, l)` tricks to avoid shifting by `64`!)*

   - **Reading `speed_mode` — `FIELD_GET(reg, 8, 4)`:**
     ```text
       reg            = 0b 1011  0110  1101  0010
       reg >> 8       = 0b 0000  0000  1011  0110   (step 1: slide target down to bit 0!)
                                       ^^^^         <-- junk neighbor still sits above it!
       & GEN_MASK(4)  = 0b 0000  0000  0000  1111   (step 2: keep ONLY the bottom 4 bits!)
       ------------------------------------------
       result         = 0b 0000  0000  0000  0110   (= 6! Neighbors completely wiped!)
     ```

   - **Writing `speed_mode = 0b1001` (9) — `FIELD_SET(reg, 8, 4, 0b1001)` (3 steps!):**
     ```text
       Step 1 — Punch a clean 0000 hole (so old 1s don't stay stuck!):
         GEN_MASK(4)          = 0b 0000  0000  0000  1111
         GEN_MASK(4) << 8     = 0b 0000  1111  0000  0000  (1s over bits 11..8 — upside down!)
         ~(GEN_MASK(4) << 8)  = 0b 1111  0000  1111  1111  (flip! 0s wipe 11..8, 1s keep rest!)
         reg & ~(GEN_MASK<<8) = 0b 1011  0000  1101  0010  (hole punched! Neighbors SAFE!)

         *What if you skipped Step 1 and only did OR?*
          0b0110 | 0b1001 = 0b1111 (15) instead of 0b1001 (9) — WRONG! Old 1s stay stuck!

       Step 2 — Clamp newval to 4 bits (stops overflow into neighbor bit 12!):
         Suppose a bug passed newval = 0b 1_1001 (25 — too wide for a 4-bit field!):
         0b 1_1001 & 0b 0_1111  =  0b 1001   (extra 5th bit dropped! Bit 12 stays safe!)

       Step 3 — Shift clamped value up and OR into the clean hole:
         holed_reg          = 0b 1011  0000  1101  0010
         | (0b1001 << 8)    = 0b 0000  1001  0000  0000
         ----------------------------------------------
         new reg            = 0b 1011  1001  1101  0010   (0xB9D2!)
                                 ^^^^  ^^^^  ^^^^^^^^^^
                                 SAFE   =9      SAFE!
     ```

4. **`IS_POW2(x)` = `(x != 0) && ((x & (x - 1)) == 0)` — Stacked Binary Proof:**
   ```text
     Power of 2 (x = 8):          Not power of 2 (x = 6):      Zero trap (x = 0):
       x       = 0b 1000            x       = 0b 0110            x       = 0b 0000
       x - 1   = 0b 0111            x - 1   = 0b 0101            x - 1   = 0b 1111... (wrap!)
       -----------------            -----------------            -----------------
       x&(x-1) = 0b 0000  (YES!)    x&(x-1) = 0b 0100  (NO!)     x&(x-1) = 0b 0000 (FALSE!)
   ```
   - Subtracting `1` borrows across every trailing `0` and flips the **lowest `1`-bit** to `0`.
   - So `x & (x - 1)` literally **deletes the lowest `1`-bit**! Only a power of 2 had **one** `1`-bit
     to begin with, leaving `0`! The `(x != 0)` guard stops `0` from sneaking past!

5. **`ALIGN_DOWN` / `ALIGN_UP` & the Nasty `~(4096u - 1u)` Trap — Stacked Trace:**
   Every memory page is `4096` (`0x1000`) bytes, so page starts always end in **three hex zeros**
   (`12` zero bits!):
   ```text
     4096        = 0x 0000_0000_0000_1000   (bit 12 = 1)
     4096 - 1    = 0x 0000_0000_0000_0FFF   (bottom 12 bits = ALL 1s!)
     ~4095ULL    = 0x FFFF_FFFF_FFFF_F000   (bottom 12 bits = ALL 0s, top 52 bits = ALL 1s!)

     ALIGN_DOWN(0x1234_5678_9ABC, 4096):
       addr      = 0x 0000_1234_5678_9ABC
       & mask    = 0x FFFF_FFFF_FFFF_F000
       ----------------------------------
       result    = 0x 0000_1234_5678_9000   (snapped DOWN to page start!)

     ALIGN_UP(x, 4096) = (x + 4095) & ~4095ULL:
       Already aligned (x = 0x1000):  0x1000 + 0x0FFF = 0x1FFF -> & ~0xFFF = 0x1000 (stays put!)
       1 byte over     (x = 0x1001):  0x1001 + 0x0FFF = 0x2000 -> & ~0xFFF = 0x2000 (jumps up!)

     THE KILLER 32-BIT BUG — why `~(4096u - 1u)` silently destroys 64-bit pointers:
       4096u - 1u         = 0x 0000_0FFF              (32-bit unsigned int!)
       ~(4096u - 1u)      = 0x FFFF_F000              (still 32-bit unsigned!)
       cast to uint64_t   = 0x 0000_0000_FFFF_F000    (ZERO-extended! Top 32 bits = 0!)
       addr               = 0x 0000_1234_5678_9ABC
       -------------------------------------------
       addr & bad_mask    = 0x 0000_0000_5678_9000    <-- 0x1234 WIPED OUT silently!
   ```
   *(Always write `ULL` or `~((uint64_t)(a) - 1ULL)` so `~` flips all **64** bits!)*

6. **`bswap32` / `bswap64` — Lane-by-Lane Trace on `0xDEADBEEF`:**
   ```text
     Input v              = 0x DE  AD  BE  EF
     (v & 0x000000FF) <<24= 0x EF  00  00  00   (byte 0 moves to slot 3)
     (v & 0x0000FF00) << 8= 0x 00  BE  00  00   (byte 1 moves to slot 2)
     (v & 0x00FF0000) >> 8= 0x 00  00  AD  00   (byte 2 moves to slot 1)
     (v & 0xFF000000) >>24= 0x 00  00  00  DE   (byte 3 moves to slot 0)
     ----------------------------------------
     OR all 4 lanes       = 0x EF  BE  AD  DE   (= 0xEFBEADDE!)
   ```
   *(Phase 2 preview: Qualcomm `.dtb` headers store magic `0xd00dfeed` **big-endian** on disk, so
   this exact flip turns it into readable host order! On real CPUs, `__builtin_bswap32` compiles to
   a **single** `rev` (ARM64) or `bswap` (x86-64) instruction!)*

7. **Why C bitfield structs (`uint32_t low : 4;`) are banned for MMIO/wire protocols:**
   ```text
     struct demo_bf { uint32_t low:4; uint32_t mid:8; uint32_t rest:20; };

     Compiler / Little-endian A:  [ rest (31..12) | mid (11..4) | low (3..0) ]  <- LSB-first
     Compiler / Big-endian    B:  [ low (31..28)  | mid (27..20)| rest (19..0)] <- MSB-first!
   ```
   - The C standard leaves **bit ordering**, **byte-boundary straddling**, and **padding** up to the
     compiler and CPU endianness!
   - Worse, hardware MMIO registers often require **one exact 32-bit `ldr w`/`str w`** bus access —
     a compiler might emit an 8-bit byte write (`strb`) for a bitfield field and fault or corrupt
     the peripheral! Explicit shifts + masks on `volatile uint32_t` give 100% control.

**Save `/home/pk/sweet-flash/school/phase-01b-embedded-c-gauntlet/bitops.h`:**
```c
#ifndef SWEET_BITOPS_H
#define SWEET_BITOPS_H

#include <stdint.h>

/* Always use 1ULL (64-bit unsigned!) so shifting >= 31 bits never hits UB! */
#define BIT(k)              (1ULL << (k))
#define SET_BIT(x, k)       ((x) |= BIT(k))
#define CLR_BIT(x, k)       ((x) &= ~BIT(k))
#define TOG_BIT(x, k)       ((x) ^= BIT(k))
#define TEST_BIT(x, k)      (((x) >> (k)) & 1ULL)

/* Mask of `width` consecutive 1-bits, e.g., width=4 -> 0b1111 = 0xF */
#define GEN_MASK(width)     ((1ULL << (width)) - 1ULL)

/* Read/write a multi-bit field inside a register word (clear first, then OR!) */
#define FIELD_GET(val, shift, width) \
    (((uint64_t)(val) >> (shift)) & GEN_MASK(width))

#define FIELD_SET(val, shift, width, newval) \
    (val = ((val) & ~(GEN_MASK(width) << (shift))) | \
           (((uint64_t)(newval) & GEN_MASK(width)) << (shift)))

/* Power-of-2 check: must exclude 0! (8 = 1000 & 0111 == 0 -> true!) */
#define IS_POW2(x)          ((x) != 0 && (((x) & ((x) - 1)) == 0))

/* Page/alignment rounding (a MUST be a power of 2! Cast to uint64_t first!) */
#define ALIGN_DOWN(x, a)    ((uint64_t)(x) & ~((uint64_t)(a) - 1ULL))
#define ALIGN_UP(x, a)      (((uint64_t)(x) + ((uint64_t)(a) - 1ULL)) & \
                             ~((uint64_t)(a) - 1ULL))

static inline uint32_t bswap32_manual(uint32_t v) {
    return ((v & 0x000000FFU) << 24) |
           ((v & 0x0000FF00U) <<  8) |
           ((v & 0x00FF0000U) >>  8) |
           ((v & 0xFF000000U) >> 24);
}

static inline uint64_t bswap64_manual(uint64_t v) {
    return ((uint64_t)bswap32_manual((uint32_t)(v & 0xFFFFFFFFULL)) << 32) |
           (uint64_t)bswap32_manual((uint32_t)(v >> 32));
}

#endif
```

**Save `/home/pk/sweet-flash/school/phase-01b-embedded-c-gauntlet/bitops_test.c`:**
```c
#include <stdio.h>
#include <stdint.h>
#include "bitops.h"

/* Compare C bitfield struct against explicit shifts/masks (layout is impl-defined!) */
struct demo_bf {
    uint32_t low  : 4;
    uint32_t mid  : 8;
    uint32_t rest : 20;
};

int main(void) {
    uint64_t reg = 0x12345678ULL;
    printf("start   = 0x%08llx\n", (unsigned long long)reg);
    SET_BIT(reg, 0);
    printf("SET(0)  = 0x%08llx\n", (unsigned long long)reg);
    TOG_BIT(reg, 4);
    printf("TOG(4)  = 0x%08llx\n", (unsigned long long)reg);
    CLR_BIT(reg, 3);
    printf("CLR(3)  = 0x%08llx  TEST(4)=%llu\n",
           (unsigned long long)reg, (unsigned long long)TEST_BIT(reg, 4));

    printf("FIELD_GET(0xdeadbeef, 16, 8) = 0x%llx\n",
           (unsigned long long)FIELD_GET(0xdeadbeefULL, 16, 8));
    FIELD_SET(reg, 8, 8, 0xAB);
    printf("FIELD_SET(reg, 8, 8, 0xAB)   = 0x%08llx\n", (unsigned long long)reg);

    printf("IS_POW2: 0=%d  1=%d  6=%d  4096=%d\n",
           IS_POW2(0), IS_POW2(1), IS_POW2(6), IS_POW2(4096));

    /* THE CLASSIC 64-BIT MASK TRUNCATION BUG! */
    uint64_t addr = 0x123456789abcULL;
    uint64_t bad  = addr & ~(4096u - 1u);       /* 32-bit mask wipes top 32 bits! */
    uint64_t good = ALIGN_DOWN(addr, 4096);     /* 64-bit ULL mask preserves them! */
    printf("addr      = 0x%016llx\n", (unsigned long long)addr);
    printf("BAD  mask = 0x%016llx\n", (unsigned long long)bad);
    printf("GOOD mask = 0x%016llx\n", (unsigned long long)good);
    printf("ALIGN_UP  = 0x%016llx\n", (unsigned long long)ALIGN_UP(addr, 4096));

    /* Endianness byte-swap vs Clang builtin */
    uint32_t x32 = 0xdeadbeefU;
    uint64_t x64 = 0x123456789abcdef0ULL;
    printf("bswap32: manual=0x%08x  builtin=0x%08x\n",
           bswap32_manual(x32), __builtin_bswap32(x32));
    printf("bswap64: manual=0x%016llx  builtin=0x%016llx\n",
           (unsigned long long)bswap64_manual(x64),
           (unsigned long long)__builtin_bswap64(x64));

    /* C bitfield check (unsafe across compilers / big-endian CPUs!) */
    struct demo_bf bf = { .low = 0xA, .mid = 0x55, .rest = 0x12345 };
    uint32_t raw;
    __builtin_memcpy(&raw, &bf, sizeof(raw));
    printf("bitfield sizeof=%zu  raw=0x%08x  (compare to shifts!)\n", sizeof(bf), raw);
    return 0;
}
```

Compile & run on Arch:
```bash
clang -O2 -Wall -Wextra bitops_test.c -o bitops_test && ./bitops_test
```

- **Prediction Box `[VERIFIED!]`:**
  1. `FIELD_GET(0xdeadbeefULL, 16, 8)` -> **`0xad`**! (`deadbeef` = `de | ad | be | ef`, bits `23..16`)
  2. `BAD mask` (`addr & ~(4096u - 1u)`) -> **`0x0000000056789000`** (`0x1234` silently wiped!) vs
     `GOOD mask` = **`0x0000123456789000`**!
  3. `bf.low = 0xA` -> ended up in the **lowest** hex digit (`0x1234555a`: `12345 | 55 | a`) — ONLY
     because Clang on little-endian x86-64/ARM64 chose LSB-first!

**Verified Output (`bitops_test`, zero warnings!):**
```text
start   = 0x12345678
SET(0)  = 0x12345679
TOG(4)  = 0x12345669
CLR(3)  = 0x12345661  TEST(4)=0
FIELD_GET(0xdeadbeef, 16, 8) = 0xad
FIELD_SET(reg, 8, 8, 0xAB)   = 0x1234ab61
IS_POW2: 0=0  1=1  6=0  4096=1
addr      = 0x0000123456789abc
BAD  mask = 0x0000000056789000
GOOD mask = 0x0000123456789000
ALIGN_UP  = 0x000012345678a000
bswap32: manual=0xefbeadde  builtin=0xefbeadde
bswap64: manual=0xf0debc9a78563412  builtin=0xf0debc9a78563412
bitfield sizeof=4  raw=0x1234555a  (compare to shifts!)
```

**Why `raw = 0x1234555a` Looks Cool (and Why It's Banned for Hardware/Wire Data):**
- `struct demo_bf { uint32_t low:4; uint32_t mid:8; uint32_t rest:20; };` asks C to pack 3 fields
  into `4 + 8 + 20 = 32` bits (`sizeof = 4` B).
- `__builtin_memcpy(&raw, &bf, 4)` copies the 4 raw bytes into `uint32_t raw` safely (avoids
  strict-aliasing UB of `*(uint32_t *)&bf`!).
- Reading `0x1234555a` one hex digit (4 bits) at a time: **`12345`** (`rest`) | **`55`** (`mid`) |
  **`a`** (`low`)!
- **Trap:** C doesn't *promise* LSB-first! Another compiler or big-endian CPU can pack `low` at the
  *top* (`0xA5512345`), OR emit an 8-bit `strb` write on a 32-bit-only MMIO register! Always use
  explicit shifts & masks (`bitops.h`) for registers and network packets!

---

## Lab 1B.4 — Whiteboard Trio + `container_of`! `[DONE!]`

### (a) Real-World Problem & Context FIRST (Why Every Kernel Engineer Knows These 4!)
1. **Overlapping `memmove`:** Suppose you delete `"H"` from `"HELLO"` inside a text buffer, or shift
   packets inside a kernel ring buffer — `dst` and `src` point into the **exact same array** and
   overlap! `memcpy` is officially **UB** on overlap; `memmove` handles it safely!
2. **Runtime endianness check:** Portable drivers & file parsers ask *"is the CPU I'm running on
   little-endian or big-endian?"* in 2 lines with zero headers (`#ifdef` isn't always needed!).
3. **Pointer-only `p_strlen` / `p_strcmp`:** Tested in almost every embedded/C interview — *and*
   hides the classic **signed-`char` bug** when comparing bytes `0x7f` vs `0x80` on x86-64!
4. **`container_of(ptr, type, member)` (Linux kernel legend!):** Linux's doubly-linked lists
   (`struct list_head`) do NOT store `void *data` pointers! Instead, the kernel embeds a tiny
   `struct list_node` *inside* `struct task_struct`, `struct file`, `struct device`, etc. Given
   only a pointer to `.node`, `container_of` **subtracts the member's byte offset** to jump straight
   back to the start of the outer `struct task`!

### (b) Step-by-Step RAM / Byte Walkthrough
1. **Why naive forward copy breaks when `dst > src`:**
   ```text
     Buffer:  [ A | B | C | D | E | F | _ | _ ]   src = &buf[0], dst = &buf[2], n = 4
     Goal:    copy "ABCD" to buf[2..5] -> expect [ A | B | A | B | C | D | _ | _ ]

     FORWARD bug (i = 0..3):
       i=0: buf[2] = buf[0] ('A')  -> [ A | B | A | D | E | F ]
       i=1: buf[3] = buf[1] ('B')  -> [ A | B | A | B | E | F ]
       i=2: buf[4] = buf[2] ('A'!) -> [ A | B | A | B | A | F ]  <-- overwrote 'C' before reading!
       i=3: buf[5] = buf[3] ('B'!) -> [ A | B | A | B | A | B ]  <-- SMEARED "ABAB"!

     BACKWARD fix (i = n-1 down to 0, when dst > src):
       i=3: buf[5] = buf[3] ('D')  -> safe!
       i=2: buf[4] = buf[2] ('C')  -> safe!
       i=1: buf[3] = buf[1] ('B')  -> safe!
       i=0: buf[2] = buf[0] ('A')  -> [ A | B | A | B | C | D ]  <-- EXACT!
   ```
2. **Endianness detector (`uint32_t x = 1; *(uint8_t *)&x`):**
   - `1` as a 32-bit integer is `0x00000001`:
     - Little-endian RAM: `[ 01 | 00 | 00 | 00 ]` -> first byte `*(uint8_t *)&x` is **`1`**!
     - Big-endian RAM:    `[ 00 | 00 | 00 | 01 ]` -> first byte `*(uint8_t *)&x` is **`0`**!
3. **`p_strcmp` unsigned-byte trap:**
   - On x86-64, plain `char` is **signed**: `0x7f` = `+127`, `0x80` = **`-128`**! So `0x80` looks
     *smaller* than `0x7f` unless you cast to **`const unsigned char *`** (matches POSIX `strcmp`!).
4. **`container_of` = Lab 1.5's `OFFSETOF` flipped upside down!**
   ```text
     struct task @ 0x1000:
       0x1000: int pid;             (4 bytes + 4 B pad!)
       0x1008: struct list_node n;  <-- ptr = 0x1008!  offsetof(struct task, n) = 8!
       0x1018: char name[16];

     (char *)ptr - offsetof(struct task, n) = 0x1008 - 8 = 0x1000  (= &task!)
   ```
   *(Cast `ptr` to `char *` first so subtraction counts in **1-byte steps**, NOT `sizeof(node)`!)*

### (c) Prediction Box `[3/3 PERFECT SWEEP!!]`
1. On `"ABCDEFGH"`, if we run the **broken forward copy** with `src = buf`, `dst = buf + 2`,
   `n = 4`, what exact string will be in `buf` afterward?
   > *"ABABABGH"* — **EXACT!**
2. On your Arch laptop (`x86-64`), what will `p_strcmp("\x7f", "\x80")` return **with** `unsigned
   char` cast vs **without** it (signed `char`)?
   > *negative with cast and positive without it* — **EXACT!** (`-1` vs `+255`!)
3. If `struct task` starts at `0x1000` and `node` sits at `offset = 8`, why would `(node - 8)`
   (forgetting the `(char *)` cast!) give the **wrong** address?
   > *node-8 will subtract sizeof(node)*8* — **EXACT!** (`16 * 8 = 128` B instead of `8` B!)

**Verified Output (`whiteboard`, zero warnings!):**
```text
naive_fwd_copy = "ABABABGH"
safe_memmove   = "ABABCDGH"
endianness     = little-endian
p_strlen("sweet")      = 5
p_strcmp(0x7f, 0x80)   = -1 (negative means 0x7f < 0x80!)
&t=0x7ffc928928f0  nptr=0x7ffc928928f8  off=8  recovered=0x7ffc928928f0  pid=42  name=sweetos
```

### (d) Code & Run — `whiteboard.c` (Arch laptop!)
```c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MY_OFFSETOF(T, member)   ((size_t)&(((T *)0)->member))
#define CONTAINER_OF(ptr, T, m)  ((T *)((char *)(ptr) - MY_OFFSETOF(T, m)))

static void *naive_fwd_copy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

static void *safe_memmove(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d < s) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else if (d > s) {
        for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

static size_t p_strlen(const char *s) {
    const char *p = s;
    while (*p) p++;
    return (size_t)(p - s);
}

static int p_strcmp(const char *a, const char *b) {
    const unsigned char *p = (const unsigned char *)a;
    const unsigned char *q = (const unsigned char *)b;
    while (*p && *p == *q) { p++; q++; }
    return (int)*p - (int)*q;
}

struct list_node { struct list_node *next, *prev; };
struct task {
    int pid;
    struct list_node node;
    char name[16];
};

int main(void) {
    char b1[] = "ABCDEFGH", b2[] = "ABCDEFGH";
    naive_fwd_copy(b1 + 2, b1, 4);
    safe_memmove(b2 + 2, b2, 4);
    printf("naive_fwd_copy = \"%s\"\n", b1);
    printf("safe_memmove   = \"%s\"\n", b2);

    uint32_t e = 1;
    printf("endianness     = %s\n", (*(uint8_t *)&e == 1) ? "little-endian" : "big-endian");

    printf("p_strlen(\"sweet\")      = %zu\n", p_strlen("sweet"));
    printf("p_strcmp(0x7f, 0x80)   = %d (negative means 0x7f < 0x80!)\n",
           p_strcmp("\x7f", "\x80"));

    struct task t = { .pid = 42, .name = "sweetos" };
    struct list_node *nptr = &t.node;
    struct task *recovered = CONTAINER_OF(nptr, struct task, node);
    printf("&t=%p  nptr=%p  off=%zu  recovered=%p  pid=%d  name=%s\n",
           (void *)&t, (void *)nptr, MY_OFFSETOF(struct task, node),
           (void *)recovered, recovered->pid, recovered->name);
    return 0;
}
```
Compile & run:
```bash
clang -O2 -Wall -Wextra whiteboard.c -o whiteboard && ./whiteboard
```

---

## Live Discoveries & Gotchas
- **Lab 1B.1 Part B (`-O2` ate `private_var` and `private_helper`!):**
  - `link_a.o` (`-O2`): `T counter_fn`, **`b counter_fn.hits`** (`.bss`, NOT stack!), `D shared_var`.
  - `link_b.o`: `U counter_fn`, `U shared_var` (linker placeholders!), `T use_both`.
  - Why did `private_var` & `private_helper` vanish at `-O2`? Because **`static` guarantees NO other
    `.c` file can touch them!** So Clang inlined `private_helper`, constant-folded `private_var = 99`
    right into `counter_fn`, and deleted both symbols completely! Recompile at `-O0` to see
    `d private_var` and `t private_helper` reappear!
  - **Verified `-O0` vs `-O2` proof:**
    - `-O0` (`link_a_O0.o`, **22 insns / 88 B**): shows `t private_helper`, `d private_var` (`0x4`),
      stores unused `stack_local = 123` (`0x7b`), reloads `hits`, calls `bl 0x38 <private_helper>`!
    - `-O2` (`link_a.o`, **6 insns / 24 B**): drops `stack_local`, drops `private_helper`, drops
      `private_var`, and folds `(hits + 1) + 99` into **`add w0, w9, #0x64` (`100`!)**!
    - *(Why does `adrp x8, 0x0` look like `0x0`? Because `.o` isn't linked yet — run
      `llvm-objdump -dr link_a.o` to see the relocation note waiting for `lld`!)*

## Q&A (Confusions Cleared Up)

- **Q: What is LLVM (and how does it relate to `clang`, `lld`, and `llvm-*` tools)?**
  **A:** LLVM is a **modular compiler infrastructure** — basically a giant toolbox of reusable
  parts for building compilers, optimizers, linkers, and binary analyzers. *(Originally stood for
  "Low Level Virtual Machine," though today it's just the name **LLVM**!)*

  **The problem it solves:** If you want **5 languages** (C, C++, Rust, Swift, Zig) to compile to
  **4 CPUs** (x86-64, ARM64, RISC-V, WebAssembly), writing direct translators takes `5 x 4 = 20`
  separate compilers. LLVM inserts **one shared middle language** called **LLVM IR**
  (*Intermediate Representation*), shrinking it to `5 + 4 = 9` pieces:

  ```
    C / C++  --> [ clang ] --+                              +--> x86-64 machine code
    Rust     --> [ rustc ] --+--> [ LLVM IR ] -> [ -O2 ] ---+--> ARM64  machine code
    Swift    --> [ swift ] --+    (universal    (optimizer  +--> RISC-V machine code
                                   middle lang)   once!)
  ```

  - **That's why ONE `clang` on your Arch laptop can build ARM64 phone binaries** just by passing
    `-target aarch64-linux-elf`! (Traditionally `gcc` needs a whole separate binary like
    `aarch64-linux-gnu-gcc` because each GCC build targets one architecture!)
  - **Every `llvm-*` tool we use has a classic GNU cousin:**
    | LLVM Tool (what we use) | GNU Cousin | Job |
    |---|---|---|
    | `clang` | `gcc` | Compiles C/C++ -> `.o` (frontend + LLVM IR + backend) |
    | `lld` | `ld` / `gold` | Links `.o` files -> final ELF executable |
    | `llvm-nm` | `nm` | Lists symbols (`T`/`t`, `D`/`d`, `B`/`b`, `U`) |
    | `llvm-objdump` | `objdump` | Disassembles machine code bytes -> readable asm |
    | `llvm-readelf` | `readelf` | Decodes ELF headers, segments (`PT_*`), sections |
    | `llvm-addr2line` | `addr2line` | Maps crash hex address -> exact `file.c:line` |
  - **Real-world link to your phone:** Android NDK, modern Linux kernel builds (GKI), and your
    phone's own running **`4.14.357`** kernel were built with **Android Clang 12.0.5 + LLD 12.0.5**!

- **Q: What does "`volatile` stops the compiler from deleting repeated reads/writes — emits a real
  `ldr`/`str` every single time" mean?**
  **A:** First, **`ldr`** (*LoaD Register*) = CPU instruction that **reads from RAM/hardware** into
  a register; **`str`** (*STore Register*) = CPU instruction that **writes from a register** out to
  RAM/hardware!

  Without `volatile`, Clang assumes *"only THIS function can change this memory address."* So it
  silently deletes "pointless" repeats to make code faster:
  - **Deleted repeated READ:**
    ```c
    while (*status == 0) { }   // hardware flips *status from 0 -> 1 later!
    ```
    Clang reads `*status` **once** before the loop, caches it in a register, and never runs `ldr`
    again — **infinite hang** even after hardware sets `*status = 1`!
  - **Deleted repeated WRITE:**
    ```c
    *uart_tx = 'H';   // normal RAM? "'H' gets overwritten before anyone reads it!"
    *uart_tx = 'i';   // Clang DELETES 'H' and only emits ONE `str 'i'` -> sends "i"!
    ```
    Same for pulsing a control register (`*reg = 1; *reg = 0;`) — Clang deletes `*reg = 1;`, so
    the hardware **never receives the pulse**!

  **With `volatile`**, you tell Clang: *"Every read and write at this address has a real-world side
  effect! Do NOT skip, merge, or cache it — emit a real `ldr` for every read and a real `str` for
  every write, every single time!"*

- **Q: Is there an easy, foolproof way to read tricky C declarations?**
  **A:** YES — the **3-Step Inside-Out Rule** (also called the *Right-Left Rule*):
  1. **Start at the name** (`p`) and say: *"`p` is..."*
  2. **Go RIGHT first:** read `[]` (*"array of N..."*) or `(...)` (*"function taking ... returning"*)
     — **STOP if you hit `)` or `;`!**
  3. **Then go LEFT:** read `*` (*"pointer to..."*) or `const` or the base type (`int`/`void`), step
     out of `(...)`, and repeat!

  Watch it decode 3 real declarations effortlessly:
  - `int *p[4]` -> `p` -> RIGHT `[4]` (*array of 4*) -> hit `;` -> LEFT `*` (*pointers to*) -> LEFT
    `int` = **"array of 4 pointers to `int`."**
  - `int (*p)[4]` -> `p` -> RIGHT hits `)` -> LEFT `*` (*pointer to*) -> exit `()` -> RIGHT `[4]`
    (*array of 4*) -> LEFT `int` = **"pointer to an array of 4 `int`s."**
  - `long (*read)(char *, size_t)` -> `read` -> RIGHT hits `)` -> LEFT `*` (*pointer to*) -> exit
    `()` -> RIGHT `(char *, size_t)` (*function taking `(char *, size_t)` returning*) -> LEFT
    `long`!
  - **Real kernel trick (`typedef`!):** Instead of writing monsters like
    `void (*signal(int, void (*)(int)))(int);`, real code writes:
    `typedef void (*sighandler_t)(int);` -> `sighandler_t signal(int sig, sighandler_t handler);`!

- **Q: Give a crystal-clear example of Little-Endian vs Big-Endian!**
  **A:** Take **`0x12345678`**: **`0x12`** is the **BIG end** (most significant byte), **`0x78`**
  is the **LITTLE end** (least significant byte). Now place those 4 bytes in memory addresses
  `0x100..0x103`:
  ```text
    BIG-endian    ("BIG end first"):     addr 0x100=12  0x101=34  0x102=56  0x103=78
    LITTLE-endian ("LITTLE end first"):  addr 0x100=78  0x101=56  0x102=34  0x103=12
  ```
  *(Trap: endianness reverses **bytes**, NOT nibbles/bits — `0x78` stays `78`, never `87`!)*
  - **DTB example (`0xd00dfeed`):** `.dtb` stores `d0 0d fe ed` (big-endian). Reading it raw on
    little-endian ARM64/x86-64 treats `0xd0` as the little end -> gives `0xedfe0dd0`! Calling
    `bswap32(0xedfe0dd0)` restores **`0xd00dfeed`**!

- **Q: What does `UB` (Undefined Behavior) actually mean in C?**
  **A:** It means the C standard **stops guaranteeing anything at all** — no warning required, no
  predictable crash, no "sensible" value. **Worse:** optimizing compilers like Clang (`-O2`) assume
  *"UB NEVER happens in valid programs,"* so if your code triggers UB, Clang is legally allowed to
  **delete entire `if` checks, loops, or lines**! (Classic *"works at `-O0`, explodes at `-O2`"*!)
  - **Examples you've ALREADY seen:**
    - **Lab 1B.1 (`wait_plain`):** Non-`volatile` infinite loop -> UB -> Clang turned it into `ret`!
    - **Lab 1B.3 (`1 << 31`):** Shifting into signed 32-bit sign bit (use `1ULL`!) or shifting `>=`
      bit width!
    - **Lab 1B.3 (`*(uint32_t *)&bf`):** Strict aliasing violation -> use `memcpy`!
    - **Lab 1B.4 (`memcpy` overlap):** `memcpy` assumes no overlap -> use `memmove`!
    - **Signed overflow:** `if (x + 1 < x)` on `int` -> Clang deletes the check! Use unsigned!
  - **Quick safety net on Arch:** compile tests with **`clang -fsanitize=undefined`** to catch UB
    live with exact `file.c:line` reports!

- **Q: In the endianness detector (`uint32_t x = 1; *(uint8_t *)&x`), shouldn't both CPUs give `1`?**
  **A:** If you read all 4 bytes (`x`), **yes**, both give `1`! The trick is that `*(uint8_t *)&x`
  reads **ONLY the single byte at the lowest address (`&x` = `0x100`)**, ignoring `0x101..0x103`:
  - Little-endian: `[ 01 | 00 | 00 | 00 ]` -> box `0x100` holds **`1`**!
  - Big-endian:    `[ 00 | 00 | 00 | 01 ]` -> box `0x100` holds **`0`** (`01` is at `0x103`!)
  - *(Bonus UB tie-in: inspecting raw bytes through `unsigned char *` / `uint8_t *` is **explicitly
    legal** under C's strict-aliasing rules — unlike casting to `uint32_t *`!)*

## Key Takeaways (Updated as Phase 1B Progresses)
- **Linkage (`llvm-nm`):** Uppercase (`T`/`D`/`B`) = global; lowercase (`t`/`d`/`b`) = file-private
  (`static`); `U` = undefined `extern` placeholder waiting for the linker.
- **Function-local `static`:** Lives in `.data`/`.bss` forever (`b counter_fn.hits`), NOT on stack!
- **`static` + `-O2`:** Lets Clang inline helpers & constant-fold globals (`#0x64` = `99 + 1`),
  erasing private symbols completely (`-O0` brings them back!).
- **`volatile`:** Stops Clang from deleting/caching reads & writes (MMIO registers, UART TX);
  without it, C11 `mustprogress` collapsed `while (*flag == 0) {}` straight to `ret`!
- **Arrays != pointers:** `sizeof(int *p[4]) = 32` (no decay!) vs `sizeof(int (*p)[4]) = 8` (`stride
  = 16`); use the **3-Step Inside-Out Rule** (start at name -> right -> left!).
- **64-bit masks & bitfields:** Always use `ULL` (`~(4096ULL - 1ULL)` — never `~(4096u - 1u)`!);
  ban C bitfield structs for MMIO/wire protocols (compiler-defined order & access width!).
- **Whiteboard & kernel idioms:** `memmove` copies backward when `dst > src`; `p_strcmp` casts to
  `const unsigned char *` and checks `*p && *p == *q`; `*(uint8_t *)&x` detects endianness legally;
  `container_of` casts `ptr` to `char *` and subtracts `offsetof(T, member)`.
- **1B.B quick note (`restrict` & compiler barrier):** `restrict` promises two pointers never
  overlap so `-O2` can optimize/vectorize harder; `__asm__ volatile("" ::: "memory")` stops Clang
  from reordering reads/stores across that line (zero CPU instructions — *still* NOT `dmb ish`!).
