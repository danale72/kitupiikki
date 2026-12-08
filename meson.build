project(
  'kitsas',
  'cpp',
  version: '6.0.1',
  license: 'GPL-3.0-or-later',
  meson_version: '>=1.3.0',
  # warning_level=3 → -Wall -Wextra -Wpedantic (plus -Winvalid-pch from Meson).
  default_options: [
    'cpp_std=c++17',
    'warning_level=3',
  ],
)

# Qt's Meson dependency has no CMake finder (through Meson 1.12). qmake is
# what the official SDK, install-qt-action, and distro qt6-base-dev all ship.
# Qt's bin directory must be on PATH so qmake6 / qmake can be found.
qt_method = 'config-tool'
qt6 = import('qt6')
fs = import('fs')
py = find_program('python3', 'python', version: '>=3')

cpp = meson.get_compiler('cpp')

# Clang-only: -Weverything is a proper superset of -Wall/-Wextra/-Wpedantic.
# GCC ignores unknown -Weverything unless -Werror=unknown-warning-option.
if cpp.get_id() == 'clang' and get_option('weverything')
  add_project_arguments('-Weverything', language: 'cpp')
endif

# Promote selected diagnostics to errors. -Werror=foo also enables -Wfoo.
# Commented entries are a Clang -Weverything inventory from a clean kiswaspg
# rebuild (counts = warning instances); uncomment to harden further.
add_project_arguments(
  cpp.get_supported_arguments(
    '-Werror=switch-enum', # 0
    '-Werror=covered-switch-default', # 0
    '-Werror=suggest-override', # 6743
    # '-Werror=ctad-maybe-unsupported', # 1320
    '-Werror=non-virtual-dtor', # 736
    '-Werror=suggest-destructor-override', # 654
    # '-Werror=shorten-64-to-32', # 568
    # '-Werror=unsafe-buffer-usage', # 557
    '-Werror=extra-semi', # 473
    '-Werror=inconsistent-missing-destructor-override', # 437
    '-Werror=extra-semi-stmt', # 152
    # '-Werror=switch-default', # 121
    # '-Werror=implicit-int-float-conversion', # 102
    # '-Werror=float-conversion', # 96
    # '-Werror=shadow', # 48
    # '-Werror=sign-conversion', # 35
    # '-Werror=shadow-field-in-constructor', # 24
    # '-Werror=unused-result', # 24
    '-Werror=old-style-cast', # 19
    # '-Werror=deprecated-declarations', # 17
    # '-Werror=shadow-uncaptured-local', # 10
    # '-Werror=shadow-field', # 8
    '-Werror=enum-enum-conversion', # 7
    # '-Werror=delete-non-abstract-non-virtual-dtor', # 6
    '-Werror=zero-as-null-pointer-constant', # 5
    # '-Werror=float-equal', # 5
    '-Werror=deprecated-copy-with-user-provided-dtor', # 4
    # '-Werror=implicit-int-conversion', # 3
    '-Werror=missing-prototypes', # 3
    # '-Werror=date-time', # 2  (__DATE__ build stamp; leave until compile-time define)
    '-Werror=comma', # 2
    '-Werror=implicit-fallthrough', # 2
    '-Werror=unreachable-code-break', # 1
    # '-Werror=cast-loop-bind-reference', # 1
    '-Werror=enum-float-conversion', # 1
    # '-Werror=unused-value', # 1
    '-Werror=deprecated-copy-with-user-provided-copy', # 1
    '-Werror=unused-private-field', # 1
    '-Werror=string-conversion', # 1
    '-Werror=newline-eof', # 1
    '-Werror=deprecated-copy-with-dtor',
  ),
  language: 'cpp',
)

