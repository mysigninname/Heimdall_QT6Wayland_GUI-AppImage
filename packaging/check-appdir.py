#!/usr/bin/env python3
"""Verify that the AppDir uses its own Qt platform plugin."""

import os
from pathlib import Path
import subprocess
import sys

root = Path(sys.argv[1]).resolve(strict=True)
env = os.environ.copy()
env.update({"QT_QPA_PLATFORM": "offscreen", "QT_DEBUG_PLUGINS": "1"})
env.pop("QT_PLUGIN_PATH", None)
env.pop("QT_QPA_PLATFORM_PLUGIN_PATH", None)
process = subprocess.Popen(
    [str(root / "bin" / "heimdall-frontend")],
    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env,
)
try:
    output, _ = process.communicate(timeout=5)
except subprocess.TimeoutExpired:
    process.terminate()
    output, _ = process.communicate(timeout=5)
else:
    raise SystemExit(f"Frontend exited early with code {process.returncode}:\n{output}")

expected = str(root / "plugins" / "platforms" / "libqoffscreen.so")
if not any(expected in line and "loaded library" in line for line in output.splitlines()):
    raise SystemExit(f"Bundled platform plugin was not loaded:\n{output}")
print(f"Loaded bundled Qt platform plugin: {expected}")
