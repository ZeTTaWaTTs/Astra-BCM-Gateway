#!/usr/bin/env python3
"""ASTRA ZT TID Bridge V0.4.0 lightweight protocol simulator.

This is only a desktop helper. The XIAO firmware remains the source of truth
for the real 10-character marquee timing/state machine.
"""
from __future__ import annotations
import argparse
import time
import unicodedata

WIDTH = 10
SCROLL_DELAY = 0.08
BOOT_DELAY = 0.08
VERSION = "0.4.0-SIM"
PROJECT = "ASTRA_ZT_TID"

BOOT_FRAMES = [
    "=>", "==>", "===>", "====>", "=====>", "======>", "=======>", "========",
    " =======", "  ======", "   =====", "    ====", "     ===", "      ==", "       =",
]
ALLOWED = set("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_.:/><=*+!?")


def normalize(text: str) -> str:
    decomposed = unicodedata.normalize("NFKD", text)
    ascii_text = "".join(ch for ch in decomposed if not unicodedata.combining(ch))
    out = []
    for ch in ascii_text.upper():
        if ch in ALLOWED:
            out.append(ch)
        elif ord(ch) < 128:
            out.append(" ")
    return " ".join("".join(out).split())


def frame(text: str) -> str:
    return normalize(text)[:WIDTH].ljust(WIDTH)


def show(text: str) -> None:
    f = frame(text)
    print(f"TIDFRAME|{f}")


def boot() -> None:
    for item in BOOT_FRAMES:
        show(item)
        time.sleep(BOOT_DELAY)
    show("ASTRA ZT")


class Simulator:
    def __init__(self) -> None:
        self.mode = "STATIC"
        self.text = ""
        self.aa_mode = "AUTO"
        self.aa_on = False

    def command(self, line: str) -> str:
        line = line.strip()
        if not line:
            return ""
        parts = line.split("|")
        verb = parts[0].upper()

        if verb == "PING":
            return "PONG"
        if verb == "HELLO":
            return f"HELLO|{PROJECT}|{VERSION}"
        if verb == "BOOT":
            self.mode = "BOOT"
            self.text = "ASTRA ZT"
            boot()
            self.mode = "STATIC"
            return "OK|BOOT"
        if verb == "CLEAR":
            self.mode = "STATIC"
            self.text = ""
            show("")
            return "OK|CLEAR"
        if verb == "TEXT":
            self.text = normalize(parts[1] if len(parts) > 1 else "")
            self.mode = "STATIC" if len(self.text) <= WIDTH else "SCROLL"
            show(self.text)
            return "OK|TEXT"
        if verb == "MEDIA":
            state = (parts[1] if len(parts) > 1 else "").upper()
            artist = parts[2] if len(parts) > 2 else ""
            title = parts[3] if len(parts) > 3 else ""
            a, t = normalize(artist), normalize(title)
            media = f"{a} - {t}" if a and t else (t or a or "SEM MIDIA")
            self.text = media
            self.mode = "PAUSED" if state in {"PAUSE", "PAUSED"} else ("STATIC" if len(media) <= WIDTH else "SCROLL")
            show(media)
            return "OK|MEDIA"
        if verb == "AA":
            mode = (parts[1] if len(parts) > 1 else "").upper()
            if mode not in {"OFF", "ON", "AUTO"}:
                return f"ERR|AA_MODE|{mode}"
            self.aa_mode = mode
            self.aa_on = mode == "ON"
            return f"AASTATE|MODE={mode}|VALUE={'ON' if self.aa_on else 'OFF'}|PHYSICAL=MOCK"
        if verb == "STATUS":
            return (
                f"STATUS|VER={VERSION}|PROJECT={PROJECT}|MODE={self.mode}|BUS=MOCK|"
                f"AA={'ON' if self.aa_on else 'OFF'}|AAMODE={self.aa_mode}|BLE=SIM|FRAME={frame(self.text)}"
            )
        return f"ERR|UNKNOWN|{line}"


def demo(sim: Simulator) -> None:
    for cmd in [
        "PING",
        "TEXT|ASTRA ZT",
        "MEDIA|PLAY|LINKIN PARK|NUMB",
        "AA|AUTO",
        "STATUS",
        "BOOT",
        "CLEAR",
    ]:
        print(f"\n> {cmd}")
        result = sim.command(cmd)
        if result:
            print(f"< {result}")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--demo", action="store_true")
    args = ap.parse_args()
    sim = Simulator()

    if args.demo:
        demo(sim)
        return 0

    print("ASTRA ZT TID Bridge simulator. HELP ou CTRL+C para sair.")
    try:
        while True:
            line = input("> ")
            if line.strip().upper() == "HELP":
                print("PING | HELLO|1 | BOOT | TEXT|... | MEDIA|PLAY|ARTISTA|TITULO | AA|AUTO | STATUS | CLEAR")
                continue
            result = sim.command(line)
            if result:
                print("<", result)
    except (EOFError, KeyboardInterrupt):
        print()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
