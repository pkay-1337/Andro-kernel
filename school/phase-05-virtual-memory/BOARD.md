# Phase 5 — Memory Management & ARM64 39-Bit Virtual Memory Internals (BOARD)

> **Status:** In Progress (`5/14` — `5.B` + Labs 5.1–5.4 DONE Jan 1!) ·
> **Current Lab:** **Lab 5.5 (`sweetalloc.c` — Build `malloc()`/`free()` From Scratch!)** ·
> **Updated:** 2027-01-01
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

## 5.B + Lab 5.1 — Deep Walkthrough: Virtual Memory From Zero! `[SAFE-RAM]`

### Verified `sweetin` Memory Config (`ref/running.config`)
- `CONFIG_ARM64_VA_BITS=39` (`VA_BITS_48` is NOT set!) · `CONFIG_ARM64_4K_PAGES=y`
- `CONFIG_SLUB=y` · `CONFIG_CMA=y` · `CONFIG_ZRAM=y`
- `# CONFIG_UNMAP_KERNEL_AT_EL0 is not set` (no KPTI trampoline on `sweetin` `4.14`!)

### Step 1: Why Virtual Memory Exists at All (The Real-World Problem)
Imagine running `PeakOS`, `BusyBox`, and `sweetdash` at the same time — and both `BusyBox` and
`sweetdash` were linked to start at address **`0x0040_0000`**! Without virtual memory:
1. Two programs would literally overwrite each other at physical RAM address `0x0040_0000`.
2. Any buggy pointer (`*(int *)0xdeadbeef = 1`) could wipe out the **Linux kernel**!
3. If your RAM got fragmented, you couldn't allocate 100 MiB unless 100 MiB were contiguous.

The **MMU (Memory Management Unit)** — a piece of real silicon *inside* the CPU next to the core —
solves all three! Every pointer your C code touches is a **Virtual Address (VA)** — a private
fake number unique to that process. On **every single load/store/instruction fetch**, the MMU
silently translates `VA -> PA` (Physical Address in LPDDR4X DRAM) using a tree of lookup tables in
RAM called **page tables**, owned by the kernel (`EL1`).

### Step 2: `sweetin`'s 3-Level 39-Bit Page Table (Concrete Trace of `0x0000_0000_0040_1234`!)
Most textbooks show 4-level 48-bit page tables (laptops/servers). Your **`sweetin` `4.14` kernel**
uses **`CONFIG_ARM64_VA_BITS=39`** with **`4 KiB` pages** — a **3-level** tree:

```text
  Virtual Address (64 bits; bits [63..39] MUST all copy bit 38!):
  [ 63 .............. 39 | 38 ... 30 | 29 ... 21 | 20 ... 12 | 11 ..... 0 ]
    all 0s -> TTBR0_EL1    PGD (9b)    PMD (9b)    PTE (9b)    Offset (12b)
    all 1s -> TTBR1_EL1    512 ents    512 ents    512 ents    4096 bytes

  User Space   (TTBR0_EL1, per-process):  0x0000_0000_0000_0000 .. 0x0000_007f_ffff_ffff (512 GiB)
  Kernel Space (TTBR1_EL1, shared):       0xffff_ff80_0000_0000 .. 0xffff_ffff_ffff_ffff (512 GiB)
```

Notice the math — every single page table is **exact**:
- Each entry is **8 bytes (`u64`)** -> `512 entries * 8 B = 4,096 B` (one table fits in 1 page!).
- **1 `PTE` entry** covers **`4 KiB`** (`2^12` bytes).
- **1 `PTE` table** (512 entries) covers `512 * 4 KiB =` **`2 MiB`** (`2^21`).
- **1 `PMD` table** (512 entries) covers `512 * 2 MiB =` **`1 GiB`** (`2^30`).
- **1 `PGD` table** (512 entries) covers `512 * 1 GiB =` **`512 GiB`** (`2^39`)!

Now trace a **real user address** (like `layout` from Phase 1: `0x0000_0000_0040_1234`!):
```text
  VA = 0x0000_0000_0040_1234
    bit 63 = 0        -> pick TTBR0_EL1 (this process's private root PGD physical addr!)
    bits [38..30] = 0 -> read PGD[0]  -> physical addr of a PMD table
    bits [29..21] = 2 -> read PMD[2]  -> physical addr of a PTE table
    bits [20..12] = 1 -> read PTE[1]  -> physical 4 KiB frame (PFN) + permission bits!
    bits [11..0]  = 0x234 -> PA = (PFN << 12) | 0x234!
```
And trace a **kernel address** (`0xffff_ff80_0808_0000`):
```text
  bit 63 = 1 -> pick TTBR1_EL1 -> PGD[0] -> PMD[64] -> PTE[128] -> offset 0x000!
```
*Why split **`TTBR0_EL1`** and **`TTBR1_EL1`**?* On a context switch between processes, Linux only
swaps `TTBR0_EL1`! The kernel's `TTBR1_EL1` stays loaded in every process! (On x86-64 PCs and
kernels *with* `CONFIG_UNMAP_KERNEL_AT_EL0=y` / KPTI Meltdown mitigation, returning to `EL0` swaps
to a tiny trampoline table to hide kernel addresses. On `sweetin` `4.14`, `UNMAP_KERNEL_AT_EL0` is
**not set** — straight `TTBR1_EL1`!)

