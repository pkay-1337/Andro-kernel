import struct
from pathlib import Path

EHDR_FMT = "<16sHHIQQQIHHHHHH"   # 64 bytes, little-endian (same as C struct Elf64_Ehdr!)
PHDR_FMT = "<IIQQQQQQ"         # 56 bytes (we'll use this in Stage 2!)

folder = Path(__file__).parent
for p in sorted(folder.iterdir()):
    if not p.is_file():
        continue
    data = p.read_bytes()
    if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != 2:
        continue

    e_ident, e_type, e_machine, e_version, e_entry, e_phoff, e_shoff, \
        e_flags, e_ehsize, e_phentsize, e_phnum, e_shentsize, e_shnum, \
        e_shstrndx = struct.unpack_from(EHDR_FMT, data, 0)

    print(f"{p.name:15} size={len(data):6}  type={e_type}  mach={e_machine:3}  entry=0x{e_entry:x}  phnum={e_phnum}")
    filesz_sum = 0
    memsz_sum = 0
    has_interp = False
    if e_phentsize == 56 and e_phoff + e_phnum * 56 <= len(data):
        for i in range(e_phnum):
            p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align = \
                struct.unpack_from(PHDR_FMT, data, e_phoff + i * e_phentsize)
            if p_type == 1:          # PT_LOAD
                filesz_sum += p_filesz
                memsz_sum += p_memsz
            elif p_type == 3:        # PT_INTERP
                has_interp = True

            bss = memsz_sum - filesz_sum
            print(f"{p.name:15} size={len(data):6}  type={e_type}  mach={e_machine:3}  "
                  f"entry=0x{e_entry:<7x}  filesz={filesz_sum:5}  memsz={memsz_sum:5}  "
              f"bss={bss:4}  {'DYN' if has_interp else 'STATIC'}")

