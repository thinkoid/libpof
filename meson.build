# -*- mode: meson; -*-

project(
    'libpof',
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

# Reads Parallax Object Files into pure geometry data, free of any GUI or
# renderer. Derived from PCS2 (see README.PCS2.md and the git history): this is
# the read-only path -- the POF/PMF writers, the COB/DAE/VP converters and the
# BSP-compiler have all been removed.
pof_sources = files(
    'src/bsp/funcs.cc',
    'src/bsp/types.cc',
    'src/model/dump.cc',
    'src/model/file.cc',
    'src/model/pmf_pof.cc',
    'src/model/versions.cc',
    'src/pof/handler.cc',
    'src/util/nul_strings.cc',
)

pof_inc = include_directories('src')

pof_lib = static_library(
    'pof',
    pof_sources,
    include_directories: pof_inc,
    dependencies: boost_dep,
    cpp_args: cpp_args,
)

# What consumers link against. `override_dependency` lets a parent project write
# dependency('libpof') and get this whether libpof is installed or vendored as a
# subproject.
# -fsigned-char travels with the dependency: the POF readers assume signed
# char, and the headers carry inline code, so a consumer compiled without it
# would disagree with the library about what a char is.
libpof_dep = declare_dependency(
    link_with: pof_lib,
    include_directories: pof_inc,
    dependencies: boost_dep,
    compile_args: cpp.get_supported_arguments('-fsigned-char'),
)

meson.override_dependency('libpof', libpof_dep)

# ---- tests ----
# Only built when libpof is the top-level project; as a subproject the parent
# runs its own suite.

if meson.is_subproject()
    subdir_done()
endif

vec3d_test = executable(
    'vec3d-test',
    files(
        'tests/vec3d_test.cpp',
    ),
    include_directories: pof_inc,
    dependencies: boost_dep,
)

test('vec3d', vec3d_test)

nul_strings_test = executable(
    'nul-strings-test',
    files(
        'tests/nul_strings_test.cpp',
        'src/util/nul_strings.cc',
    ),
    include_directories: pof_inc,
)

test('nul-strings', nul_strings_test)

bsp_reader_test = executable(
    'bsp-reader-test',
    files(
        'tests/bsp_reader_test.cpp',
        'src/bsp/funcs.cc',
        'src/bsp/types.cc',
    ),
    include_directories: pof_inc,
    dependencies: boost_dep,
    cpp_args: cpp_args,
)

test('bsp-reader', bsp_reader_test)

# The differential oracle: emits the model dump (pofer doc/model-dump-spec.md)
# that the FS2 port's pof_dump --model produces from retail's own loader.
# pof_oracle.sh pins the agreement over the whole retail corpus, and skips
# when no unpacked install is around.
pof_dump = executable(
    'pof-dump',
    files('tests/pof_dump.cc'),
    include_directories: pof_inc,
    dependencies: boost_dep,
    cpp_args: cpp_args,
    link_with: pof_lib,
)

test('pof-oracle', find_program('tests/pof_oracle.sh'),
    args: [pof_dump.full_path(), meson.current_source_dir() / 'tests'],
    depends: pof_dump,
    timeout: 300)