*(Bonus: What sits inside bits `[63..39]`? It's illegal to put random numbers there — hardware
requires them to be **all `0`s** or **all `1`s** ("canonical" / sign-extended from bit `38`),
otherwise the MMU immediately faults!)*

### Step 3: What Else Lives Inside Every 64-Bit `PTE` Entry?
A `PTE` doesn't just store the Physical Frame Number (`PFN`). Remember Phase 1 Lab 1.4 when writing
to `.rodata` crashed with `SIGSEGV`? **These exact hardware bits inside the `PTE` enforced it:**
- **`AP` (Access Permissions):** `EL0`/`EL1` Read-Write vs Read-Only (blocks writing `.rodata`!).
- **`UXN` / `PXN`:** Unprivileged / Privileged Execute-Never (blocks executing stack/data shellcode,
  and stops the kernel from accidentally jumping into user code!).
- **`AF` (Access Flag):** hardware/OS bit tracking *"has this page been touched recently?"*
- **`SH` (Shareability):** Inner Shareable across CPU cores (keeps caches coherent in SMP!).
- **`AttrIndx`:** points to `MAIR_EL1` — **Normal Write-Back Cacheable** (fast DRAM!) vs
  **Device-nGnRnE** (uncached, strictly ordered MMIO registers!).

### Step 4: The `TLB`, `ASID`/`PCID`, and Why `3` RAM Reads Don't Kill Speed!
Wait: if every memory access needed 3 extra DRAM walks (`PGD -> PMD -> PTE`), your phone would run
4x slower! So each CPU core carries a tiny, ultra-fast hardware cache of recent translations called
the **`TLB` (Translation Lookaside Buffer)** — hits in ~1 cycle!
- **Problem:** When switching Process A -> Process B, `VA 0x401234` now means a *different* physical
  page! Do you flush the entire `TLB` on every context switch? **No — slow!**
- **Solution:** Tag every `TLB` entry with an **`ASID` (Address Space ID)** on ARM64 (called
  **`PCID`** on x86-64!) — so Process A's and Process B's `TLB` entries live side-by-side safely!
- **Huge Pages (Block Descriptors):** If a `PMD` entry points straight to a **`2 MiB`** block
  (skipping the `PTE` table!) — or a `PGD`/Level-1 entry points straight to **`1 GiB`** — **one**
  single `TLB` entry covers 512x (or 262,144x!) more RAM! (Huge win for databases, VMs, & Linux's
  own linear map!)

### Step 5 (`5.B` Zoom Out): Paging Levels, `UMA` vs `NUMA`, `MGLRU`, & `SMMU`
- **Paging Levels Across Architectures (never assume just one!):**
  - **32-bit ARM32 / x86:** 2-level (or 3-level PAE), 4 GiB VA space.
  - **ARM64 `VA_BITS=39` (`sweetin`!):** 3-level (`PGD -> PMD -> PTE`), 512 GiB user + 512 GiB kern.
  - **x86-64 / ARM64 `VA_BITS=48` (desktops/servers):** 4-level (`PGD -> P4D/PUD -> PMD -> PTE`),
    128 TiB user / 256 TiB total (single **`CR3`** register on x86 vs split `TTBR0/1` on ARM64!).
  - **Server x86-64 5-level (`VA_BITS=57`):** up to 128 PiB VA for giant databases.
- **`UMA` vs `NUMA`:** Your phone is **UMA** (every core pays roughly uniform latency to DRAM).
  Multi-socket servers are **NUMA** — accessing RAM wired to the *other* CPU socket costs 2x–3x!
- **Page Replacement (`LRU` -> `MGLRU`):** When RAM fills up, Linux evicts cold pages (file cache
  dropped or re-read from disk; anonymous heap/stack compressed into `zram`!). Modern Linux uses
  **`MGLRU` (Multi-Gen LRU)** to pick cold pages more accurately than classic active/inactive lists.
