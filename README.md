# Heimdall

Heimdall is a cross-platform open-source tool suite used to flash firmware (aka ROMs) onto Samsung mobile devices.

## Supported Platforms

Officially, AMD64/x86-64 (64-bit) or x86 (32-bit) computers running:

 * Linux
 * macOS
 * Windows (XP, Vista, 7 etc.)

However, several third-parties have reported success running Heimdall on ARM chipsets
(in particular Raspberry Pi), as well as additional operating systems such as FreeBSD.

## How does Heimdall work?

Heimdall connects to a mobile device over USB and interacts with low-level software
running on the device, known as Loke. Loke and Heimdall communicate via the custom
Samsung-developed protocol typically referred to as the 'Odin 3 protocol'.

USB communication in Heimdall is handled by the popular open-source USB library, [libusb](http://libusb.info).

## Qt 6 Frontend

The `heimdall-frontend` application provides a Qt 6 GUI for the original Heimdall
actions: `close-pc-screen`, `detect`, `download-pit`, `flash`, `help`, `info`,
`print-pit`, and `version`. Select an action, enter the same arguments accepted
by the command-line application, and run it. The frontend invokes Heimdall
directly and displays its usage text and output; it does not add commands or
change command behavior. The `heimdall` executable must be beside the frontend
or available in `PATH`. On Linux, Qt 6's Wayland platform plugin must also be
installed for native Wayland sessions.
The frontend follows the desktop's color scheme when supported, using a
GitHub-inspired dark palette, and shows its version in the window title. Its
window icon uses `Assets/Heimdall.png`.

For AppImage packaging, `packaging/assemble-appdir.py --help` describes the
required release binaries, standalone sharun, and matching Qt 6 plugins. Run
`python3 packaging/check-appdir.py <AppDir>` before packaging to verify that Qt
loads the bundled platform plugin rather than the host's Qt installation.
The AppImage uses Qt's software rendering for its widgets, avoiding a mixture of
bundled Wayland libraries and host graphics drivers.
With Weston and a C compiler installed, run
`python3 packaging/check-wayland.py <AppDir>` to exercise that configuration
against a simulated incompatible host EGL driver.
The AppDir includes the supplied icon and `versions.json`, containing both the
frontend version and the bundled Heimdall CLI version.

## Free & Open Source

Heimdall is both free and open source. It is licensed under the MIT license (see LICENSE).

Heimdall is maintained and predominantly developed by [Glass Echidna](http://glassechidna.com.au/),
a _tiny_ independent software development company. If you appreciate our work and would like
to support future development please consider making a [donation](http://glassechidna.com.au/donate/).

## Documentation

For more details about how to compile and install Heimdall please refer to the
appropriate platform specific README:

#### Linux

 - Linux/README ([online](https://raw.githubusercontent.com/Benjamin-Dobell/Heimdall/master/Linux/README))

#### OS X

 - OSX/README.txt ([online](https://raw.githubusercontent.com/Benjamin-Dobell/Heimdall/master/OSX/README.txt))

#### Windows

 - Win32/README.txt ([online](https://raw.githubusercontent.com/Benjamin-Dobell/Heimdall/master/Win32/README.txt))
