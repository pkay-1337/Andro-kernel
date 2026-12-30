#!/usr/bin/env python3
"""
Lab 4.2 Stretch — Upload & execute ARM64 binaries straight into PEAK OS RAM (< 1s)!

Usage:
  python3 put_exec.py ../phase-03-first-os-pid1-initramfs/sysinfo_probe
  python3 put_exec.py ../phase-03-first-os-pid1-initramfs/devscan --no-exec
"""
import socket
import sys
from pathlib import Path

HOST = "10.0.0.1"
PORT = 1337


def recv_until(sock: socket.socket, marker: bytes) -> bytes:
    buf = bytearray()
    while marker not in buf:
        chunk = sock.recv(4096)
        if not chunk:
            break
        buf.extend(chunk)
    return bytes(buf)


def main() -> None:
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <arm64-binary> [--no-exec]", file=sys.stderr)
        sys.exit(1)

    local = Path(sys.argv[1])
    run_it = "--no-exec" not in sys.argv[2:]
    data = local.read_bytes()
    remote = f"/tmp/{local.name}"

    with socket.create_connection((HOST, PORT), timeout=5) as s:
        s.settimeout(15)
        recv_until(s, b"peakos> ")

        s.sendall(f"put {remote} {len(data)}\n".encode("ascii"))
        resp = recv_until(s, b"\n")
        print(resp.decode("utf-8", "replace").strip())
        if not resp.startswith(b"READY"):
            sys.exit(1)

        s.sendall(data)
        ok = recv_until(s, b"peakos> ")
        print(ok.decode("utf-8", "replace").replace("peakos> ", "").strip())

        if run_it:
            print(f"\n--- exec {remote} ---")
            s.sendall(f"exec {remote}\n".encode("ascii"))
            out = recv_until(s, b"peakos> ")
            print(out.decode("utf-8", "replace").removesuffix("peakos> "), end="")

        s.sendall(b"quit\n")


if __name__ == "__main__":
    main()
