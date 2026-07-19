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

pcs2_sources = files(
    'src/app/async_progress.cc',
    'src/app/op_stack.cc',
    'src/app/pcs2.cc',
    'src/app/pcs2_filethread.cc',
    'src/bsp/bsp_types.cc',
    'src/bsp/bsp_handler.cc',
    'src/bsp/pcs_pof_bspfuncs.cc',
    'src/cob/cob_handler.cc',
    'src/dae/dae_handler.cc',
    'src/geometry/geo_sphere.cc',
    'src/geometry/matrix.cc',
    'src/geometry/moi.cc',
    'src/geometry/transform.cc',
    'src/geometry/vec3d.cc',
    'src/model/pcs_file.cc',
    'src/model/pcs_file_types.cc',
    'src/model/pcs_pmf_cob.cc',
    'src/model/pcs_pmf_dae.cc',
    'src/model/pcs_pmf_pof.cc',
    'src/model/versions.cc',
    'src/pof/pof_handler.cc',
    'src/ui/color_options_dlg.cc',
    'src/ui/combo.cc',
    'src/ui/editor.cc',
    'src/ui/gl_pmf_canvas.cc',
    'src/ui/main_panel.cc',
    'src/ui/ogl_vertex_buffers.cc',
    'src/ui/pcs_pref.cc',
    'src/ui/tex_ctrl.cc',
    'src/ui/text_ctrl.cc',
    'src/util/file_list.cc',
    'src/util/nul_strings.cc',
    'src/vp/vp_reader.cc',
)

pcs2_dependencies = [
    boost_dep,
    dependency('epoxy'),
    dependency('gl'),
    dependency('glu'),
    dependency('ILU'),
    dependency('pugixml'),
    dependency(
        'wxwidgets',
        modules: ['core', 'base', 'gl', 'adv'],
        version: '>=3.0.5',
    ),
]

executable(
    'pcs2',
    pcs2_sources,
    include_directories: include_directories('src', 'res'),
    dependencies: pcs2_dependencies,
    cpp_args: cpp_args,
    install: true,
)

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