# Policy suppressions. Keep the list here (not a free-form meson.options string):
# it is project policy and must stay reviewable.
# Toggle with -Drelax_qt_warnings=false to audit silenced categories.
# GCC/Clang only: MSVC rejects -Wno-* (cl D8021 on /Wno-unused-parameter).
if get_option('relax_qt_warnings') and cpp.get_argument_syntax() == 'gcc'
  add_project_arguments(
    # Qt overrides / slots with unused signature parameters.
    '-Wno-unused-parameter',
    language: 'cpp',
  )
  if cpp.get_id() == 'clang'
    add_project_arguments(
      # C++17 project: c++98/c++20 compat noise from -Weverything is useless.
      '-Wno-c++98-compat',
      '-Wno-c++98-compat-pedantic',
      '-Wno-c++20-compat',
      # Struct layout / ABI padding — not actionable day-to-day.
      '-Wno-padded',
      # Qt metaclasses, Q_OBJECT, static Qt types.
      '-Wno-weak-vtables',
      '-Wno-exit-time-destructors',
      '-Wno-global-constructors',
      # Missing/unknown doxygen on Qt-shaped code.
      '-Wno-documentation',
      '-Wno-documentation-unknown-command',
      # Qt headers + macros trip these constantly via -I (not -isystem).
      '-Wno-reserved-identifier',
      '-Wno-reserved-id-macro',
      '-Wno-disabled-macro-expansion',
      '-Wno-gnu-zero-variadic-macro-arguments',
      '-Wno-used-but-marked-unused',
      language: 'cpp',
    )
  endif
endif

qt_modules = [
  'Core',
  'Gui',
  'Widgets',
  'Sql',
  'PrintSupport',
  'Network',
  'Svg',
  'SvgWidgets',
  'Xml',
  'Pdf',
  'PdfWidgets',
  'WebEngineCore',
  'WebEngineWidgets',
  'Quick',
  'QuickWidgets',
  'Qml',
  'QmlModels',
  'OpenGL',
  'WebChannel',
  'Positioning',
  'Core5Compat',
]

# include_type: 'system' → -isystem for Qt headers so -Weverything/-Wall do not
# flood the build with third-party diagnostics (qmake still emits plain -I).
# On macOS Qt is frameworks: Meson also emits -F$QT_INSTALL_LIBS, and
# include_type only rewrites -I → -isystem (not -F → -iframework). Framework
# lookups would still warn/error inside Qt headers — see -iframework below.
qt_dep = dependency(
  'qt6',
  modules: qt_modules,
  method: qt_method,
  include_type: 'system',
)

# Newer Qt (6.10+) publishes QmlMeta as a public dependency of Quick.
# Qt 6.7 does not ship that library; skip it when it is absent.
qt_extra_deps = []
foreach mod : ['QmlMeta']
  extra = dependency(
    'qt6',
    modules: [mod],
    method: qt_method,
    required: false,
    include_type: 'system',
  )
  if extra.found()
    qt_extra_deps += extra
  endif
endforeach

# rcc lives in libexec on the Qt 6.7 Linux/macOS SDK and in bin on Windows.
# install-qt-action only puts bin on PATH, so tool lookups need both.
qmake = find_program('qmake6', 'qmake-qt6', 'qmake')
qt_host_bins = run_command(qmake, '-query', 'QT_HOST_BINS', check: true).stdout().strip()
qt_host_libexecs = run_command(qmake, '-query', 'QT_HOST_LIBEXECS', check: true).stdout().strip()
qt_tool_dirs = []
foreach d : [qt_host_libexecs, qt_host_bins]
  if d != ''
    qt_tool_dirs += d
  endif
endforeach

# qmake builds get an rpath to Qt's lib directory; Meson's config-tool
# dependency does not add one. Without it, binaries linked against an SDK Qt
# (e.g. ~/Qt/6.x/gcc_64) fail to load libQt6Core.so.6 when run from the build
# tree. macOS is the same: Qt frameworks are linked as @rpath/QtCore.framework,
# so test binaries run from the build tree need the SDK's lib dir as rpath or
# dyld aborts with "no LC_RPATH's found". The macOS app does not use this; it
# gets its bundle rpath below (one entry each, so no duplicate LC_RPATH, which
# dyld refuses to launch).
qt_build_rpath = ''
if host_machine.system() != 'windows'
  qt_build_rpath = run_command(qmake, '-query', 'QT_INSTALL_LIBS', check: true).stdout().strip()
