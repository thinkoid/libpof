# pofview

A small, read-only viewer for FreeSpace 2 POF (`.pof`) models, carved out of
**POF Constructor Suite 2 (PCS2)**.

pofview loads a model through a standalone POF library (`libpof`) and displays
it with Qt 6 / QML **Quick3D** — a shaded surface with orbit navigation. The
PCS2 *editor* has been removed: no wxWidgets UI, no BSP compiler, no POF/PMF
writers, and no COB/Collada/VP converters. What remains is the file parser, the
in-memory model, and the viewer.

<p align="center">
  <img src="docs/img/textured.png" alt="A textured POF model in pofview" width="48%">
  <img src="docs/img/wired.png" alt="The same model in wireframe" width="48%">
</p>

This repository is a Linux-only, C++23 fork. For the original PCS2
documentation — its feature list, the PMF format notes, the historical
changelog, and credits — see **[README.PCS2.md](README.PCS2.md)**.

## Building

pofview uses **Meson** and **Ninja** and needs a C++23 compiler:

```sh
meson setup build
ninja -C build
meson test -C build
```

Dependencies:

- **Boost** headers (Boost.QVM provides the 3×3 matrix type)
- **Qt 6** — Core, Gui, Qml, Quick, QuickControls2, Quick3D

Linux only.

## Layout

- **`libpof`** (`src/pof`, `src/model`, `src/bsp`, `src/util`) — reads a POF
  into pure geometry data, free of any GUI or renderer. This is the read side
  only.
- **`pofview`** (`src/viewer`) — the Qt Quick3D application. POF geometry is fed
  to Quick3D through a `QQuick3DGeometry` subclass; no OpenGL is authored here.
- **`tests`** — focused unit tests run by `meson test`: the geometry value type
  and the POF string-table parser.

## Relationship to PCS2

PCS2 was a full model *editor*. This fork keeps only the read-and-view path and
modernizes it:

- The wxWidgets editor UI, the BSP compiler, the format writers, and the
  COB/Collada/VP importers were removed (see git history).
- The POF loader and in-memory model were extracted into `libpof` and are being
  brought to C++23 — a single concrete `geom::vec_t`, named container aliases,
  and `std::array`/`std::vector` value types in place of raw C arrays.
- Rendering moved from the hand-written OpenGL/VBO window to Qt Quick3D.

## Working on the code

The port follows a few standing conventions (the surviving core of the earlier
modernization plan):

- **Build** — C++23; Meson and Ninja are the only build system. Raise warnings
  as their causes are fixed rather than suppressing diagnostics.
- **Standard library first** — prefer standard ownership, algorithms, and
  containers over Boost equivalents; `std::optional` where absence is part of an
  interface; `std::filesystem` for paths; `std::string_view` for borrowed text.
  Case folding is kept explicitly ASCII where asset names require it.
- **Binary formats** — before changing POF/PMF parsing, add characterization
  tests covering good reads, truncated input, and invalid lengths and chunk
  boundaries. Walk buffers with cursors over `std::span<const std::byte>`, and
  propagate I/O and validation failures without publishing partial state.
- **Value types** — `std::array` where the extent is part of the type; no
  `memcpy` or pointer punning in non-trivial value types. Keep the project's
  vector and matrix types where they express real domain operations —
  standardize their storage, don't force an unrelated abstraction.

## License

Released under the GNU General Public License; see **[LICENSE](LICENSE)**.
pofview derives from POF Constructor Suite 2 by the FreeSpace community.
