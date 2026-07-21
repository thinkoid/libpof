# libpof

A C++ library that reads [POF (Parallax Object
File)](http://wiki.hard-light.net/index.php/POF_data_structure) models -- the
model format of Volition's *FreeSpace* and *FreeSpace 2* -- into plain geometry
data, with no GUI, renderer or graphics API anywhere in it.

Derived from [POF Constructor Suite 2](README.PCS2.md); the git history is
PCS2's, unbroken. What survives here is the read side. The POF/PMF writers, the
COB/DAE/VP converters and the BSP compiler have been removed, along with the wx
editor they served.

## Building

```sh
meson setup build
ninja -C build
meson test -C build
```

Requires a C++23 compiler and Boost headers.

## Using it

As a Meson subproject, consumers declare the dependency by name:

```meson
libpof_dep = dependency('libpof', fallback: ['libpof', 'libpof_dep'])
```

[pofview](https://codeberg.org/thinkoid/pofview), a Qt Quick 3D model viewer,
is built this way.

## Layout

| Path            | What lives there                                      |
|-----------------|-------------------------------------------------------|
| `src/pof/`      | POF chunk reader -- the on-disk format                 |
| `src/bsp/`      | the BSP tree embedded in each subobject's geometry     |
| `src/model/`    | the assembled model: subobjects, textures, LODs        |
| `src/geometry/` | vectors and transforms (header-only)                   |
| `src/util/`     | small shared helpers                                   |
| `tests/`        | unit tests, run by `meson test`                        |

## Licence

GPL-3.0, inherited from PCS2. See [LICENSE](LICENSE).
