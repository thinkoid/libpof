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
    'src/AsyncProgress.cpp',
    'src/BSPDataStructs.cpp',
    'src/BSPHandler.cpp',
    'src/COBHandler.cpp',
    'src/color_options_dlg.cpp',
    'src/combo.cpp',
    'src/DAEHandler.cpp',
    'src/editor.cpp',
    'src/FileList.cpp',
    'src/geo_sphere.cpp',
    'src/Main_Panel.cpp',
    'src/matrix3d.cpp',
    'src/matrix.cpp',
    'src/MOI.cpp',
    'src/nul_strings.cpp',
    'src/ogl_vertex_buffers.cpp',
    'src/op_stack.cpp',
    'src/pcs2.cpp',
    'src/pcs2_filethread.cpp',
    'src/pcs_file.cpp',
    'src/pcs_file_dstructs.cpp',
    'src/pcs_pmf_cob.cpp',
    'src/pcs_pmf_dae.cpp',
    'src/pcs_pmf_pof.cpp',
    'src/pcs_pof_bspfuncs.cpp',
    'src/POFHandler.cpp',
    'src/tex_ctrl.cpp',
    'src/text_ctrl.cpp',
    'src/vector3d.cpp',
    'src/versions.cpp',
    'src/VPReader.cpp',
    'src/wxGL_PMFCanvas.cpp',
    'src/wxPCSPref.cpp',
)

pcs2_dependencies = [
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
        'src/FileList.cpp',
    ),
    include_directories: include_directories('src'),
)

test('file-list', file_list_test)

matrix_test = executable(
    'matrix-test',
    files(
        'tests/matrix_test.cpp',
        'src/matrix.cpp',
    ),
    include_directories: include_directories('src'),
)

test('matrix', matrix_test)

vector3d_test = executable(
    'vector3d-test',
    files(
        'tests/vector3d_test.cpp',
        'src/matrix3d.cpp',
        'src/vector3d.cpp',
    ),
    include_directories: include_directories('src'),
)

test('vector3d', vector3d_test)

nul_strings_test = executable(
    'nul-strings-test',
    files(
        'tests/nul_strings_test.cpp',
        'src/nul_strings.cpp',
    ),
    include_directories: include_directories('src'),
)

test('nul-strings', nul_strings_test)
