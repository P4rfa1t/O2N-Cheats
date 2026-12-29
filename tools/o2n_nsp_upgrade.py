#!/usr/bin/env python3
"""
O2NX-Cheats Launcher NSP Upgrader / Wrapper (CLI + GUI)

Rebuilds a ~2.8 MiB Ounce2NX launcher NSP for large (>128 MiB) titles using a
newer `o2n-game.nso` (e.g. with RX page-tail patching support), while keeping
the exact same `title_id` from `game.ini` so existing console saves and SD card
game data remain completely untouched.

Usage (CLI):
  python3 tools/o2n_nsp_upgrade.py \
    --game-ini /path/to/game.ini \
    --nso /path/to/o2n-game.nso \
    --keys /path/to/prod.keys \
    --out /path/to/Output.nsp

Usage (GUI):
  python3 tools/o2n_nsp_upgrade.py --gui
  (or run with no arguments)
"""

import argparse
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
NPDM_TEMPLATE = os.path.join(SCRIPT_DIR, "game.npdm.json")

# NACP layout constants (libnx NacpStruct)
NACP_LANG_ENTRY_SIZE = 0x300
NACP_LANG_COUNT = 16
NACP_SUPPORTED_LANG = 0x302C
NACP_ALL_LANGUAGES = 0x0000FFFF
NACP_PRESENCE_GROUP = 0x3038
NACP_ADDON_BASE = 0x3070
NACP_SAVE_OWNER = 0x3078
NACP_USER_SAVE = 0x3080
NACP_USER_JOURNAL = 0x3088
NACP_USER_SAVE_MAX = 0x3148
NACP_USER_JOURNAL_MAX = 0x3150


def parse_game_ini(path: str) -> dict:
    """Extract name, title_id, and optional author/display_version/save sizes from game.ini."""
    info = {}
    with open(path, "r", encoding="utf-8-sig", errors="replace") as f:
        for raw in f:
            line = raw.strip()
            if not line or line.startswith("#") or line.startswith(";") or "=" not in line:
                continue
            k, v = line.split("=", 1)
            k = k.strip()
            v = v.strip()
            if k in (
                "name", "folder", "title_id", "author", "display_version",
                "save_size", "save_journal_size", "save_size_max", "save_journal_size_max",
                "gpu_mapped_buffers",
            ) and k not in info:
                info[k] = v
    return info


def find_tool(name: str, tools_dir: str | None = None) -> str:
    """Locate hacbrewpack / npdmtool / nacptool across --tools-dir, sibling dirs, and PATH."""
    exts = (".exe", "") if os.name == "nt" else ("",)
    search_dirs = []
    if tools_dir:
        search_dirs.append(tools_dir)
    search_dirs.extend([
        SCRIPT_DIR,
        os.path.join(SCRIPT_DIR, "bin"),
        os.path.join(os.path.dirname(SCRIPT_DIR), "external", "bin"),
    ])
    for d in search_dirs:
        for ext in exts:
            cand = os.path.join(d, name + ext)
            if os.path.isfile(cand):
                return cand
    found = shutil.which(name)
    if found:
        return found
    raise FileNotFoundError(
        f"Required tool '{name}' not found. Put hacbrewpack, npdmtool, and nacptool in "
        f"--tools-dir, tools/bin/, or PATH."
    )


def filter_keyset_for_hacbrewpack(keys_path: str, tmp_dir: str) -> str:
    """Strip keys that older hacbrewpack warns/fails on while keeping standard title/NCA keys."""
    out_keys = os.path.join(tmp_dir, "prod.keys")
    with open(keys_path, "r", encoding="utf-8", errors="replace") as src, \
         open(out_keys, "w", encoding="utf-8", newline="\n") as dst:
        for line in src:
            s = line.strip()
            if not s or s.startswith("#") or "=" not in s:
                continue
            k = s.split("=", 1)[0].strip()
            if k.startswith(("header_key", "key_area_key_application_", "master_key_", "titlekek_")):
                dst.write(s + "\n")
    return out_keys


def fix_nacp(path: str, tid: int, meta: dict) -> None:
    """Widen SupportedLanguageFlag to 0xFFFF, fill empty language slots, and preserve save fields."""
    with open(path, "rb") as f:
        nacp = bytearray(f.read())
    if len(nacp) < 0x4000:
        raise ValueError(f"control.nacp too small ({len(nacp)} bytes)")

    # Copy slot 0 title/publisher into any empty language slots
    slot0 = bytes(nacp[0:NACP_LANG_ENTRY_SIZE])
    for i in range(1, NACP_LANG_COUNT):
        off = i * NACP_LANG_ENTRY_SIZE
        if nacp[off] == 0:
            nacp[off:off + NACP_LANG_ENTRY_SIZE] = slot0

    struct.pack_into("<I", nacp, NACP_SUPPORTED_LANG, NACP_ALL_LANGUAGES)
    struct.pack_into("<Q", nacp, NACP_PRESENCE_GROUP, tid)
    struct.pack_into("<Q", nacp, NACP_ADDON_BASE, (tid & ~0xFFF) | 0x1000)
    struct.pack_into("<Q", nacp, NACP_SAVE_OWNER, tid)

    for key, off in (
        ("save_size", NACP_USER_SAVE),
        ("save_journal_size", NACP_USER_JOURNAL),
        ("save_size_max", NACP_USER_SAVE_MAX),
        ("save_journal_size_max", NACP_USER_JOURNAL_MAX),
    ):
        if key in meta:
            val = int(meta[key], 0)
            if val > 0:
                struct.pack_into("<Q", nacp, off, val)

    with open(path, "wb") as f:
        f.write(nacp)