- **`IOMMU` / `SMMU`:** Just like the CPU MMU protects kernel RAM from rogue `EL0` pointers, the
  **`SMMU`** sits between DMA peripherals (Adreno 618 GPU @ `0x05040000`, camera, USB) and DRAM —
  giving hardware devices their own sandboxed page tables!

### Step 6: Lab 5.1 — Demand Paging, `VMA`, Minor vs Major Faults, Overcommit & OOM!
Now connect everything straight to **`lazy_mmap.c`**!
- **`VmSize`** (in `/proc/self/status`): total **promised virtual address space** (all `VMA` IOU
  notes added together, including unbacked `mmap()` regions!).
- **`VmRSS`** (Resident Set Size): total **real physical DRAM frames** currently mapped to you!
- **`minflt`** (minor fault, in `/proc/self/stat`): MMU faulted because a page wasn't mapped yet,
  **NO disk I/O needed** (just grab a zeroed 4 KiB frame from the buddy allocator & write the `PTE`!).
- **`majflt`** (major fault): MMU faulted AND Linux had to **wait for disk/storage I/O** (e.g.,
  loading a file-backed page from UFS/NVMe or swapping back in!).

**Trace of ONE byte write inside a fresh `mmap(512 MiB)` page:**
```text
  1. EL0 executes:  p[4096] = 1;
  2. MMU walks TTBR0_EL1 -> PGD -> PMD -> PTE:  "NOT PRESENT (valid bit = 0)!"
  3. Hardware raises Data Abort (EL0 -> EL1, ESR_EL1 = Translation Fault, FAR_EL1 = faulting VA!)
  4. Linux do_page_fault() checks this process's VMA tree:
       - Address NOT in any VMA?          -> SIGSEGV! (real bug!)
       - Address IN a valid RW anon VMA?  -> grab 1 zeroed 4 KiB page from buddy allocator!
  5. Kernel writes PFN + RW/UXN/AF bits into PTE, increments minflt, executes `eret`.
  6. CPU silently RE-EXECUTES `p[4096] = 1;` -> hits PTE -> SUCCEEDS!
```
*(Bonus twist: reading an untouched anonymous page can map a single **shared read-only zero page**
until you **write** to it! Writing allocates a private writable 4 KiB frame.)*

**What about `madvise(p, 50 MiB, MADV_DONTNEED)`?**
Tells the kernel: *"I'm done with this data — drop the physical frames and zero the PTEs, keep the
VMA!"* `VmRSS` drops immediately, while `VmSize` stays unchanged!

