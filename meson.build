project(
    'pcs2',
    ['c', 'cpp'],
    version: '2.1',
    meson_version: '>=1.1.0',
    default_options: [
        'cpp_std=c++14',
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

fmt = static_library(
    'fmt',
    files(
        'src/fmt/fmt/format.cc',
        'src/fmt/fmt/ostream.cc',
        'src/fmt/fmt/posix.cc',
    ),
    include_directories: include_directories('src/fmt'),
    cpp_args: cpp.get_supported_arguments('-Wno-unused-function'),
)

fmt_dependency = declare_dependency(
    link_with: fmt,
    include_directories: include_directories('src/fmt'),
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
    'src/GLee.c',
    'src/Main_Panel.cpp',
    'src/matrix3d.cpp',
    'src/matrix.cpp',
    'src/MOI.cpp',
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
    dependency('boost', modules: 'regex', version: '>=1.72.0'),
    dependency('gl'),
    dependency('glu'),
    dependency('ILU'),
    dependency('sdl'),
    dependency(
        'wxwidgets',
        modules: ['core', 'base', 'gl', 'adv'],
        version: '>=3.0.5',
    ),
    fmt_dependency,
]

executable(
    'pcs2',
    pcs2_sources,
    include_directories: include_directories('src', 'src/pugixml', 'res'),
    dependencies: pcs2_dependencies,
    cpp_args: cpp_args,
    install: true,
)