def build_nsp(
    *,
    name: str,
    tid: int,
    nso_path: str,
    keys_path: str,
    out_path: str,
    icon_path: str | None = None,
    tools_dir: str | None = None,
    meta: dict | None = None,
    log=print,
) -> str:
    meta = meta or {}
    if not os.path.isfile(nso_path):
        raise FileNotFoundError(f"Runtime NSO not found: {nso_path}")
    if not os.path.isfile(keys_path):
        raise FileNotFoundError(f"Keyset not found: {keys_path}")
    if not os.path.isfile(NPDM_TEMPLATE):
        raise FileNotFoundError(f"NPDM template missing: {NPDM_TEMPLATE}")

    npdmtool = find_tool("npdmtool", tools_dir)
    nacptool = find_tool("nacptool", tools_dir)
    hacbrewpack = find_tool("hacbrewpack", tools_dir)

    with tempfile.TemporaryDirectory(prefix="o2n-nsp-upgrade-") as work:
        for sub in ("exefs", "control", "nsp", "tmp", "nca", "backup", "keys"):
            os.makedirs(os.path.join(work, sub), exist_ok=True)

        # 1. Build main.npdm with exact Title ID
        with open(NPDM_TEMPLATE, "r", encoding="utf-8") as f:
            npdm = json.load(f)
        short = re.sub(r"[^A-Za-z0-9._\-]", "", meta.get("folder") or name)[:15] or "o2n-game"
        npdm["name"] = short
        for field in ("program_id", "program_id_range_min", "program_id_range_max"):
            npdm[field] = f"0x{tid:016X}"
        npdm_json = os.path.join(work, "npdm.json")
        with open(npdm_json, "w", encoding="utf-8", newline="\n") as f:
            json.dump(npdm, f, indent=2)

        subprocess.run([npdmtool, npdm_json, os.path.join(work, "exefs", "main.npdm")], check=True)
        shutil.copyfile(nso_path, os.path.join(work, "exefs", "main"))

        # 2. Build control.nacp (+ optional icon)
        author = meta.get("author") or "Ounce2NX"
        dver = meta.get("display_version") or "1.0.0"
        nacp_path = os.path.join(work, "control", "control.nacp")
        subprocess.run(
            [nacptool, "--create", name, author, dver, nacp_path, f"--titleid={tid:016x}"],
            check=True,
        )
        fix_nacp(nacp_path, tid, meta)
        if icon_path:
            if not os.path.isfile(icon_path):
                raise FileNotFoundError(f"Icon not found: {icon_path}")
            shutil.copyfile(icon_path, os.path.join(work, "control", "icon_AmericanEnglish.dat"))

        # 3. Optional RomFS marker (gpu_mapped_buffers)
        romfs_args = ["--noromfs"]
        if meta.get("gpu_mapped_buffers") == "on":
            rdir = os.path.join(work, "romfs")
            os.makedirs(rdir, exist_ok=True)
            with open(os.path.join(rdir, "gpu_mapped_buffers"), "wb") as f:
                f.write(b"on\n")
            romfs_args = ["--romfsdir", rdir]

        # 4. Pack with hacbrewpack
        keyset = filter_keyset_for_hacbrewpack(keys_path, os.path.join(work, "keys"))
        log(f"Packing launcher NSP: {name} (title_id=0x{tid:016x})")
        subprocess.run(
            [
                hacbrewpack,
                "-k", keyset,
                "--titleid", f"{tid:016x}",
                "--exefsdir", os.path.join(work, "exefs"),
                "--controldir", os.path.join(work, "control"),
                *romfs_args,
                "--nologo",
                "--nspdir", os.path.join(work, "nsp"),
                "--tempdir", os.path.join(work, "tmp"),
                "--ncadir", os.path.join(work, "nca"),
                "--backupdir", os.path.join(work, "backup"),
            ],
            check=True,
        )

        made = [n for n in os.listdir(os.path.join(work, "nsp")) if n.endswith(".nsp")]
        if len(made) != 1:
            raise RuntimeError(f"Expected 1 NSP from hacbrewpack, got {len(made)}")
        src_nsp = os.path.join(work, "nsp", made[0])
        os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
        shutil.copyfile(src_nsp, out_path)
        log(f"Done: {out_path} ({os.path.getsize(out_path):,} bytes)")
        return out_path


