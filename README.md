## hyprcalc

A simple calculator for Wayland compositors written in hyprtoolkit

## Usage

```sh
hyprcalc
```

- Type the expression in, or click it in, it's calculated as you go
- `Enter` or `=` replace it with the result, to go on from. `ans` is the last one
- `*`, `/` and `-` are typed as `×`, `÷` and `−`
- `Esc` clears it
- The dropdown on top, or `--scientific`, shows the scientific keys and the angle unit
- What's been calculated is kept while it's open, if there's room for it. Click a result to type it in, `History` hides it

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
