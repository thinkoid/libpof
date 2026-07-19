# -*- mode: meson; -*-
project(
    'pcs2',
    ['c', 'cpp'],
    version: '2.1',
    meson_version: '>=1.1.0',
    default_options: [
        'cpp_std=c++23',
        'warning_level=1',
    ],
)

cpp = meson.get_compiler('cpp')
boost_dep = dependency('boost')

if host_machine.system() != 'linux'
    error('PCS2 supports Linux only')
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

# The POF model library: reads/writes Parallax Object Files as pure geometry
# data, free of any GUI or renderer. The Qt viewer links against this.
# Parked (present but out of build): cob/, dae/, vp/, model/pmf_cob.cc,
# model/pmf_dae.cc, geometry/geo_sphere.cc -- the format converters and the
# GL-only geosphere, kept as the seed for future format work.
pof_sources = files(
    'src/bsp/funcs.cc',
    'src/bsp/handler.cc',
    'src/bsp/types.cc',
    'src/geometry/matrix.cc',
    'src/geometry/transform.cc',
    'src/geometry/vec3d.cc',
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

# ---- tests ----

file_list_test = executable(
    'file-list-test',
    files(
        'tests/file_list_test.cpp',
        'src/util/file_list.cc',
    ),
    include_directories: include_directories('src'),
)

test('file-list', file_list_test)

matrix_test = executable(
    'matrix-test',
    files(
        'tests/matrix_test.cpp',
        'src/geometry/matrix.cc',
    ),
    include_directories: include_directories('src'),
)

test('matrix', matrix_test)

vec3d_test = executable(
    'vec3d-test',
    files(
        'tests/vec3d_test.cpp',
        'src/geometry/transform.cc',
        'src/geometry/vec3d.cc',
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