endif

# The macOS app links Qt as @rpath/QtCore.framework/... and runs from inside an
# .app bundle whose Qt frameworks live in Contents/Frameworks. Without
# @executable_path/../Frameworks dyld cannot find QtCore and the app dies at
# launch. macdeployqt keeps an existing @executable_path/../Frameworks rpath
# and adds none of its own, so this does not become a duplicate LC_RPATH.
# Unit tests run from the build tree, not a bundle, so they keep qt_build_rpath
# (the Qt SDK lib dir).
app_rpath = qt_build_rpath
if host_machine.system() == 'darwin'
  app_rpath = '@executable_path/../Frameworks'
  # Treat Qt framework Headers as system includes. Meson's -F (from the Qt
  # dependency) stays; Clang still marks the match as system when -iframework
  # is present, so -Werror=inconsistent-missing-destructor-override and friends
  # no longer fire on ~QSpacerItem et al. Project sources keep the Werrors.
  if qt_build_rpath != '' and cpp.get_id() == 'clang'
    add_project_arguments('-iframework' + qt_build_rpath, language: 'cpp')
  endif
endif

qt_translations_dir = get_option('qt_translations_dir')
if qt_translations_dir == ''
  qt_translations_dir = run_command(
    qmake, '-query', 'QT_INSTALL_TRANSLATIONS',
    check: true,
  ).stdout().strip()
endif

# Qt 6.7 ships Swedish base strings in qt_sv.qm. qtbase_sv.qm appears in later SDKs.
# Kielet loads :/tr/qtbase_sv.qm, so the qrc aliases whichever file exists.
qtbase_fi_qm = qt_translations_dir / 'qtbase_fi.qm'
qtbase_sv_qm = qt_translations_dir / 'qtbase_sv.qm'
if not fs.exists(qtbase_fi_qm)
  error('Missing qtbase_fi.qm in ' + qt_translations_dir + '. Pass -Dqt_translations_dir=...')
endif
if not fs.exists(qtbase_sv_qm)
  qtbase_sv_qm = qt_translations_dir / 'qt_sv.qm'
  if not fs.exists(qtbase_sv_qm)
    error('Missing qtbase_sv.qm and qt_sv.qm in ' + qt_translations_dir + '. Pass -Dqt_translations_dir=...')
  endif
endif

subdir('kitsas')

# Defined here, not under kitsas/, so the binary lands in the build root
# (build/kiswaspg) rather than build/kitsas/.
kiswaspg = executable(
  'kiswaspg',
  files('kitsas/main.cpp'),
  app_sources,
  include_directories: kitsas_inc,
  dependencies: [kitsas_dep] + app_deps,
  win_subsystem: 'windows',
  build_rpath: app_rpath,
  # `meson install` strips build rpaths; keep the bundle one on macOS.
  install_rpath: host_machine.system() == 'darwin' ? app_rpath : '',
  install: true,
)

# macdeployqt needs an app bundle. Meson does not create one for a normal executable.
if host_machine.system() == 'darwin'
  custom_target(
    'kiswaspg-bundle',
    input: kiswaspg,
    output: 'kiswaspg.app.stamp',
    command: [py, files('meson/make_app_bundle.py'), '@INPUT@', '@OUTPUT@', meson.project_version()],
    build_by_default: true,
  )
endif

subdir('unittest')

# Style: WebKit via /.clang-format. Prefer clang-format-18 so CI and local match.
# `meson test --suite format` / `meson compile -C build clang-format-check` fail on drift.
clang_format = find_program(
  'clang-format-18',
  'clang-format',
  required: get_option('format_check'),
)
if clang_format.found()
  test(
    'clang-format',
    py,
    args: [files('tools/check_clang_format.py'), '--clang-format', clang_format.full_path()],
    workdir: meson.project_source_root(),
    suite: 'format',
    timeout: 120,
  )
  run_target(
    'clang-format-check',
    command: [py, files('tools/check_clang_format.py'), '--clang-format', clang_format.full_path()],
  )
endif
