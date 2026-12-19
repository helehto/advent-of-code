project(
    'aoc-sub1sec',
    'cpp',
    default_options: [
        'cpp_std=c++23',
        'buildtype=release',
        'b_ndebug=if-release',
        'debug=true',
        'warning_level=3',
    ],
    meson_version: '>=1.2.0',
)

solutions = {
    '2015': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2016': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2017': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2018': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2019': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2020': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2021': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2022': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2023': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25',
    '2024': '1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 22 23 25',
    '2025': '1 2 3 4 5 6 7 8 9 10 11 12',
    '2026': '1 2 3 4 5 6',
}

cpp = meson.get_compiler('cpp')

sources = []
foreach year, days : solutions
    foreach day : days.split()
        sources += ['@0@/@1@.cc'.format(year, day)]
    endforeach
endforeach

# Read warning flags for uberpedantic mode, if activated.
extra_warning_flags = []
if get_option('uberpedantic')
    foreach line : import('fs').read('meson-warning-flags.txt').split('\n')
        if line != '' and not line.startswith('#')
            add_warning_flag = true
            if line.contains(':')
                add_warning_flag = line.split(':')[0] == cpp.get_id()
                line = line.split(':')[1].strip()
            endif
            if add_warning_flag
                extra_warning_flags += line
            endif
        endif
    endforeach
endif

cpp_args = [
    # Try to make use of anything that the CPU supports for optimization.
    '-march=native',

    # Omitting the frame pointer doesn't matter much performance-wise in our case
    # (±0.2%), but makes debugging release builds more painful than it has to be.
    '-fno-omit-frame-pointer',

    # We don't use exceptions or RTTI.
    '-fno-exceptions',
    '-fno-rtti',

    # Warning flags.
    cpp.get_supported_arguments(
        extra_warning_flags,

        # Warnings that we don't care about:
        '-Wno-missing-field-initializers',
        '-Wno-pedantic',
        '-Wno-psabi',
        '-Wno-unknown-pragmas',
        '-Wno-unknown-warning-option',

        # False positives which are hard to squelch:
        '-Wno-stringop-overflow',
    ),

    # _GLIBCXX_DEBUG makes things drastically slower and changes the ABI, so it
    # is completely opt-in:
    get_option('glibcxx_debug') ? '-D_GLIBCXX_DEBUG' : [],

    # AVX-512 breaks Valgrind: <https://bugs.kde.org/show_bug.cgi?id=383010>.
    # Make it togglable.
    get_option('avx512').disabled() ? cpp.get_supported_arguments('-mno-avx512f') : [],

    # Convince Highway to not include standard C++ headers. In particular, it
    # avoids <ostream> which drags in the entirety of <format> and other junk
    # that we don't use, but which bloat compile time anyway.
    '-DHWY_NO_LIBCXX',
]

link_args = []

# Try a linker that's faster than GNU ld, if available.
foreach ld : ['wild', 'mold', 'lld']
    opt = '-fuse-ld=@0@'.format(ld)
    if cpp.has_argument(opt)
        link_args += [opt]
        break
    endif
endforeach

libaoc = static_library(
    'aoc',
    'lib/aoc/string.cc',
    'lib/aoc/thread_pool.cc',
    cpp_args: cpp_args,
    include_directories: include_directories('lib'),
)
libaoc_dep = declare_dependency(
    dependencies: [
        cpp.find_library('atomic', required: false),
        dependency('fmt'),
        dependency(
            'libhwy',
            version: '>=1.3.0',
            fallback: ['libhwy', 'hwy_dep'],
            default_options: {
                'examples': 'disabled',
                'tests': 'disabled',
                'test_standalone': 'true',  # otherwise it drags in gtest anyway
            },
        ),
    ],
    include_directories: include_directories('lib'),
    link_with: libaoc,
)

executable(
    'aoc',
    sources,
    'main.cc',
    cpp_args: cpp_args,
    cpp_pch: 'lib/aoc/pch.h',
    dependencies: libaoc_dep,
    link_args: link_args,
)

doctest = dependency('doctest', required: false, disabler: true)
test(
    'aoc-tests',
    executable(
        'aoc-tests',
        'tests/small_vector.cc',
        'tests/test_bitmanip.cc',
        cpp_args: [
            cpp_args,
            '-Og',
            '-DDOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS',
        ],
        dependencies: [libaoc_dep, doctest],
        link_args: link_args,
    ),
)

test(
    'test-fork-pool',
    executable(
        'test-fork-pool',
        'tests/test_fork_pool.cc',
        cpp_args: [cpp_args, '-Og'],
        dependencies: libaoc_dep,
        link_args: link_args,
    ),
)
