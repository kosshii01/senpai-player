#!/usr/bin/env python3
"""Allow the fixed SENPAI identity in the pinned Foma builder only.
Package identity supports 20 bytes; MIDI identity supports 27.
No change to flash addresses, loader or audio.
"""
import pathlib, sys, re
PRODUCT = "FM-1_114514"
def main():
    p = pathlib.Path(sys.argv[1]) / "tools/build.py"
    s = p.read_text()
    old = '    c["product"] = c["identity"] + m[2][-1]'
    line = next((x for x in s.splitlines() if x.startswith(old)), None)
    guard = '    if not re.fullmatch(r"FM-1_\\d{3}", c["product"]):'
    if not line or s.count(line) != 1 or s.count(guard) != 1:
        raise SystemExit("Pinned Foma identity handling changed; inspect manually")
    assert re.fullmatch(r"FM-1_[0-9]{6}", PRODUCT)
    assert len(PRODUCT) <= 20 and all((ord(c)+i+1)&255 != 0x7d for i,c in enumerate(PRODUCT))
    s = s.replace(line, '    c["product"] = c["identity"] if c["identity"] == "FM-1_114514" else c["identity"] + m[2][-1]', 1)
    s = s.replace(guard, '    if c["product"] != "FM-1_114514" and not re.fullmatch(r"FM-1_\\d{3}", c["product"]):', 1)
    p.write_text(s)
if __name__ == "__main__":
    main()