**What about `mmap(200 GiB)` on a `5.3 GiB` phone? (`/proc/sys/vm/overcommit_memory`!)**
- **Mode `0` (heuristic, Linux default):** allows reasonable overcommit, rejects obviously absurd
  single requests (wait — let's *test* what `sweetin` actually says for `200 GiB`!).
- **Mode `1` (always overcommit):** says YES to almost anything (even 200 GiB!).
- **Mode `2` (strict):** refuses once total committed memory exceeds `swap + RAM * ratio%`.
And if you actually **touch** more real RAM than exists (plus `zram` swap!), the **OOM killer**
scores every process (`oom_score`) and sends **`SIGKILL` (`killed`, `exit=137`)** to free RAM —
printing a forensic autopsy straight into `dmesg`!

### (c) Prediction Box `[VERIFIED — Lab 5.1 DONE!]`
1. Right after `mmap(512 MiB)` — **before** touching a single byte inside it — roughly how much do
   **`VmSize`**, **`VmRSS`**, and **`minflt`** jump?
   > *same, same, increments*
   > **LIVE PROOF:** `VmSize` jumped **`0 -> 512 MiB`** immediately (VMA IOU note!), `VmRSS` stayed
   > **`0 MiB`** (zero DRAM handed out!), `+minflt` ticked `5 -> 8` (`+3` per `show()` `fopen`).
2. When we touch **1 byte every 4,096 bytes** across **100 MiB** (25,600 pages), roughly how many
   new **`minflt`** minor page faults happen — and does writing only *1 byte* pull in 1 byte or a
   whole **4,096-byte** page of `VmRSS`?
   > *1 fault per page, again if they were removed from cache my MGLRU. only 1 in VmRSS.*
   > **LIVE PROOF:** Faults: **exact `25,600`** (`25,626 - 8 - 6*3 = 25,600`, `majflt=0`!) — **100%
   > BULLSEYE!** `VmRSS`: jumped a FULL **`100 MiB`** (`25,600 * 4 KiB`), because the MMU can only
   > map whole 4,096-byte pages! `MADV_DONTNEED` dropped `VmRSS` **`100 -> 50 MiB`** (`VmSize` kept
   > `512 MiB`); retouching 100 pages fired exact `+100` faults (`25,629 + 3 + 100 = 25,732`)!
3. If `sweetin` only has **~5.3 GiB** of physical RAM, can `mmap(NULL, 200 GiB, ...)` **succeed**
   without returning an error (assuming default Linux overcommit settings)?
   > *200 GB doesn't seem reasonable, soo error in default settings*
   > **LIVE PROOF:** `overcommit_memory=0` (`ratio=50%`) -> plain `mmap(200 GiB)` **FAILED** with
   > `errno=12` (`Out of memory`) — **100% RIGHT!** With **`MAP_NORESERVE`**, it **SUCCEEDED** at
   > `0x4d982d6000` (run 1) / `0x4d81837000` (run 2 — **ASLR live!**), `VmSize = 205,312 MiB`!
   > `--oom` walked up to **`5,120 MiB`** touched, then **`Killed` (`rc=137` = `128 + SIGKILL`)**
   > while `PEAK OS` PID 1 survived untouched!

### (d) Completed — `lazy_mmap.c` + Upgraded `put_exec.py`!
- Fixed `MAP_ANONYMOUS | MAP_ANONYMOUS` -> `MAP_PRIVATE | MAP_ANONYMOUS` (missing `MAP_PRIVATE`/
  `MAP_SHARED` returns `EINVAL`!).
- Upgraded `phase-04-usb-gadget-configfs/put_exec.py` (symlinked in `phase-05/`) with live output
  streaming, `120s` timeout, and arg forwarding via `peakos> sh`!
- **Real `dmesg` OOM autopsy (`sweetin` `PEAK OS`, uptime `50439s`):**
  - `order=0`, `GFP_HIGHUSER_MOVABLE|__GFP_ZERO` -> died asking for **1 single zeroed 4 KiB frame**!
  - `CPU: 6` (Gold core!), `score 968` (out of 1000), `swapents=0` (no `zram` on `PEAK OS`).
  - `total-vm: 210,239,716 kB` (`52,559,929` pages = `200.5 GiB`!), `anon-rss: 5,424,276 kB`
    (`5.17 GiB`, `1,356,088` pages!).
  - **`pgtables_bytes = 11,010,048` B (`10.50 MiB`!!)** — matches `1,356,088 * 8 B = 10.35 MiB`
    of `PTE`s + `PGD`/`PMD` tables! **8-byte `PTE` math proved straight off real silicon!**
  - `oom_reaper` reclaimed `5.17 GiB -> 0 kB` in **`0.16s`** (`50439.485 -> 50439.644`)!

---

## Current Experiment — Lab 5.2 (`cow_bench.c` — Copy-on-Write!) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST — Why Doesn't `fork()` / `clone()` Copy 256 MiB?
Think about a shell (`BusyBox`, `bash`), `nginx`, or Android's **`Zygote`** (which holds ~100+ MiB
of preloaded Java classes and forks *every single Android app*!).
If `clone()` eagerly copied all 256 MiB of parent RAM into a brand-new 256 MiB block every time a
program ran `fork()` -> `execve("ls")`, **forking would take ~100 ms and waste hundreds of MiB —
just to throw all of it away 50 microseconds later when `execve()` replaces the address space!**

So Linux cheats again (**Copy-on-Write / CoW**):
```text
  BEFORE clone():
    Parent PTE[i] ---> [ Physical Frame 0x1_2345_0000 ]  (RW!)

  RIGHT AFTER clone() (microseconds!):
    Parent PTE[i] ---> [ Physical Frame 0x1_2345_0000 ]  (marked RO! refcount = 2!)
    Child  PTE[i] ---> [ Physical Frame 0x1_2345_0000 ]  (marked RO! refcount = 2!)
    (ZERO bytes of data copied! Only the tiny page tables were duplicated!)

  When Child WRITES `p[i] = 0xBB`:
    1. MMU sees RO bit in Child PTE[i] -> Permission Fault (EL0 -> EL1)!
    2. Kernel sees: "ah! refcount == 2 -> this is a CoW page, NOT a real .rodata bug!"
    3. Allocates ONE fresh 4 KiB frame, copies the 4,096 bytes into it, decrements old refcount.
    4. Points Child PTE[i] -> [ NEW Frame 0x1_6789_0000 ] (marked RW!)
    5. Executes `eret` -> retries `p[i] = 0xBB` -> SUCCEEDS!
```
*(Parent keeps `0xAA` untouched in `0x1_2345_0000`; Child gets `0xBB` in `0x1_6789_0000`!)*

