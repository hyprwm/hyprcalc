## hyprcalc

A simple calculator for Wayland compositors written in hyprtoolkit

## Usage

```sh
hyprcalc
```

See `--help` for more.

## Build

```sh
cmake -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE:STRING=Release -S . -B build
cmake --build build -j$(nproc)
```

Dependencies:
- hyprtoolkit
- hyprutils
- libqalculate
- xkbcommon
