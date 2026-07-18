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

platform_args = []
platform_dependencies = []
resource_sources = []

if host_machine.system() == 'windows'
    platform_args += [
        '-DWIN32',
        '-DUSE_OPENAL',
        '-D_WINDOWS',
        '-DNTDDI_VERSION=0x05010000',
        '-D_WIN32_WINNT=0x0501',
        '-D_CRT_SECURE_NO_DEPRECATE',
        '-D_CRT_SECURE_NO_WARNINGS',
        '-D_SECURE_SCL=0',
        '-DNOMINMAX',
    ]

    foreach library : [
        'comctl32',
        'msacm32',
        'odbc32',
        'odbccp32',
        'vfw32',
        'winmm',
        'wsock32',
    ]
        platform_dependencies += cpp.find_library(library)
    endforeach

    windows = import('windows')
    resource_sources = windows.compile_resources(
        'src/pcs2.rc',
        include_directories: include_directories('src', 'res'),
    )
else
    platform_args += [
        '-DUNIX',
        '-DHAVE_SYS_TYPES_H',
        '-DHAVE_SYS_STAT_H',
        '-DHAVE_UNISTD_H',
        '-DUSE_SDL',
    ]
    platform_dependencies += dependency('sdl')

    if host_machine.system() == 'darwin'
        platform_dependencies += dependency('appleframeworks', modules: 'Cocoa')
    endif
endif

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
    'src/compat/filelength.cpp',
    'src/compat/strncmp.cpp',
)

pcs2_dependencies = [
    dependency('boost', modules: 'regex', version: '>=1.72.0'),
    dependency('gl'),
    dependency('glu'),
    dependency('ILU'),
    dependency(
        'wxwidgets',
        modules: ['core', 'base', 'gl', 'adv'],
        version: '>=3.0.5',
    ),
    fmt_dependency,
] + platform_dependencies

executable(
    'pcs2',
    pcs2_sources,
    resource_sources,
    include_directories: include_directories('src', 'src/pugixml', 'res'),
    dependencies: pcs2_dependencies,
    cpp_args: cpp_args + platform_args,
    c_args: platform_args,
    win_subsystem: host_machine.system() == 'windows' ? 'windows' : 'console',
    install: true,
)
