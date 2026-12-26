#!/usr/bin/env python3
"""Assemble an AppDir from Linux release binaries and a standalone sharun."""

import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--binaries", type=Path, required=True, help="directory containing both Heimdall binaries")
parser.add_argument("--sharun", type=Path, required=True, help="standalone sharun binary")
parser.add_argument("--qt-plugins", type=Path, required=True, help="Qt 6 plugin directory")
parser.add_argument("--output", type=Path, required=True, help="new AppDir directory")
args = parser.parse_args()

frontend_version = (args.binaries / "heimdall-frontend.version").read_text().strip()
if not re.fullmatch(r"\d+\.\d+\.\d+", frontend_version):
    raise SystemExit("Invalid frontend version in heimdall-frontend.version")
cli_version = subprocess.check_output(
    [str((args.binaries / "heimdall").resolve()), "version"], text=True
).strip()
if not cli_version:
    raise SystemExit("Heimdall did not report a CLI version")
icon = Path(__file__).resolve().parent.parent / "Assets" / "Heimdall.png"
if not icon.is_file():
    raise SystemExit(f"Missing application icon: {icon}")

root = args.output.resolve()
if root.exists():
    raise SystemExit(f"Refusing to overwrite {root}")
for name in (".bin", "bin", "lib", "plugins"):
    (root / name).mkdir(parents=True, exist_ok=True)

shutil.copy2(args.sharun, root / "sharun")
os.link(root / "sharun", root / "AppRun")
for name in ("heimdall-frontend", "heimdall"):
    shutil.copy2(args.binaries / name, root / ".bin" / name)
    os.link(root / "sharun", root / "bin" / name)

plugin_dirs = (
    "platforms", "platforminputcontexts", "platformthemes", "imageformats",
    "generic", "wayland-decoration-client", "wayland-graphics-integration-client",
    "wayland-shell-integration", "xcbglintegrations",
)
for name in plugin_dirs:
    source = args.qt_plugins / name
    if source.is_dir():
        shutil.copytree(source, root / "plugins" / name, symlinks=True)
for required in ("libqwayland-generic.so", "libqxcb.so", "libqoffscreen.so"):
    if not (root / "plugins" / "platforms" / required).is_file():
        raise SystemExit(f"Missing Qt platform plugin: {required}")

# Qt resolves qt.conf relative to the sharun launcher, not the .bin payload.
(root / "bin" / "qt.conf").write_text("[Paths]\nPlugins=../plugins\n")
# This Widgets frontend uses raster rendering; avoid loading host EGL/GL drivers
# against the bundle's potentially older Wayland and graphics libraries.
(root / ".env").write_text(
    "QT_WAYLAND_CLIENT_BUFFER_INTEGRATION=none\n"
    "QT_XCB_GL_INTEGRATION=none\n"
)
(root / ".app").write_text("heimdall-frontend\n")
(root / "heimdall.desktop").write_text(
    "[Desktop Entry]\nType=Application\nName=Heimdall\n"
    "Comment=Heimdall firmware flashing frontend\n"
    "Exec=heimdall-frontend\nIcon=heimdall\nCategories=Utility;\nTerminal=false\n"
    f"X-AppImage-Version={frontend_version}\n"
)
(root / "versions.json").write_text(json.dumps({
    "frontend": frontend_version, "heimdall_cli": cli_version,
}, indent=2) + "\n")
shutil.copy2(icon, root / "heimdall.png")
shutil.copy2(icon, root / ".DirIcon")

scan = list((root / ".bin").glob("heimdall*"))
scan += [path for path in (root / "plugins").rglob("*.so") if path.is_file()]
libraries = {}
for binary in scan:
    result = subprocess.run(["ldd", str(binary)], text=True, capture_output=True)
    if result.returncode:
        raise SystemExit(f"ldd failed for {binary}: {result.stderr}")
    for line in result.stdout.splitlines():
        if "not found" in line:
            raise SystemExit(f"Missing dependency for {binary}: {line}")
        match = re.search(r"=>\s+(/\S+)|^\s*(/\S+)\s+\(", line)
        if match:
            path = Path(match.group(1) or match.group(2))
            target = path.resolve(strict=True)
            for name in (path.name, target.name):
                if name in libraries and libraries[name] != target:
                    raise SystemExit(f"Conflicting library name {name}")
                libraries[name] = target

for name, source in libraries.items():
    shutil.copy2(source, root / "lib" / name)
subprocess.run([str(root / "sharun"), "--gen-lib-path"], check=True)
print(f"Bundled {len(libraries)} library names and {len(scan) - 2} Qt plugins.")
