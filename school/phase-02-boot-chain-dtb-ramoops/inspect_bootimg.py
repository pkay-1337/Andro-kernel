#!/usr/bin/env python3
"""
Lab 2.1 — Android boot.img Header v2 Inspector & Extractor
Reads school/phase-00-lab-setup/backups/boot.img (READ-ONLY!) and extracts
kernel, ramdisk.cpio.gz, and dtb.img into ./ref/.

Verify after running:
  file ref/kernel ref/ramdisk.cpio.gz ref/dtb.img
  zcat ref/kernel | head -c 64 | od -Ax -tx1z
"""
import struct
from pathlib import Path

HDR_FMT = "<8s10I16s512s32s1024sIQIIQ"   # Verified: 1,660 bytes, little-endian!

HERE = Path(__file__).resolve().parent
BOOT_IMG = HERE.parent / "phase-00-lab-setup" / "backups" / "boot.img"
OUT_DIR = HERE / "ref"


def align_up(n: int, page: int) -> int:
    """Round byte size `n` UP to the next multiple of `page` (power of 2!)."""
    # TODO 1: exact same formula as ALIGN_UP in Phase 1B bitops.h!
    return (n + page -1) & ~(page - 1)




def decode_os_version(v: int) -> tuple[int, int, int, int, int]:
    """
    Unpack Android os_version (32-bit int):
      Bits 31..25 (7b) = major (A)
      Bits 24..18 (7b) = minor (B)
      Bits 17..11 (7b) = patch (C)
      Bits 10..4  (7b) = year - 2000 (add 2000!)
      Bits  3..0  (4b) = month (M)
    Returns (major, minor, patch, year, month).
    """
    # TODO 2: use (v >> shift) & ((1 << width) - 1) for each field!

    month = (v >> 0 ) & ((1 << 4) -1 )
    year = ((v >> 4 ) & ((1 << 7) -1 )) + 2000
    patch = (v >> 11 ) & ((1 << 7) -1 )
    minor = (v >> 18 ) & ((1 << 7) -1 )
    major = (v >> 25 ) & ((1 << 7) -1 )
    return [major, minor, patch, year, month]

def main() -> None:
    data = BOOT_IMG.read_bytes()
    print(f"Loaded {BOOT_IMG.name}: {len(data):,} bytes")
    assert struct.calcsize(HDR_FMT) == 1660

    (
        magic,
        kernel_size, kernel_addr,
        ramdisk_size, ramdisk_addr,
        second_size, second_addr,
        tags_addr, page_size, header_version, os_version,
        name, cmdline, id_bytes, extra_cmdline,
        rec_dtbo_size, rec_dtbo_offset, header_size,
        dtb_size, dtb_addr,
    ) = struct.unpack_from(HDR_FMT, data, 0)

    # TODO 3: verify magic == b"ANDROID!" and header_version == 2
    assert magic == b"ANDROID!"
    assert header_version == 2

    # TODO 4: decode & print header fields:
    #   - page_size, header_version, header_size
    #   - os_version (raw hex + decoded A.B.C and YYYY-MM)
    #   - kernel_size / kernel_addr, ramdisk_size / ramdisk_addr, dtb_size / dtb_addr
    #   - cmdline (+ extra_cmdline) decoded as ASCII, stripping trailing '\x00'
    print("page size :",page_size)
    print("header version :",header_version)
    print("header size :",header_size)
    ver = decode_os_version(os_version) 
    print(f"os version : {ver[0]}.{ver[1]}.{ver[2]} {ver[3]}-{ver[4]}")

    print("kernel size :",kernel_size)
    print("kernel address :", hex(kernel_addr))
    print("ramdisk size :",ramdisk_size)
    print("ramdisk address :", hex(ramdisk_addr))
    print("dtb size :", dtb_size)
    print("dtb address :", hex(dtb_addr))
    print("cmd line:",cmdline.rstrip(b"\x00").decode("ascii") + "\t" + extra_cmdline.rstrip(b"\x00").decode("ascii"))

    # TODO 5: walk payload offsets starting right after page 0 (`off = page_size`):
    #   kernel   = data[off : off + kernel_size];   off += align_up(kernel_size, page_size)
    #   ramdisk  = ... (same pattern!)
    #   skip second_size & rec_dtbo_size (advance `off` by align_up(..., page_size))
    #   dtb      = ... (same pattern!)
    # Print each payload's starting file offset (hex), exact size, and end!

    offset = page_size
    kernel = data[offset:offset + kernel_size]
    offset += align_up(kernel_size, page_size)
    ramdisk = data[offset:offset + ramdisk_size]
    offset += align_up(ramdisk_size, page_size)
    offset += align_up(second_size, page_size)
    offset += align_up(rec_dtbo_size, page_size)
    dtb = data[offset: offset+dtb_size]
    offset += align_up(dtb_size, page_size)
    # TODO 6: create OUT_DIR (`OUT_DIR.mkdir(exist_ok=True)`) and write:
    #   OUT_DIR / "kernel"
    #   OUT_DIR / "ramdisk.cpio.gz"
    #   OUT_DIR / "dtb.img"
    # Print how many unused trailing bytes remain inside the 128 MiB boot.img!
    OUT_DIR.mkdir(exist_ok=True)

    with open(OUT_DIR/"kernel", "wb") as file:
        file.write(kernel)
    with open(OUT_DIR/"ramdisk.cpio.gz", "wb") as file:
        file.write(ramdisk)
    with open(OUT_DIR/"dtb.img", "wb") as file:
        file.write(dtb)
    print("Trailing remaining bytes : " , BOOT_IMG.stat().st_size - offset)
if __name__ == "__main__":
    main()
