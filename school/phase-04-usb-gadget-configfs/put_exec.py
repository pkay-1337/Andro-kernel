#!/usr/bin/env python3
"""
Lab 4.2 Stretch — Upload & execute ARM64 binaries straight into PEAK OS RAM (< 1s)!

Usage:
  python3 put_exec.py lazy_mmap
  python3 put_exec.py lazy_mmap --oom
  python3 put_exec.py lazy_mmap -- --oom
  python3 put_exec.py devscan --no-exec
"""
import codecs
import shlex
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


def stream_until(sock: socket.socket, marker: bytes) -> None:
    """Print socket output live until `marker` arrives (handles UTF-8 splits cleanly)."""
    dec = codecs.getincrementaldecoder("utf-8")("replace")
    pending = ""
    mark_s = marker.decode("ascii")
    while True:
        chunk = sock.recv(4096)
        if not chunk:
            if pending:
                print(pending, end="", flush=True)
            break
        pending += dec.decode(chunk)
        idx = pending.find(mark_s)
        if idx != -1:
            print(pending[:idx], end="", flush=True)
            break
        # Hold back just enough chars in case `marker` spans two recv() calls.
        safe = len(pending) - (len(mark_s) - 1)
        if safe > 0:
            print(pending[:safe], end="", flush=True)
            pending = pending[safe:]


def parse_args(argv: list[str]) -> tuple[Path, bool, list[str]]:
    if len(argv) < 2:
        print(f"Usage: {argv[0]} <arm64-binary> [--no-exec] [-- <args...>]", file=sys.stderr)
        sys.exit(1)
    local = Path(argv[1])
    rest = argv[2:]
    if "--" in rest:
        sep = rest.index("--")
        flags, prog_args = rest[:sep], rest[sep + 1:]
    else:
        flags = [a for a in rest if a == "--no-exec"]
        prog_args = [a for a in rest if a != "--no-exec"]
    return local, ("--no-exec" not in flags), prog_args


def main() -> None:
    local, run_it, prog_args = parse_args(sys.argv)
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
            s.settimeout(120)
            if prog_args:
                cmdline = " ".join([shlex.quote(remote), *(shlex.quote(a) for a in prog_args)])
                print(f"\n--- sh: {cmdline} ---", flush=True)
                s.sendall(b"sh\n")
                s.sendall(f"{cmdline}; echo \"[sh rc=$?]\"\nexit\n".encode("utf-8"))
                stream_until(s, b"peakos> ")
            else:
                print(f"\n--- exec {remote} ---", flush=True)
                s.sendall(f"exec {remote}\n".encode("ascii"))
                stream_until(s, b"peakos> ")

        s.sendall(b"quit\n")


if __name__ == "__main__":
    main()
