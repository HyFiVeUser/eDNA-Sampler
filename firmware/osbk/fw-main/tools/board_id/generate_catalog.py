#!/usr/bin/env python3
"""
(Re)build src/board_config/config_catalog.cpp
using 32-bit wild-cards instead of 8/16-bit ones.
"""
import pathlib, re, textwrap

ROOT          = pathlib.Path("src/board_config")
VARIANTS_ROOT = ROOT / "variants"
CATALOG       = ROOT / "config_catalog.cpp"

ANY32 = 0xFFFFFFFF          # 32-bit sentinel used in firmware

entries = []                # (variant, minor, fix, batch, rel_path, symbol)

# ---------------------------------------------------------------------------
# collect all ConfigLayer symbols
# ---------------------------------------------------------------------------
for h in VARIANTS_ROOT.rglob("*.h"):
    text = h.read_text()
    m = re.search(r"extern\s+const\s+ConfigLayer\s+(\w+)", text)
    print(h)
    print(m)
    if not m:
        continue
    sym = m.group(1)

    parts   = h.relative_to(VARIANTS_ROOT).parts
    variant = parts[0]

    # ─── version (v<minor>_<fix>) ───────────────────────────────────────────
    minor = fix = ANY32                        # default: wildcard
    if len(parts) > 2 and parts[1].startswith("v"):
        minor, fix = map(int, parts[1][1:].split("_"))

    # ─── batch (batch_<num>.h) ──────────────────────────────────────────────
    batch = ANY32
    fname = parts[-1]
    if fname.startswith("batch_"):
        batch = int(fname[6:-2])               # strip "batch_" and ".h"

    entries.append((variant, minor, fix, batch,
                    h.relative_to(VARIANTS_ROOT), sym))

# order: default-catch-all first, then by version, then by batch
entries.sort(key=lambda t: (
    t[0],                                       # variant
    -1 if t[1] == ANY32 else t[1],              # minor: ANY32 → -1
    -1 if t[2] == ANY32 else t[2],              # fix:   ANY32 → -1
    -1 if t[3] == ANY32 else t[3],              # batch: ANY32 → -1
))

def fmt(v: int) -> str:
    """Render value for C++ source (ANY32 or literal)."""
    return "ANY32" if v == ANY32 else str(v)

# ---------------------------------------------------------------------------
# generate config_catalog.cpp
# ---------------------------------------------------------------------------
cpp = textwrap.dedent("""\
    #include "config_catalog.h"
    #include "board_config.h"
    """)

# include each header exactly once
for _, _, _, _, rel, _ in entries:
    cpp += f'#include "variants/{rel.as_posix()}"\n'

cpp += "\nconst LayerMeta LAYER_TABLE[] = {\n"
for v, mn, fx, b, _, sym in entries:
    cpp += f'    {{ "{v}", {fmt(mn)}, {fmt(fx)}, {fmt(b)}, &{sym} }},\n'
cpp += "};\n"
cpp += "const size_t LAYER_TABLE_LEN = sizeof(LAYER_TABLE)/sizeof(LAYER_TABLE[0]);\n"

CATALOG.write_text(cpp)
print(f"[catalog] wrote {CATALOG} with {len(entries)} layer(s)")