### (b) Plain Step-by-Step Walkthrough — What `cow_bench.c` Measures
We'll allocate **256 MiB** (`65,536` pages), fill every byte with `0xAA` (all pages resident!),
then measure **3 exact steps** with `clock_gettime(CLOCK_MONOTONIC)` + `/proc/self/stat` `minflt`:
1. **Parent `clone()`/`fork()` cost** (wall time in ms/us — copying page tables only!).
2. **Child READs** 1 byte from every page (all 65,536 pages) -> time + child `minflt` + `VmRSS`.
3. **Child WRITEs** 1 byte to every page (all 65,536 pages) -> time + child `minflt` + check
   parent's buffer is still `0xAA`!

*(Bonus peek: what happens to the **page tables themselves** when `clone()` runs? The child gets
its own `PGD`/`PMD`/`PTE` pages (~512 KiB for 256 MiB of data: `65,536 * 8 B` = 512 KiB!), while
all 256 MiB of **data** frames stay shared!)*

### (c) Prediction Box `[VERIFIED — Lab 5.2 DONE! 3/3 RIGHT!!]`
1. Roughly how fast is `fork()` on a **256 MiB** resident process — closer to **`~1–5 ms`** (just
   copying ~512 KiB of PTEs) or **`~150–300 ms`** (copying 256 MiB of data)?
   > *1-5 ms fast because no actual copy happens.*
   > **LIVE PROOF:** parent **`2.297 ms`**, child **`2.591 ms`** (**`43x` faster** than the `99.02 ms`
   > `memset`!) — **`sys_MemAvail` stayed `5,065 MiB` (0 MiB copied!)**!
