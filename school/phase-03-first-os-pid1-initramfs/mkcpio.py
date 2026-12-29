#!/usr/bin/env python3
"""
Lab 3.1 — Pure-Python CPIO `newc` ("070701") initramfs builder for SweetOS!

Builds:
  - initramfs.cpio     (raw archive — inspect with `cpio -tv < initramfs.cpio`)
  - initramfs.cpio.gz  (gzip -9 compressed — ready for `mkbootimg --ramdisk`)

Usage:
  python3 mkcpio.py init_v1
"""
import gzip
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent

S_IFDIR = 0o040000
S_IFREG = 0o100000


def pad4_zeros(length: int) -> bytes:
    """Return 0..3 zero bytes needed to round `length` UP to a multiple of 4."""
    # TODO 1: compute how many bytes (0..3) are needed so (length + pad) % 4 == 0.
    # Hint: (-length) % 4  (or (4 - (length % 4)) % 4)
    pad = (-length) % 4
    return b"\00" * pad


def make_entry(
    name: str,
    data: bytes,
    mode: int,
    ino: int,
    nlink: int,
    rdevmajor: int = 0,
    rdevminor: int = 0,
) -> bytes:
    """Encode ONE cpio `newc` entry: 110-byte header + name\0 + pad + data + pad."""
    # Relative path only (NO leading slash!), UTF-8/ASCII bytes + trailing NUL byte.
    name_bytes = name.lstrip("/").encode("ascii") + b"\x00"
    namesize = len(name_bytes)
    filesize = len(data)

    # TODO 2: build the 110-byte ASCII header starting with "070701" followed by
    # 13 uppercase 8-hex-digit fields (f"{val:08X}") in EXACT order:
    #   ino, mode, uid(0), gid(0), nlink, mtime(0), filesize,
    #   devmajor(0), devminor(0), rdevmajor, rdevminor, namesize, check(0)
    header = b"070701" + f"{ino:08X}".encode()  + f"{mode:08X}".encode()  + f"{0:08X}".encode()  + f"{0:08X}".encode()   + f"{nlink:08X}".encode()   + f"{0:08X}".encode()   + f"{filesize:08X}".encode()   + f"{0:08X}".encode()   + f"{0:08X}".encode()   + f"{rdevmajor:08X}".encode()   + f"{rdevminor:08X}".encode()   + f"{namesize:08X}".encode()   + f"{0:08X}".encode()  

    # Safety check so a typo crashes loudly right here instead of at boot!
    assert len(header) == 110, f"header must be 110 bytes, got {len(header)}"

    # TODO 3: assemble header + name_bytes + pad4_zeros(110 + namesize) + data + pad4_zeros(filesize)
    return header + name_bytes + pad4_zeros(110 + namesize) + data + pad4_zeros(filesize)

#.encode() 
def build_initramfs(init_bin: Path) -> bytes:
    """Pack /dev, /proc, /sys, /tmp, /init, and the final TRAILER!!! sentinel."""
    out = bytearray()
    ino = 1

    # TODO 4: add the 4 empty mount-point directories: "dev", "proc", "sys", "tmp"
    #         using mode = S_IFDIR | 0o755, data = b"", nlink = 2 (increment `ino` each time!)
    for d in ("dev", "proc", "sys", "tmp"):
        out.extend(make_entry(d, b"", S_IFDIR | 0o755, ino, 2))
        ino+=1


    # TODO 5: read `init_bin.read_bytes()` and add it as "init"
    #         using mode = S_IFREG | 0o755, nlink = 1 (increment `ino`!)
    init_data = init_bin.read_bytes()
    out.extend(make_entry("init", init_data, S_IFREG | 0o755, ino, 1))
    ino += 1

    # TODO 6: append the sentinel entry named "TRAILER!!!"
    #         (ino=0, mode=0, data=b"", nlink=1)
    out.extend(make_entry("TRAILER!!!", b"", 0, 0, 1))


    # TODO 7: pad the ENTIRE `out` byte stream with b"\x00" up to a multiple of 512 bytes!
    #         Hint: rem = len(out) % 512; if rem: out += b"\x00" * (512 - rem)
    rem = len(out) % 512
    if rem:
        out += b"\0" * (512 - rem)

    return bytes(out)


def main() -> None:
    if len(sys.argv) != 2:
        print(f"Usage: {sys.argv[0]} <path-to-init-binary>", file=sys.stderr)
        sys.exit(1)

    init_bin = Path(sys.argv[1])
    archive = build_initramfs(init_bin)
    cpio_path = HERE / "initramfs.cpio"
    gz_path = HERE / "initramfs.cpio.gz"

    cpio_path.write_bytes(archive)
    gz_path.write_bytes(gzip.compress(archive, compresslevel=9))

    print(f"Wrote {cpio_path.name}: {len(archive):,} bytes")
    print(f"Wrote {gz_path.name}: {gz_path.stat().st_size:,} bytes")


if __name__ == "__main__":
    main()
