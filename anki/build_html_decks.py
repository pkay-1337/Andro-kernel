#!/usr/bin/env python3
"""Convert plain Markdown TSV Anki decks into clean HTML TSV decks.

Usage:
    python3 anki/build_html_decks.py

Generates *_html.tsv alongside each source *.tsv file so the plain source
stays easy to read and diff in git while AnkiDroid renders crisp monospace
code chips, bold highlights, and readable line breaks (Light + Dark mode!).
"""
import html
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
DECKS = ["sweetos_cards.tsv", "c_tricky_cards.tsv", "arm64_asm_cards.tsv"]

CODE_STYLE = (
    "font-family:monospace;font-size:0.95em;"
    "background:rgba(128,128,128,0.20);"
    "padding:1px 4px;border-radius:4px;"
)


def md_to_html(text: str) -> str:
    # 1. Escape raw &, <, > FIRST so C snippets like (-1 < 1u) never break!
    s = html.escape(text, quote=False)

    # 2. Extract `code` spans into placeholders so bold/italic won't touch inside code
    codes: list[str] = []

    def stash_code(m: re.Match[str]) -> str:
        idx = len(codes)
        codes.append(f'<code style="{CODE_STYLE}">{m.group(1)}</code>')
        return f"\x00CODE{idx}\x00"

    s = re.sub(r"`([^`]+)`", stash_code, s)

    # 3. Bold **...** then italic *...*
    s = re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", s)
    s = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"<i>\1</i>", s)

    # 4. Gentle line breaks before numbered list items like " 2) " or " 3) "
    s = re.sub(r"\s+([2-9]\)\s)", r"<br>\1", s)
    s = s.replace("1) ", "<br>1) ", 1) if "<br>2) " in s else s
    s = s.removeprefix("<br>")

    # 5. Restore code spans
    for idx, tag in enumerate(codes):
        s = s.replace(f"\x00CODE{idx}\x00", tag)

    return s


def convert_deck(filename: str) -> None:
    src = HERE / filename
    dst = HERE / filename.replace(".tsv", "_html.tsv")
    out_lines: list[str] = []

    for lineno, raw in enumerate(src.read_text().splitlines(), 1):
        if not raw.strip():
            continue
        cols = raw.split("\t")
        if len(cols) != 3:
            raise ValueError(f"{filename}:{lineno}: expected 3 TSV cols, got {len(cols)}")
        front, back, tags = cols
        hf = md_to_html(front)
        hb = md_to_html(back)
        # Sanity checks: balanced tags, no literal tabs/newlines
        for piece in (hf, hb):
            assert "\t" not in piece and "\n" not in piece
            assert piece.count("<code ") == piece.count("</code>"), f"{filename}:{lineno}: unbalanced code"
            assert piece.count("<b>") == piece.count("</b>"), f"{filename}:{lineno}: unbalanced b"
            assert piece.count("<i>") == piece.count("</i>"), f"{filename}:{lineno}: unbalanced i"
        out_lines.append(f"{hf}\t{hb}\t{tags}")

    dst.write_text("\n".join(out_lines) + "\n")
    print(f"OK: {dst.name} ({len(out_lines)} cards)")


if __name__ == "__main__":
    for d in DECKS:
        convert_deck(d)
