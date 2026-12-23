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
- The dropdown on top, or `--mode`, picks the mode:
  - `basic`
  - `scientific` has the scientific keys and the angle unit
  - `graphing` draws what's typed in with `x` as it's typed. Drag it around, scroll to zoom, hover it to see the points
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