2. Inside the child, when it **READS** all 65,536 pages (after filling with `0xAA`), how many
   **`minflt`** minor page faults happen — and does physical RAM usage double?
   > *I think reads shouldn't trigger page faults unless it's written to.*
   > **LIVE PROOF:** **`10.34 ms`**, **`+minflt=1`** (`1` from `fopen`, **0 data faults!**),
   > `sum=0xaa0000`, `sys_MemAvail=5,064 MiB`! *(Key catch: child `VmRSS=256 MiB` double-counts
   > shared pages — that's why Android uses **`PSS`** (Proportional Set Size) instead of `RSS`!)*
3. Inside the child, when it **WRITES 1 byte** to each of the 65,536 pages (`p[i * 4096] = 0xBB`),
   how many **`minflt`** minor faults happen — and does the parent still see `0xAA` or `0xBB`?
   > *one page fault per page, parant still sees it's own data*
   > **LIVE PROOF:** **`131.99 ms`** (**`12.8x` slower than READ!**), **`+minflt=65,537`** (exact
   > `65,536` CoW faults + 1 `fopen`!), `sys_MemAvail` dropped **`5,064 -> 4,809 MiB` (`-255 MiB`!)**.
   > Parent verified **`p[0]=0xaa p[last]=0xaa corrupted=0`**, and `sys_MemAvail` snapped right back
   > to **`5,065 MiB`** on child exit!

---

## Current Experiment — Lab 5.3 (`/proc/self/pagemap` — X-Raying Physical RAM!) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST — Can We *Actually See* Real Physical Addresses?
So far we've *inferred* physical DRAM from `VmRSS`, `minflt`, and `sys_MemAvail`. Now let's **rip
the cover off completely** and read the exact **physical LPDDR4X address** behind any C pointer!

Normal `EL0` programs are blocked from reading real physical frame numbers (security: Rowhammer /
KASLR attacks!). As **root** inside `PEAK OS` (PID 1 runs as `uid=0`!), Linux exposes a magic
binary file: **`/proc/self/pagemap`**!

### (b) Plain Step-by-Step Walkthrough — Decoding One 64-Bit `pagemap` Entry!
`/proc/self/pagemap` works like a giant virtual array of **8-byte (`u64`) records** — one record
per `4 KiB` virtual page!

```text
  Given any C pointer `va`:
    page_index = va / 4096          (same as va >> 12)
    file_offset = page_index * 8    (seek straight here with pread()!)

  Read 8 bytes -> uint64_t entry:
    Bit 63      : PRESENT  (1 = lives in real DRAM right now! 0 = not mapped!)
    Bit 62      : SWAPPED  (1 = sitting in swap / zram)
    Bit 55      : SOFT-DIRTY
    Bits 0..54  : PFN      (Physical Frame Number — 55 bits!)
                  (mask = (1ULL << 55) - 1)

  Real Physical Address (PA):
    PA = (PFN * 4096) + (va & 0xFFF)
         ^^^^^^^^^^^^   ^^^^^^^^^^^^
         page start     byte offset inside the 4 KiB page!
```
*(Why `pread()` instead of reading from offset `0`? Because `sweetin`'s 39-bit user VA space has
`512 GiB / 4 KiB = 134,217,728` entries = **`1 GiB`** of virtual file — `pread()` jumps straight
to `(va >> 12) * 8` in O(1)!)*

We'll X-ray **every stage of a page's life** right inside `PEAK OS`:
1. Stack variable, `.data` global, `.text` function (`main`) — do their **PAs** all land inside
   `sweetin`'s **4 LPDDR4X System RAM banks** (`0x80000000..0x1fcbfffff`)?
2. Fresh `mmap(8192)` **before touching** -> `present = ?`, `PFN = ?`
3. Same `mmap` page **after reading** `tmp = p[0]` (and a second fresh page read!) -> **ZERO PAGE!**
4. Same `mmap` page **after writing** `p[0] = 0x42` -> brand-new private DRAM frame!
5. **`fork()` CoW proof in silicon:** print **parent PA** and **child PA** of `p[0]` right after
   `fork()` (identical PAs!) and right after child writes `p[0] = 0x99` (child PA jumps to a brand
   new physical frame while parent keeps the old one!).

### (c) Prediction Box `[VERIFIED — Lab 5.3 DONE!]`
1. Before touching a brand-new `mmap()` page, what will `pagemap` print for **Bit 63 (`present`)**
   and **`PFN`**?
   > *0, Not in real DRAM : PFN probably Zero*
   > **LIVE PROOF:** `present=0 swap=0 PFN=0x000000 (raw=0x0000000000000000)` — **100% RIGHT!**
2. When we **READ** two *different* untouched anonymous `mmap()` pages (`p[0]` and `p[4096]`), will
   Linux give them **two different** physical frames, or the **exact same** physical frame?
   > *Yeah* *(wait — watch the surprise!)*
   > **LIVE PROOF:** BOTH `pg0` (`0x7fb5cbe000`) AND `pg1` (`0x7fb5cbf000`) mapped to the **EXACT
   > SAME physical frame `PFN=0x082ced` (`PA=0x082ced000`, `Bank1`!)** — Linux's **global shared
   > zero page**! Writing `0x42` to `pg0` moved ONLY `pg0` to `PFN=0x10a20c` (`Bank4`); `pg1`
   > stayed on `0x082ced`!
3. Right after `fork()`, if parent prints `PA(&p[0])` and child prints `PA(&p[0])`:
   - (a) **Before** writing: same or different `PA`?
   - (b) **After** child writes `p[0] = 0x99`: same or different `PA`?
   > *a. Same b. Diffrent PA*
   > **LIVE PROOF — 100% EXACT IN SILICON:** Identical `VA=0x007fb5cbe000` in both!
   > - Parent pre-fork:    `PFN=0x10a20c` (`0x42`)
   > - Child post-fork:    **`PFN=0x10a20c`** (exact same!)
   > - Child after `0x99`: **`PFN=0x1ea382`** (`0x99`, brand-new `Bank4` frame!)
   > - Parent post-child:  **`PFN=0x10a20c`** (`0x42` untouched!)
   > *(Bonus: `.text` `0x4001e0` -> `0x10a1d71e0` and `.data` `0x420008` -> `0x1fc66d008` sit
   > nearly 4 GiB apart physically despite looking adjacent virtually!)*

---

## Current Experiment — Lab 5.4 (`cache_probe.c` — Kryo 470 Cache Cliffs!) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST — Why Are CPU Caches Even Needed?
A Kryo 470 Gold core ticks roughly **2.3 billion times per second** (~`0.43 ns` per clock cycle!).
Wait: a single trip out to external **LPDDR4X DRAM** takes roughly **`~80–120 ns`** — that's like
waiting **~200 clock cycles** doing *nothing* every time you read a variable!

So chip architects stack tiny, blazing-fast **SRAM caches** right on the CPU die:
```text
  [ CPU Core (regs: ~0.4 ns) ]
         |
   [ L1d cache ]   tiny (tens of KiB), private to 1 core, ~1-2 ns!
         |
   [ L2  cache ]   medium (hundreds of KiB), private to 1 core, ~3-10 ns!
         |
   [ L3  cache ]   larger (a few MiB), SHARED across all 8 cores, ~15-30 ns!
         |
   [ LPDDR4X DRAM ] huge (6 GiB), off-chip, ~80-120+ ns!
```
Memory never travels 1 byte at a time — it moves in **cache lines** (typically **`64 bytes`** on
ARM64 & x86-64!). Read `a[0]`, and the CPU secretly pulls `a[0..63]` right into L1d!

**Plus `sweetin` is asymmetric (`big.LITTLE` / `DynamiQ`!):**
- **`cpu0..cpu5`:** 6× **Kryo 470 Silver** (efficiency cores — smaller caches, lower clock!)
- **`cpu6..cpu7`:** 2× **Kryo 470 Gold** (performance cores — bigger caches, higher clock!)

### (b) Plain Step-by-Step Walkthrough — How to Defeat the Hardware Prefetcher!
If you benchmark a naive loop `for (i = 0; i < N; i++) sum += a[i];`, the CPU's **hardware
prefetcher** spots the `+1` pattern and fetches future cache lines *ahead of time* — hiding the
exact L1/L2/L3 cliffs!

**The classic systems-engineer trick: random pointer chasing!**
```text
  Allocate working set of `size` bytes, split into 64-byte nodes:
    node[0] -> node[417] -> node[12] -> node[908] -> ... -> back to node[0]
    (one single Fisher-Yates random cycle, 1 hop = 1 distinct 64-byte cache line!)

  Hot loop:
    for (int i = 0; i < HOPS; i++)
        p = (void **)*p;
```
**Why is this unstoppable?**
1. **Random order** defeats the hardware prefetcher (it can't guess the next node!).
2. **True data dependency** (`load #2` literally needs the address returned by `load #1`!) stops
   out-of-order execution from overlapping loads!
3. **64-byte node spacing** guarantees every hop hits a fresh cache line (no free neighbor rides!).

When working-set `size` fits inside **L1d**, latency is tiny and flat. The **instant** `size`
spills past L1d into **L2**, latency **jumps off a cliff!** Spill past L2 -> **L3 cliff!** Spill
past L3 -> **DRAM cliff!**

**Timing directly in `EL0` (zero syscall overhead!):**
We read ARM64's generic hardware counter register **`cntvct_el0`** (`mrs %0, cntfrq_el0` +
`isb; mrs %0, cntvct_el0`), typically `19.2 MHz` (`~52 ns/tick`) on Qualcomm — looping `2,000,000`
hops averages each single hop down to **`< 0.1 ns` precision**!
And **`sched_setaffinity()`** pins us strictly to `cpu0` (Silver) vs `cpu7` (Gold)!

*(Bonus test inside the same binary: sweep **stride** `8, 16, 32, 64, 128, 256` bytes over a big
array sequentially — watch the latency jump right when stride hits the **cache-line size**!)*

### (c) Prediction Box `[VERIFIED — Lab 5.4 DONE! Real Silicon Cliffs!]`
1. On **Gold (`cpu7`)** vs **Silver (`cpu0`)**, which core will have **lower latency in L1/L2** —
   and do you expect **DRAM latency** (far outside L3, e.g. `64 MiB`) to be nearly the **same** or
   vastly different between Silver and Gold?
   > *GOld should have lower latency. DRAM latency should be same outside of cache i guess.*
   > **LIVE PROOF (`cntfrq_el0 = 19.20 MHz`, `52.1 ns/tick`!):**
   > - **L1d:** `cpu0` = **`32 KiB` (`1.67 ns` ~3 cyc @ 1.8 GHz!)**, `cpu7` = **`64 KiB` (`1.74 ns`
   >   ~4 cyc @ 2.3 GHz!)** — Gold's L1d is **2x bigger** (A76's 4-cycle L1d makes it 0.07 ns
   >   higher than A55's 3-cycle L1d!).
   > - **Private L2:** `cpu0` = **`128 KiB`** (`6.01 -> 10.74 ns` jump!), `cpu7` = **`256 KiB`**
   >   (`5.04 -> 6.34 -> 12.62 ns` jump!) — Gold L2 is **2x bigger AND lower latency!**
   > - **Shared L3:** **BOTH hit `17.05 ns` at `1 MiB`**, then cliff straight up at `1.5 MiB`
   >   (`52.52 ns` / `38.74 ns`) -> **`L3 = 1 MiB` shared across cores!**
   > - **DRAM (`8–64 MiB`):** **IDENTICAL** (`cpu0`: `145–162.87 ns`, `cpu7`: `147–166.07 ns`) —
   >   **100% RIGHT!**
2. When we sweep a **sequential** array loop with byte strides `8, 16, 32, 64, 128, 256`, at which
   stride will every single load start missing the cache line (biggest jump in ns/load)?
   > *when we hit a chche size limit... at 10s of kbs, 100s of kbs and a few mb mark.*
   > **LIVE PROOF (the awesome 2-concept split!):**
   > - **Capacity cliffs** = pointer-chase sizes (`32K`/`64K`, `128K`/`256K`, `1M`).
   > - **Cache-line size** = stride knee at **`64 B`!!** `cpu0`: `1..8 B` flat (`1.7–2.1 ns`) ->
   >   `16 B` (`2.64`) -> `32 B` (`5.18`) -> **`64 B` (`10.01 ns`!)** -> flattens at `128–256 B`
   >   (`11.0–11.8 ns`). `cpu7`: `1..8 B` flat (`1.03–1.07 ns`) -> `32 B` (`2.74`) -> **`64 B`
   >   (`5.15 ns`!)**. Once stride hits `64 B`, 100% of loads miss the line!
3. Roughly how many **times slower** will **DRAM (`64 MiB`)** pointer chasing be compared to **L1d
   (`8 KiB`)**? (`2x`, `10x`, or `30x–100x`?)
   > *30X or more*
   > **LIVE PROOF — 100% BULLSEYE!** `cpu0`: `162.87 / 1.67` = **`97.5x`**, `cpu7`: `166.07 / 1.74`
   > = **`95.4x`!!** *(Bonus: `/sys/.../cache/index*/size` was blank on `4.14` — so we measured
   > every single number pure from physics!)*

---

## Current Experiment — Lab 5.5 (`sweetalloc.c` — Build `malloc()` / `free()` From Scratch!) `[SAFE-RAM]`

### (a) Real-World Problem & Context FIRST — What Happens When You Call `malloc(37)`?
You already proved in Lab 5.1 that Linux's **`mmap()`** ONLY hands out whole **`4,096-byte`** pages!
Wait: if your C program calls `malloc(16)` ten thousand times, asking the kernel for `10,000`
separate `4 KiB` pages would burn **`40 MiB`** just to store **`160 KiB`** — AND cost `10,000`
slow `svc #0` traps!

That's why **every C library (`musl`, `glibc`, `jemalloc`, `scudo`)** — AND the **Linux kernel's
`SLUB` allocator** (`kmalloc`!) — sits *between* your code and `mmap()`/buddy pages:
- Ask the kernel for **big chunks** (e.g. `1 MiB` arena via `mmap()` — zero `libc` malloc!).
- **Slice, track, reuse, split, and merge (`coalesce`)** tiny allocations purely in **user space**
  (`EL0`, zero syscalls!).

### (b) Plain Step-by-Step Walkthrough — The 4 Stages of `sweetalloc.c`!
1. **Stage 1 — Bump allocator:** just keep `offset += align16(size)`. Blazing fast (`O(1)`!),
   **fatal flaw:** `free()` does nothing!
2. **Stage 2 — Intrusive free-list (with splitting & coalescing!):**
   Every chunk hides a tiny **metadata header right *before* the pointer we return to the caller!**
   ```text
     [ struct block_hdr (size, free, next, magic) ][ ... user bytes ... ][ redzone? ]
                                                     ^
                                                     +-- pointer returned by sweet_malloc()!
   ```
   - `sweet_free(ptr)` steps **backward** (`hdr = (struct block_hdr *)ptr - 1` — exact same
     pointer-math trick as `container_of`!).
   - **Splitting:** carving `32 B` out of a `4,096 B` free block leaves a `4,032 B` free remainder!
   - **Coalescing:** when freeing, if the **neighboring** block is also free, **merge them** so
     many small frees don't shatter the arena into useless crumbs (**external fragmentation**)!
3. **Stage 3 — Size-class slab bins + large `mmap` bypass:**
   Tiny hot sizes (`16, 32, 64, 128, 256, 512, 1024, 4096`) get dedicated fast fixed-size free-lists
   (mini **SLUB/jemalloc**!), while huge requests (`> 32 KiB`) go straight to `mmap()`/`munmap()`
   (so `free()` immediately returns big buffers to the OS!).
4. **Stage 4 — Safety guardrails:**
   - **Magic canary / redzone** (`0xDEADBEEF`) right after user bytes -> catches **heap buffer
     overflows**!
   - **Double-free detector:** freeing an already-free block screams loudly instead of silently
     corrupting the free-list!
   - **Poison bytes** on free (`0xFE`) -> catches **use-after-free** bugs immediately!
   *(Also: spin out **`sweetalloc`** as its own clean public GitHub repo once finished!)*

### (c) Prediction Box `[PENDING]` *(Reply with your guesses before coding!)*
1. Suppose we `malloc(100)` twice (`a` and `b`), then `free(a)` and `free(b)`, then call
   **`malloc(180)`**. **Without** coalescing, does `malloc(180)` reuse that `200 B` space or ask
   for brand-new memory?
   > *(your prediction)*
2. In `sweet_malloc(100)`, why MUST the returned pointer stay **16-byte aligned** on ARM64 (even if
   the user asks for `malloc(1)` or `malloc(13)`)?
   > *(your prediction)*
3. If a program calls `free(p)` **twice in a row** on a naive free-list allocator with NO
   double-free check, what breaks inside the free-list — and what happens on the next two
   `malloc()` calls?
   > *(your prediction)*