def run_gui() -> None:
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    root = tk.Tk()
    root.title("O2NX-Cheats Launcher NSP Upgrader")
    root.geometry("680x360")
    frm = ttk.Frame(root, padding=14)
    frm.pack(fill="both", expand=True)

    vars_map = {
        "ini": tk.StringVar(),
        "nso": tk.StringVar(),
        "keys": tk.StringVar(value=os.environ.get("O2N_KEYS", "")),
        "icon": tk.StringVar(),
        "tools": tk.StringVar(),
        "out": tk.StringVar(),
    }

    def add_row(row, label, key, mode="file", filetypes=(("All files", "*.*"),)):
        ttk.Label(frm, text=label).grid(row=row, column=0, sticky="w", pady=4)
        ttk.Entry(frm, textvariable=vars_map[key], width=54).grid(row=row, column=1, sticky="ew", padx=6)

        def browse():
            if mode == "dir":
                p = filedialog.askdirectory()
            elif mode == "save":
                p = filedialog.asksaveasfilename(defaultextension=".nsp", filetypes=[("Switch NSP", "*.nsp")])
            else:
                p = filedialog.askopenfilename(filetypes=filetypes)
            if p:
                vars_map[key].set(p)
                if key == "ini" and not vars_map["out"].get():
                    meta = parse_game_ini(p)
                    gname = re.sub(r'[<>:"/\\|?*]', "_", meta.get("name", "Ounce2NX-Game"))
                    vars_map["out"].set(os.path.join(os.path.dirname(p), f"{gname} (upgraded).nsp"))

        ttk.Button(frm, text="Browse...", command=browse).grid(row=row, column=2)

    frm.columnconfigure(1, weight=1)
    add_row(0, "game.ini (Title ID):", "ini", filetypes=[("game.ini", "*.ini"), ("All", "*.*")])
    add_row(1, "New o2n-game.nso:", "nso", filetypes=[("NSO", "*.nso"), ("All", "*.*")])
    add_row(2, "prod.keys:", "keys", filetypes=[("Keys", "*.keys"), ("All", "*.*")])
    add_row(3, "Icon (optional JPG):", "icon", filetypes=[("JPEG", "*.jpg;*.jpeg"), ("All", "*.*")])
    add_row(4, "Tools dir (optional):", "tools", mode="dir")
    add_row(5, "Output NSP:", "out", mode="save")

    status = tk.StringVar(value="Select game.ini, new o2n-game.nso, and prod.keys.")
    ttk.Label(frm, textvariable=status, wraplength=640).grid(row=7, column=0, columnspan=3, sticky="w", pady=(10, 0))

    def on_build():
        try:
            ini_p = vars_map["ini"].get().strip()
            meta = parse_game_ini(ini_p)
            if "title_id" not in meta or "name" not in meta:
                raise ValueError("game.ini must contain both 'name =' and 'title_id ='.")
            tid = int(meta["title_id"], 0)
            out_p = build_nsp(
                name=meta["name"],
                tid=tid,
                nso_path=vars_map["nso"].get().strip(),
                keys_path=vars_map["keys"].get().strip(),
                out_path=vars_map["out"].get().strip(),
                icon_path=vars_map["icon"].get().strip() or None,
                tools_dir=vars_map["tools"].get().strip() or None,
                meta=meta,
                log=lambda m: status.set(m),
            )
            messagebox.showinfo("Success", f"Upgraded launcher NSP created:\n{out_p}")
        except Exception as e:
            status.set(f"Error: {e}")
            messagebox.showerror("Build Failed", str(e))

    ttk.Button(frm, text="Build Upgraded NSP", command=on_build).grid(row=6, column=1, pady=12)
    root.mainloop()


def main() -> int:
    if len(sys.argv) == 1 or "--gui" in sys.argv:
        run_gui()
        return 0

    ap = argparse.ArgumentParser(description="Rebuild a ~2.8 MiB Ounce2NX launcher NSP with an updated o2n-game.nso")
    ap.add_argument("--game-ini", help="Path to existing game.ini (auto-reads name & title_id)")
    ap.add_argument("--title-id", help="Override hex title_id (e.g. 0x0100...000)")
    ap.add_argument("--name", help="Override display title name")
    ap.add_argument("--nso", required=True, help="Path to new o2n-game.nso (with RX page-tail support)")
    ap.add_argument("--keys", default=os.environ.get("O2N_KEYS") or os.path.expanduser("~/.switch/prod.keys"),
                    help="Path to prod.keys")
    ap.add_argument("--icon", help="Optional 256x256 baseline JPEG icon")
    ap.add_argument("--tools-dir", help="Directory containing hacbrewpack, npdmtool, and nacptool")
    ap.add_argument("--out", required=True, help="Output .nsp file path")
    args = ap.parse_args()

    meta = parse_game_ini(args.game_ini) if args.game_ini else {}
    name = args.name or meta.get("name")
    tid_str = args.title_id or meta.get("title_id")
    if not name or not tid_str:
        ap.error("Provide --game-ini (with name & title_id) or both --name and --title-id")

    build_nsp(
        name=name,
        tid=int(tid_str, 0),
        nso_path=args.nso,
        keys_path=args.keys,
        out_path=args.out,
        icon_path=args.icon,
        tools_dir=args.tools_dir,
        meta=meta,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
