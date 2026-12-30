# Phase 5 — Memory Management & ARM64 39-Bit Virtual Memory Internals (BOARD)

> **Status:** Not Started (`0/14` — Phase 4 `12/14` core COMPLETE Dec 30!) ·
> **Current Lab:** **Lab 5.1 (`lazy_mmap.c` — Demand Paging & OOM Failure Mode!)** ·
> **Updated:** 2026-12-30
> **CRITICAL SAFETY:** Broken physical Volume Up/Down keys -> **STRICTLY `fastboot boot` (RAM-only)!**
> **NEVER** run `fastboot flash boot` or `fastboot flash recovery`!

---

## Phase 5 Roadmap (8 Labs + `5.B` = 14 Checkboxes)

| Step | What You'll Build / Prove |
|---|---|
| **5.B** | Zoom out: 2/3/4/5-level paging (`CR3` vs `TTBR0/1`, PCID/ASID), NUMA, Huge Pages, MGLRU, SMMU |
| **Lab 5.1** | Watch demand paging page-by-page (`lazy_mmap.c` + OOM killer failure mode!) |
| **Lab 5.2** | Measure Copy-on-Write (`cow_bench.c` — `clone()` speed vs write faults!) |
| **Lab 5.3** | Decode live virtual-to-physical mappings via `/proc/self/pagemap` |
| **Lab 5.4** | Probe Kryo 470 L1/L2/L3/DRAM cache cliffs (`cache_probe.c`, Silver vs Gold!) |
| **Lab 5.5** | Write `malloc()`/`free()` allocator from scratch (`sweetalloc.c`) **`[sweetalloc repo]`** |
| **Lab 5.6** | Inspect `/proc/buddyinfo`, `/proc/slabinfo`, `/proc/vmstat`, `zram` compression |
| **Lab 5.7** | `mprotect` guard pages & userspace `SIGSEGV` demand pager |
| **Lab 5.8** | *(BSP Career Drill)* Live `CMA`, `reserved-memory` & `SMMU` (`kgsl` @ `0x05040000`) |

---

## Big Picture — Exact Physical RAM Map of `sweetin` (`/proc/iomem`)

Every address your C pointers print (`0x0040_0000`, `0x7f_...`) is a **virtual address (VA)** — a
private fake number invented by the kernel and translated by the **MMU** hardware into real
**physical DRAM addresses (PA)** inside one of these 4 LPDDR4X banks on your Snapdragon 732G:

```text
  0x80000000 - 0x856fffff   System RAM Bank 1  (~87 MiB)
    (gap: secure/firmware/modem carves!)
  0x97f17000 - 0x9e3fffff   System RAM Bank 2  (~101 MiB)
    (gap: firmware/DSP/cont-splash carves!)
  0xa1600000 - 0xaeffffff   System RAM Bank 3  (~218 MiB)
    (gap: 0xaf000000 - 0xafffffff!)
  0xb0000000 - 0x1fcbfffff  System RAM Bank 4  (~5,324 MiB)
     ^-- 0xb0000000..0xb03fffff is ramoops_memreserve=4M!
```

*(Usable RAM reported by the kernel: ~5.3 GiB. We'll verify every PA in Lab 5.3!)*

---

## Current Experiment — Lab 5.1 (`lazy_mmap.c` — Demand Paging!) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST — Why Doesn't Linux Hand Out RAM Immediately?
Imagine a program asks Linux: *"give me 512 MiB of memory!"* (`mmap()`).
If Linux eagerly searched for 131,072 empty 4 KiB physical pages and zeroed all 512 MiB right then
and there, launching big apps (browsers, `Zygote`, databases) would feel horribly slow — **and most
programs never even touch half the memory they reserve!**

So Linux cheats in the smartest way possible (**demand paging**):
1. `mmap()` writes down a tiny **IOU note** in kernel RAM (a `vm_area_struct`, or **VMA**) saying:
   *"okay, addresses `0x7f_0000_0000 .. +512 MiB` are promised to you."* **Zero physical RAM given!**
2. The first time your C code actually reads or writes a byte inside one 4 KiB page, the **MMU** sees
   *"no physical frame mapped yet!"* and fires a **minor page fault** (`EL0 -> EL1`).
3. Linux grabs **one** real 4 KiB frame, zeros it, plugs it into the page table, and silently
   resumes your instruction — your program never even notices it happened!

### (b) Plain Step-by-Step Walkthrough — `sweetin`'s **3-Level 39-Bit** Page Table!
Most textbooks draw 4-level 48-bit page tables (laptops/servers). Your **`sweetin` `4.14` kernel**
uses **`CONFIG_ARM64_VA_BITS=39`** with **`4 KiB` pages** — a **3-level** tree:

```text
  Virtual Address (64 bits, top bits sign-extended from bit 38):
  [ 63 .............. 39 | 38 ... 30 | 29 ... 21 | 20 ... 12 | 11 ..... 0 ]
    all 0s -> TTBR0_EL1    PGD (9b)    PMD (9b)    PTE (9b)    Offset (12b)
    all 1s -> TTBR1_EL1    512 ents    512 ents    512 ents    4096 bytes

  User Space   (TTBR0_EL1, per-process):  0x0000_0000_0000_0000 .. 0x0000_007f_ffff_ffff (512 GiB)
  Kernel Space (TTBR1_EL1, shared):       0xffff_ff80_0000_0000 .. 0xffff_ffff_ffff_ffff (512 GiB)
```

Notice the elegance of **split `TTBR0_EL1` / `TTBR1_EL1`**: when Linux switches processes, it only
swaps `TTBR0_EL1` (user space) — kernel mappings in `TTBR1_EL1` stay intact!

In **Lab 5.1**, we'll build `lazy_mmap.c` (using our `musl` cross-compiler or `minilib.h`!) to:
1. Call `mmap()` for **512 MiB** of anonymous RW memory.
2. Read **`VmSize`** (promised VA) & **`VmRSS`** (real physical RAM) from `/proc/self/status` plus
   **`minflt`** (minor faults) from `/proc/self/stat` *before* touching a single byte.
3. Touch **1 byte every 4,096 bytes** for 25,600 pages (100 MiB), printing `VmRSS` & `minflt` every
   1,000 pages.
4. Call **`madvise(p, 50 MiB, MADV_DONTNEED)`** and watch `VmRSS` immediately.
5. **Failure Mode:** `mmap()` **200 GiB** on our 5.3 GiB phone — and then watch what happens when we
   actually try touching it (**OOM killer!**).

### (c) Prediction Box `[PENDING]` *(Reply with your guesses before coding!)*
1. Right after `mmap(512 MiB)` — **before** touching a single byte inside it — roughly how much do
   **`VmSize`**, **`VmRSS`**, and **`minflt`** jump?
   > *(your prediction)*
2. When we touch **1 byte every 4,096 bytes** across **100 MiB** (25,600 pages), roughly how many
   new **`minflt`** minor page faults happen — and does writing only *1 byte* pull in 1 byte or a
   whole **4,096-byte** page of `VmRSS`?
   > *(your prediction)*
3. If `sweetin` only has **~5.3 GiB** of physical RAM, can `mmap(NULL, 200 GiB, ...)` **succeed**
   without returning an error (assuming default Linux overcommit settings)?
   > *(your prediction)*

### (d) Next Step
Reply with your 3 predictions and we'll drop `lazy_mmap.c` (skeleton or runnable) and watch Linux's
lazy paging happen live on your Snapdragon 732G — zero reboot needed via `sweetsh` / `adb`!

---

## Key Takeaways (Updated as Phase 5 Progresses)
*(Will distill each lab's proof right here!)*
