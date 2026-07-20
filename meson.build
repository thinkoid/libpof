# -*- mode: meson; -*-
project(
    'pofview',
    ['c', 'cpp'],
    version: '0.1.0',
    meson_version: '>=1.1.0',
    default_options: [
        'cpp_std=c++23',
        'warning_level=1',
    ],
)

cpp = meson.get_compiler('cpp')
boost_dep = dependency('boost')

if host_machine.system() != 'linux'
    error('pofview supports Linux only')
endif

cpp_args = cpp.get_supported_arguments(
    '-fsigned-char',
    '-Wno-unknown-pragmas',
    '-Wno-write-strings',
    '-Wno-unused-function',
    '-Wno-deprecated',
    '-Wno-char-subscripts',
    '-Wno-unused-local-typedefs',
    '-fext-numeric-literals',
)

# The POF model library: reads Parallax Object Files into pure geometry data,
# free of any GUI or renderer. The Qt viewer links against this. This is a
# read-only viewer path -- the POF/PMF writers, the COB/DAE/VP converters, and
# the BSP-compiler have all been removed (see git history).
pof_sources = files(
    'src/bsp/funcs.cc',
    'src/bsp/types.cc',
    'src/model/file.cc',
    'src/model/pmf_pof.cc',
    'src/model/types.cc',
    'src/model/versions.cc',
    'src/pof/handler.cc',
    'src/util/nul_strings.cc',
)

pof_lib = static_library(
    'pof',
    pof_sources,
    include_directories: include_directories('src'),
    dependencies: boost_dep,
    cpp_args: cpp_args,
)

# ---- Qt Quick 3D viewer (pofview) ----
# A barebone declarative viewer: loads a .pof/.pmf and shows it as a shaded
# surface with orbit navigation. Feeds POF geometry to Quick3D through a
# QQuick3DGeometry subclass; no OpenGL is authored here.
qt6 = import('qt6')
qt6_dep = dependency(
    'qt6',
    modules: ['Core', 'Gui', 'Qml', 'Quick', 'QuickControls2', 'Quick3D'],
)

viewer_gen = qt6.preprocess(
    moc_headers: files(
        'src/viewer/document.hh',
        'src/viewer/pof_geometry.hh',
    ),
    qresources: files('src/viewer/qml.qrc'),
    include_directories: include_directories('src'),
    dependencies: qt6_dep,
)

executable(
    'pofview',
    files(
        'src/viewer/main.cpp',
        'src/viewer/document.cc',
        'src/viewer/pof_geometry.cc',
        'src/viewer/pcx.cc',
        'src/viewer/texture_loader.cc',
    ),
    viewer_gen,
    include_directories: include_directories('src'),
    dependencies: qt6_dep,
    link_with: pof_lib,
    # POF chunk types use `slots` as a field name; keep Qt's signals/slots/emit
    # macros out of the way (the viewer uses Q_SIGNALS/Q_EMIT instead).
    cpp_args: '-DQT_NO_KEYWORDS',
    install: true,
)

# ---- tests ----

vec3d_test = executable(
    'vec3d-test',
    files(
        'tests/vec3d_test.cpp',
    ),
    include_directories: include_directories('src'),
    dependencies: boost_dep,
)

test('vec3d', vec3d_test)

nul_strings_test = executable(
    'nul-strings-test',
    files(
        'tests/nul_strings_test.cpp',
        'src/util/nul_strings.cc',
    ),
    include_directories: include_directories('src'),
)

test('nul-strings', nul_strings_test)

bsp_reader_test = executable(
    'bsp-reader-test',
    files(
        'tests/bsp_reader_test.cpp',
        'src/bsp/funcs.cc',
        'src/bsp/types.cc',
    ),
    include_directories: include_directories('src'),
    dependencies: boost_dep,
    cpp_args: cpp_args,
)

test('bsp-reader', bsp_reader_test)
