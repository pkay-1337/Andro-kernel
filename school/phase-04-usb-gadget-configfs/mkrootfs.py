#!/usr/bin/env python3
"""
Lab 4.4 — Pack PEAK OS PID 1 (sweetsh) + static ARM64 BusyBox 1.37.0 into initramfs.cpio.gz!

Adds:
  - /init         (PEAK OS PID 1 — still owns boot, USB configfs, :1337, bootloader!)
  - /bin/busybox  (1.4 MiB static musl ARM64 BusyBox!)
  - /bin/sh       -> symlink -> /bin/busybox (demonstrates the argv[0] multi-call trick!)
  - /bin/ls       -> symlink -> /bin/busybox (delete it and /bin/busybox ls still works!)
  - /bin, /sbin, /usr/bin, /usr/sbin, /dev, /proc, /sys, /tmp, /etc, /root
"""
import gzip
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent

S_IFDIR = 0o040000
S_IFREG = 0o100000
S_IFLNK = 0o120000


def pad4_zeros(length: int) -> bytes:
    return b"\x00" * ((4 - (length % 4)) % 4)


def make_entry(name: str, data: bytes, mode: int, ino: int, nlink: int) -> bytes:
    name_bytes = name.lstrip("/").encode("ascii") + b"\x00"
    namesize = len(name_bytes)
    filesize = len(data)
    header = (
        f"070701{ino:08X}{mode:08X}{0:08X}{0:08X}{nlink:08X}{0:08X}"
        f"{filesize:08X}{0:08X}{0:08X}{0:08X}{0:08X}{namesize:08X}{0:08X}"
    ).encode("ascii")
    assert len(header) == 110
    return header + name_bytes + pad4_zeros(110 + namesize) + data + pad4_zeros(filesize)


def main() -> None:
    init_bin = HERE / "sweetsh"
    busybox_bin = HERE / "busybox-src" / "busybox"
    if not init_bin.is_file() or not busybox_bin.is_file():
        print("Need ./sweetsh and ./busybox-src/busybox!", file=sys.stderr)
        sys.exit(1)

    out = bytearray()
    ino = 1
    for d in ("dev", "proc", "sys", "tmp", "etc", "root", "bin", "sbin", "usr", "usr/bin", "usr/sbin"):
        out.extend(make_entry(d, b"", S_IFDIR | 0o755, ino, 2))
        ino += 1

    out.extend(make_entry("init", init_bin.read_bytes(), S_IFREG | 0o755, ino, 1))
    ino += 1

    out.extend(make_entry("bin/busybox", busybox_bin.read_bytes(), S_IFREG | 0o755, ino, 1))
    ino += 1

    hid_party_bin = HERE / "hid_party"
    if hid_party_bin.is_file():
        out.extend(make_entry("bin/hid_party", hid_party_bin.read_bytes(), S_IFREG | 0o755, ino, 1))
        ino += 1

    # Add a starter set of BusyBox symlinks (all run via argv[0] trick!)
    for app in ("sh", "ls", "cat", "vi", "top", "ps", "mount", "umount",
                "mkdir", "rm", "cp", "mv", "ln", "ip", "nc", "grep",
                "head", "tail", "wc", "hexdump", "dmesg", "chmod", "sleep", "echo"):
        out.extend(make_entry(f"bin/{app}", b"busybox", S_IFLNK | 0o777, ino, 1))
        ino += 1

    out.extend(make_entry("TRAILER!!!", b"", 0, 0, 1))
    rem = len(out) % 512
    if rem:
        out.extend(b"\x00" * (512 - rem))

    cpio_path = HERE / "initramfs-bb.cpio"
    gz_path = HERE / "initramfs-bb.cpio.gz"
    cpio_path.write_bytes(out)
    gz_path.write_bytes(gzip.compress(out, compresslevel=9))
    print(f"Wrote {cpio_path.name}: {len(out):,} bytes")
    print(f"Wrote {gz_path.name}: {gz_path.stat().st_size:,} bytes")


if __name__ == "__main__":
    main()
