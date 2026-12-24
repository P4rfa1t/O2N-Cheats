#!/usr/bin/env python3
"""Verify O2N-Cheats example profiles, cave partitioning, and Ounce2NX overlap."""

import argparse
import pathlib
import re
import sys

CAVE_MIN = 0x2000
CAVE_MAX = 0x4000

GAME_DIR_MAP = {
    "donkey-kong-bananza": "bananza",
    "fire-emblem-fortune-s-weave": "fire-emblem-fortune-s-weave",
    "persona-3-reload": "persona-3-reload",
}

LINE_RE = re.compile(r"^(patch|code|probe|game_log|present_gate|scene_size)\s*=\s*(.*)$")


def check_text_format(path: pathlib.Path, errors: list[str]) -> str:
    raw = path.read_bytes()
    if raw.startswith(b"\xef\xbb\xbf"):
        errors.append(f"{path}: unexpected UTF-8 BOM")
    if b"\r" in raw:
        errors.append(f"{path}: CRLF line endings")
    if not raw.endswith(b"\n") or raw.endswith(b"\n\n"):
        errors.append(f"{path}: must end with a single LF")
    text = raw.decode("utf-8")
    for lineno, line in enumerate(text.splitlines(), 1):
        if line.endswith((" ", "\t")):
            errors.append(f"{path}:{lineno}: trailing whitespace")
    return text


def parse_addresses(text: str):
    patches = set()
    caves = set()
    for line in text.splitlines():
        s = line.strip()
        if not s or s.startswith("#") or s.startswith(";"):
            continue
        m = LINE_RE.match(s)
        if not m:
            continue
        kind, val = m.group(1), m.group(2)
        if val.startswith("@"):
            parts = val.split(None, 1)
            val = parts[1] if len(parts) > 1 else ""
        toks = val.split()
        if not toks or "+" not in toks[0]:
            continue
        mod, off_s = toks[0].split("+", 1)
        off = int(off_s, 0)
        if kind == "code":
            nwords = 0
            for tok in toks[1:]:
                if tok.startswith("#") or tok.startswith(";"):
                    break
                caves.add((mod, off + 4 * nwords))
                nwords += 1
        else:
            patches.add((mod, off))
    return patches, caves


def check_example(path: pathlib.Path, errors: list[str]):
    text = check_text_format(path, errors)
    seen = {}
    section = None
    for lineno, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        if not s or s.startswith("#") or s.startswith(";"):
            continue
        if s.startswith("[") and s.endswith("]"):
            section = s[1:-1]
            continue
        m = LINE_RE.match(s)
        if not m:
            continue
        kind, val = m.group(1), m.group(2)
        toks = val.split()
        if not toks or "+" not in toks[0]:
            continue
        mod, off_s = toks[0].split("+", 1)
        off = int(off_s, 0)
        if kind == "code":
            nwords = 0
            for tok in toks[1:]:
                if tok.startswith("#") or tok.startswith(";"):
                    break
                addr = off + 4 * nwords
                if mod == "cave" and not (CAVE_MIN <= addr < CAVE_MAX):
                    errors.append(
                        f"{path}:{lineno}: cave+0x{addr:x} outside reserved "
                        f"cheat range [0x{CAVE_MIN:x}, 0x{CAVE_MAX:x})"
                    )
                key = (mod, addr)
                if key in seen and seen[key][0] != section:
                    errors.append(
                        f"{path}:{lineno}: internal overlap on {mod}+0x{addr:x} "
                        f"between [{seen[key][0]}] and [{section}]"
                    )
                seen[key] = (section, lineno)
                nwords += 1
        else:
            key = (mod, off)
            if key in seen and seen[key][0] != section:
                errors.append(
                    f"{path}:{lineno}: internal overlap on {mod}+0x{off:x} "
                    f"between [{seen[key][0]}] and [{section}]"
                )
            seen[key] = (section, lineno)
    return parse_addresses(text)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--ounce2nx",
        type=pathlib.Path,
        default=None,
        help="Optional path to Ounce2NX repo for cross-config conflict checks",
    )
    args = parser.parse_args()

    repo = pathlib.Path(__file__).resolve().parent.parent
    errors: list[str] = []

    zh_ini = repo / "lang" / "O2N-Cheats" / "zh-Hans.ini"
    if zh_ini.is_file():
        check_text_format(zh_ini, errors)

    o2n_root = args.ounce2nx
    if o2n_root is None:
        sibling = repo.parent / "Ounce2NX"
        if (sibling / "games").is_dir():
            o2n_root = sibling

    examples = sorted((repo / "examples").glob("*/cheats.ini"))
    if not examples:
        errors.append("no examples/*/cheats.ini found")

    checked_cross = 0
    for example in examples:
        cp, cc = check_example(example, errors)
        game_slug = example.parent.name
        if o2n_root is not None and game_slug in GAME_DIR_MAP:
            gdir = o2n_root / "games" / GAME_DIR_MAP[game_slug]
            if gdir.is_dir():
                gp, gc = set(), set()
                for ini_path in sorted(gdir.rglob("*.ini")):
                    if ini_path.name == "local.ini":
                        continue
                    tp, tc = parse_addresses(ini_path.read_text(encoding="utf-8"))
                    gp |= tp
                    gc |= tc
                for mod, addr in sorted(gp & cp):
                    errors.append(
                        f"{example}: patch conflict with Ounce2NX {gdir.name} at {mod}+0x{addr:x}"
                    )
                for mod, addr in sorted(gc & cc):
                    errors.append(
                        f"{example}: cave conflict with Ounce2NX {gdir.name} at {mod}+0x{addr:x}"
                    )
                checked_cross += 1

    if errors:
        for err in errors:
            print(f"ERROR: {err}", file=sys.stderr)
        return 1

    print(
        f"check_examples: {len(examples)} example(s) ok"
        + (f", {checked_cross} cross-checked against Ounce2NX" if checked_cross else "")
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
