from __future__ import annotations
import json, shutil
from pathlib import Path
from SCons.Script import Import  # provided by PlatformIO/SCons

Import("env")

build_dir      = Path(env.subst("$BUILD_DIR")).resolve()
progname  = env.subst("$PROGNAME")
chip      = (env.BoardConfig().get("build.mcu") or "esp32").lower()

images = []

# The application image + its resolved offset
images.append({"offset": env.get("ESP32_APP_OFFSET"), "path": (build_dir / f"{progname}.bin").relative_to(build_dir).as_posix()})

# Extra system images
for addr, path in (env.get("FLASH_EXTRA_IMAGES") or []):
    if type(addr) is int: addr = hex(addr)
    images.append({"offset": addr, "path": Path(env.subst(str(path))).resolve().relative_to(build_dir).as_posix()})

manifest = {
    "chip": chip,
    "progname": progname,
    "images": images,
}

(build_dir / "flash-manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
