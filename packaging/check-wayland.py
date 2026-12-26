#!/usr/bin/env python3
"""Check Wayland rendering without loading an incompatible host EGL driver."""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

root = Path(sys.argv[1]).resolve(strict=True)
with tempfile.TemporaryDirectory(prefix="heimdall-wayland-check-") as directory:
    temporary = Path(directory)
    runtime = temporary / "runtime"
    runtime.mkdir(mode=0o700)
    source = temporary / "incompatible-egl.c"
    library = temporary / "incompatible-egl.so"
    source.write_text(
        '#include <unistd.h>\n'
        '__attribute__((constructor)) static void fail(void) {\n'
        '  const char message[] = "INCOMPATIBLE_HOST_EGL_LOADED\\n";\n'
        '  write(2, message, sizeof(message) - 1); _exit(91);\n'
        '}\n'
    )
    subprocess.run(["cc", "-shared", "-fPIC", str(source), "-o", str(library)], check=True)
    vendor = temporary / "egl.json"
    vendor.write_text(json.dumps({
        "file_format_version": "1.0.0", "ICD": {"library_path": str(library)},
    }))
    env = os.environ.copy()
    for name in ("QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH",
                 "QT_WAYLAND_CLIENT_BUFFER_INTEGRATION", "QT_XCB_GL_INTEGRATION"):
        env.pop(name, None)
    env.update({
        "XDG_RUNTIME_DIR": str(runtime),
        "WAYLAND_DISPLAY": "heimdall-test",
        "QT_QPA_PLATFORM": "wayland",
        "QT_DEBUG_PLUGINS": "1",
        "WAYLAND_DEBUG": "client",
        "__EGL_VENDOR_LIBRARY_FILENAMES": str(vendor),
    })
    weston = subprocess.Popen(
        ["weston", "--backend=headless-backend.so", "--socket=heimdall-test",
         "--idle-time=0", "--log=" + str(temporary / "weston.log")],
        env=env, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT,
    )
    frontend = None
    try:
        for _ in range(100):
            if (runtime / "heimdall-test").exists():
                break
            if weston.poll() is not None:
                raise SystemExit("Weston failed to start:\n" + (temporary / "weston.log").read_text())
            time.sleep(0.1)
        else:
            raise SystemExit("Weston did not create its Wayland socket")

        log_path = temporary / "frontend.log"
        with log_path.open("w") as log:
            frontend = subprocess.Popen(
                [str(root / "bin" / "heimdall-frontend")],
                env=env, stdout=log, stderr=subprocess.STDOUT,
            )
            time.sleep(5)
            if frontend.poll() is not None:
                raise SystemExit("Frontend exited early:\n" + log_path.read_text())
            frontend.terminate()
            frontend.wait(timeout=10)
        output = log_path.read_text()
        expected = str(root / "plugins" / "platforms" / "libqwayland-generic.so")
        if not any(expected in line and "loaded library" in line for line in output.splitlines()):
            raise SystemExit("Bundled Wayland platform plugin was not loaded:\n" + output)
        if "INCOMPATIBLE_HOST_EGL_LOADED" in output:
            raise SystemExit("The host EGL driver was loaded")
        if "wl_surface" not in output or ".attach(" not in output:
            raise SystemExit("Frontend did not attach a Wayland surface:\n" + output)
        print("Frontend rendered on Wayland without loading the incompatible EGL driver.")
    finally:
        if frontend is not None and frontend.poll() is None:
            frontend.terminate()
            frontend.wait(timeout=10)
        weston.terminate()
        weston.wait(timeout=10)
