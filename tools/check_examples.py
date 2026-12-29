#!/usr/bin/env python3
"""Verify O2NX-Cheats example profiles, cave bounds, and Ounce2NX overlap."""

import argparse
import pathlib
import re
import sys

CAVE_MIN = 0x0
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
    totals = {}
    section = None
    level = None
    for lineno, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        if s.startswith("[") and s.endswith("]"):
            section = s[1:-1]
            level = None
            continue
        if re.match(r"^level\s*=", s):
            level = s.split("=", 1)[1].strip()
            continue
        m = LINE_RE.match(s)
        if not m:
            continue
        kind, val = m.groups()
        toks = val.split()
        if not toks or "+" not in toks[0]:
            continue
        mod, off_s = toks[0].split("+", 1)
        off = int(off_s, 0)
        words = []
        if kind == "code":
            for tok in toks[1:]:
                if tok.startswith(("#", ";")):
                    break
                words.append(tok)
            if mod != "cave" or not 1 <= len(words) <= 16:
                errors.append(f"{path}:{lineno}: invalid code span")
        counts = totals.setdefault(section, {}).setdefault(level, [0, 0])
        counts[0] += kind == "patch"
        counts[1] += sum(tok.startswith(("b:", "bl:")) for tok in words)
        for index in range(len(words) if kind == "code" else 1):
            addr = off + 4 * index
            if mod == "cave" and not (CAVE_MIN <= addr < CAVE_MAX):
                errors.append(f"{path}:{lineno}: cave+0x{addr:x} outside [0x0, 0x4000)")
            key = (mod, addr)
            # Levels of one entry are mutually exclusive.
            owners = seen.setdefault(key, {})
            if any(owner != section for owner in owners) or level in owners.get(section, set()):
                errors.append(f"{path}:{lineno}: internal overlap on {mod}+0x{addr:x}")
            owners.setdefault(section, set()).add(level)

    for index, (name, limit) in enumerate((("patch lines", 512), ("code branches", 128))):
        maximum = sum(max(c[index] for c in levels.values()) for levels in totals.values())
        if maximum > limit:
            errors.append(f"{path}: {maximum} {name} exceeds {limit}")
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

    zh_ini = repo / "lang" / "O2NX-Cheats" / "zh-Hans.ini"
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
        cp, _ = check_example(example, errors)
        game_slug = example.parent.name
        if o2n_root is not None and game_slug in GAME_DIR_MAP:
            gdir = o2n_root / "games" / GAME_DIR_MAP[game_slug]
            if gdir.is_dir():
                gp = set()
                for ini_path in sorted(gdir.rglob("*.ini")):
                    if ini_path.name == "local.ini":
                        continue
                    tp, _ = parse_addresses(ini_path.read_text(encoding="utf-8-sig"))
                    gp |= tp
                for mod, addr in sorted(gp & cp):
                    if mod == "cave":
                        continue
                    errors.append(
                        f"{example}: patch conflict with Ounce2NX {gdir.name} at {mod}+0x{addr:x}"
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
