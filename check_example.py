"""Offline authoring check for the synthetic example subset only."""
from pathlib import Path


def validate(lines):
    divisions, cups, flags = set(), {}, set()
    for line in lines:
        key, *args = line.split()
        if key in ("migrar", "livro"):
            if key in flags or args != (["0"] if key == "migrar" else ["2"]):
                raise ValueError("expected migration off and ledger level two")
            flags.add(key)
            continue
        rid, tier_or_ref, a, b = map(int, args)
        if rid <= 0 or rid in divisions or rid in cups or tier_or_ref <= 0:
            raise ValueError("duplicate or nonpositive identifier or tier")
        if not (0 <= a <= 1000 and 0 <= b <= 1000):
            raise ValueError("expected per-thousand units")
        if key == "div" and a:
            divisions.add(rid)
        elif key == "comp":
            cups[rid] = tier_or_ref
        else:
            raise ValueError("unknown directive or zero payroll ratio")
    if len(flags) != 2 or not divisions or not cups or set(cups.values()) - divisions:
        raise ValueError("incomplete configuration or unknown reference")


if __name__ == "__main__":
    rows = Path(__file__).with_name("examples").joinpath("fl26economia.txt").read_text().splitlines()
    validate(rows)
    for invalid in (rows + [rows[-1]], rows + ["comp 74 99 0 1"],
                    rows + ["div 75 1 1100 1"], rows + ["credito 1"]):
        try:
            validate(invalid)
        except ValueError:
            continue
        raise SystemExit("invalid fixture accepted")
    print("Verified synthetic example and four negative cases")
