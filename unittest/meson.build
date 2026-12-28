test_env = environment()
test_env.set('QT_QPA_PLATFORM', 'offscreen')

unittest_inc = include_directories('.')

qt_core_test = dependency('qt6', modules: ['Core', 'Test'], method: qt_method, include_type: 'system')
qt_gui_test = dependency('qt6', modules: ['Core', 'Gui', 'Test'], method: qt_method, include_type: 'system')
qt_widgets_test = dependency('qt6', modules: ['Core', 'Gui', 'Widgets', 'Test'], method: qt_method, include_type: 'system')
qt_test_dep = dependency('qt6', modules: ['Test'], method: qt_method, include_type: 'system')

testidata = qt6.compile_resources(
  sources: files('data/testidata.qrc'),
  method: qt_method,
)

# Headers that include generated ui_*.h are moc'd with the app. Full-app tests
# that moc their own .cpp still need those headers on the include path.
app_moc_deps = [qt_dep, declare_dependency(sources: ui_stamp)] + qt_extra_deps
app_moc_args = ['-I' + kitsas_build_dir]

# compile_moc(sources:) yields .moc for #include — generate-only dependency.
# compile_moc(headers:) yields moc_*.cpp — compile in a -w static lib
# (generated_tu_silence). #include "*.moc" sites use clang_moc_diag_*.h.

euro_moc = qt6.compile_moc(
  sources: files('eurotest/tst_eurotest.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_core_test,
  method: qt_method,
)
eurotest = executable(
  'eurotest',
  files(
    'eurotest/tst_eurotest.cpp',
    '../kitsas/model/euro.cpp',
    '../kitsas/db/alvpaiva.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_core_test, declare_dependency(sources: euro_moc)],
  build_rpath: qt_build_rpath,
)
test('eurotest', eurotest, suite: 'unit', env: test_env)

viite_moc = qt6.compile_moc(
  sources: files('viitetesti/tst_viitetest.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_gui_test,
  method: qt_method,
)
viitetesti = executable(
  'viitetesti',
  files(
    'viitetesti/tst_viitetest.cpp',
    '../kitsas/laskutus/viitenumero.cpp',
    '../kitsas/laskutus/iban.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_gui_test, declare_dependency(sources: viite_moc)],
  build_rpath: qt_build_rpath,
)
test('viitetesti', viitetesti, suite: 'unit', env: test_env)

selauspikanappain_hdr_moc = qt6.compile_moc(
  headers: files('../kitsas/kirjaus/selauspikanappaimet.h'),
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  method: qt_method,
)
selauspikanappain_src_moc = qt6.compile_moc(
  sources: files('selauspikanappaintesti/tst_selauspikanappain.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  method: qt_method,
)
selauspikanappain_moc_lib = static_library(
  'selauspikanappaintesti_moc',
  selauspikanappain_hdr_moc,
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  cpp_args: generated_tu_silence,
)
selauspikanappaintesti = executable(
  'selauspikanappaintesti',
  files(
    'selauspikanappaintesti/tst_selauspikanappain.cpp',
    '../kitsas/kirjaus/selauspikanappaimet.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_widgets_test, declare_dependency(sources: selauspikanappain_src_moc)],
  # Meson ei lisää näitä macOS:n framework-Qt:lla, ja QTest::keyClick(QWidget*) vaatii ne
  cpp_args: ['-DQT_GUI_LIB', '-DQT_WIDGETS_LIB'],
  link_whole: selauspikanappain_moc_lib,
  build_rpath: qt_build_rpath,
)
test('selauspikanappaintesti', selauspikanappaintesti, suite: 'unit', env: test_env)

validator_hdr_moc = qt6.compile_moc(
  headers: files(
    '../kitsas/validator/ibanvalidator.h',
    '../kitsas/validator/maksuviestivalidator.h',
  ),
  include_directories: kitsas_inc,
  dependencies: qt_gui_test,
  method: qt_method,
)
validator_src_moc = qt6.compile_moc(
  sources: files('ValidatorTest/tst_validatortest.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_gui_test,
  method: qt_method,
)
validator_moc_lib = static_library(
  'ValidatorTest_moc',
  validator_hdr_moc,
  include_directories: kitsas_inc,
  dependencies: qt_gui_test,
  cpp_args: generated_tu_silence,
)
validator_test = executable(
  'ValidatorTest',
  files(
    'ValidatorTest/tst_validatortest.cpp',
    '../kitsas/validator/ibanvalidator.cpp',
    '../kitsas/validator/maksuviestivalidator.cpp',
    '../kitsas/laskutus/iban.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_gui_test, declare_dependency(sources: validator_src_moc)],
  link_whole: validator_moc_lib,
  build_rpath: qt_build_rpath,
)
test('ValidatorTest', validator_test, suite: 'unit', env: test_env)

kieli_hdr_moc = qt6.compile_moc(
  headers: files('../kitsas/kieli/kielet.h'),
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  method: qt_method,
)
kieli_src_moc = qt6.compile_moc(
  sources: files('KieliTesti/tst_monikielinen.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  method: qt_method,
)
kieli_moc_lib = static_library(
  'KieliTesti_moc',
  kieli_hdr_moc,
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  cpp_args: generated_tu_silence,
)
kieli_testi = executable(
  'KieliTesti',
  files(
    'KieliTesti/tst_monikielinen.cpp',
    '../kitsas/kieli/monikielinen.cpp',
    '../kitsas/kieli/kieli.cpp',
    '../kitsas/kieli/kielet.cpp',
  ),
  testidata,
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_widgets_test, declare_dependency(sources: kieli_src_moc)],
  link_whole: kieli_moc_lib,
  build_rpath: qt_build_rpath,
)
test('KieliTesti', kieli_testi, suite: 'unit', env: test_env)

tositerivi_hdr_moc = qt6.compile_moc(
  headers: files('../kitsas/model/tositerivi.h'),
  include_directories: kitsas_inc,
  dependencies: qt_core_test,
  method: qt_method,
)
tositerivi_src_moc = qt6.compile_moc(
  sources: files('tositerivitesti/tst_tositerivitesti.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_core_test,
  method: qt_method,
)
tositerivi_moc_lib = static_library(
  'tositerivitesti_moc',
  tositerivi_hdr_moc,
  include_directories: kitsas_inc,
  dependencies: qt_core_test,
  cpp_args: generated_tu_silence,
)
tositerivitesti = executable(
  'tositerivitesti',
  files(
    'tositerivitesti/tst_tositerivitesti.cpp',
    '../kitsas/model/tositerivi.cpp',
    '../kitsas/model/euro.cpp',
    '../kitsas/db/kantavariantti.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_core_test, declare_dependency(sources: tositerivi_src_moc)],
  link_whole: tositerivi_moc_lib,
  build_rpath: qt_build_rpath,
)
test('tositerivitesti', tositerivitesti, suite: 'unit', env: test_env)

liite_hdr_moc = qt6.compile_moc(
  headers: files(
    '../kitsas/liite/liitecache.h',
    '../kitsas/liite/cacheliite.h',
    '../kitsas/db/kpkysely.h',
  ),
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  method: qt_method,
)
liite_src_moc = qt6.compile_moc(
  sources: files('liitecachetest/tst_liitecachetest.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  method: qt_method,
)
liite_moc_lib = static_library(
  'liitecachetest_moc',
  liite_hdr_moc,
  include_directories: kitsas_inc,
  dependencies: qt_widgets_test,
  cpp_args: generated_tu_silence,
)
liitecachetest = executable(
  'liitecachetest',
  files(
    'liitecachetest/tst_liitecachetest.cpp',
    '../kitsas/liite/liitecache.cpp',
    '../kitsas/liite/cacheliite.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_widgets_test, declare_dependency(sources: liite_src_moc)],
  link_whole: liite_moc_lib,
  build_rpath: qt_build_rpath,
)
test('liitecachetest', liitecachetest, suite: 'unit', env: test_env)

saldocache_moc = qt6.compile_moc(
  sources: files('saldocachetest/tst_saldocachetest.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_core_test,
  method: qt_method,
)
saldocachetest = executable(
  'saldocachetest',
  files(
    'saldocachetest/tst_saldocachetest.cpp',
    '../kitsas/sql/saldocache.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_core_test, declare_dependency(sources: saldocache_moc)],
  build_rpath: qt_build_rpath,
)
test('saldocachetest', saldocachetest, suite: 'unit', env: test_env)

eranselvitys_moc = qt6.compile_moc(
  sources: files('eranselvitystest/tst_eranselvityseramodel.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
eranselvitystest = executable(
  'eranselvitystest',
  files('eranselvitystest/tst_eranselvityseramodel.cpp'),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: eranselvitys_moc)],
  build_rpath: qt_build_rpath,
)
test('eranselvitystest', eranselvitystest, suite: 'unit', env: test_env)

asiakastoimittajavalinta_moc = qt6.compile_moc(
  sources: files('asiakastoimittajavalintatest/tst_asiakastoimittajavalinta.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
asiakastoimittajavalintatest = executable(
  'asiakastoimittajavalintatest',
  files('asiakastoimittajavalintatest/tst_asiakastoimittajavalinta.cpp'),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: asiakastoimittajavalinta_moc)],
  # macOS: framework-Qt:llä Meson ei määrittele näitä, ja QtTestin näppäinfunktiot puuttuisivat
  cpp_args: ['-DQT_GUI_LIB', '-DQT_WIDGETS_LIB'],
  build_rpath: qt_build_rpath,
)
test('asiakastoimittajavalintatest', asiakastoimittajavalintatest, suite: 'unit', env: test_env)

qt_net_test = dependency('qt6', modules: ['Core', 'Network', 'Test'], method: qt_method, include_type: 'system')

vero_hdr_moc = qt6.compile_moc(
  headers: files('../kitsas/vero/veroclient.h'),
  include_directories: kitsas_inc,
  dependencies: qt_net_test,
  method: qt_method,
)
vero_src_moc = qt6.compile_moc(
  sources: files('verotesti/tst_verotesti.cpp'),
  include_directories: kitsas_inc,
  dependencies: qt_net_test,
  method: qt_method,
)
vero_moc_lib = static_library(
  'verotesti_moc',
  vero_hdr_moc,
  include_directories: kitsas_inc,
  dependencies: qt_net_test,
  cpp_args: generated_tu_silence,
)
verotesti = executable(
  'verotesti',
  files(
    'verotesti/tst_verotesti.cpp',
    '../kitsas/vero/veroapu.cpp',
    '../kitsas/vero/veroasetukset.cpp',
    '../kitsas/vero/veroclient.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [qt_net_test, declare_dependency(sources: vero_src_moc)],
  link_whole: vero_moc_lib,
  build_rpath: qt_build_rpath,
)
test('verotesti', verotesti, suite: 'unit', env: test_env)

kitsas_src = (meson.project_source_root() / 'kitsas').replace('\\', '/')

dbparity_moc = qt6.compile_moc(
  sources: files('dbparity/tst_dbparity.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
dbparity = executable(
  'dbparity',
  files(
    'dbparity/tst_dbparity.cpp',
    'dbparity/testdb.cpp',
  ),
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: dbparity_moc)],
  cpp_args: '-DKITSAS_SRC_DIR="' + kitsas_src + '"',
  build_rpath: qt_build_rpath,
)
test('dbparity', dbparity, suite: 'dbparity', env: test_env, timeout: 300)

kirjaussivutesti_moc = qt6.compile_moc(
  sources: files('kirjaussivutesti/tst_kirjaussivutesti.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
kirjaussivutesti = executable(
  'kirjaussivutesti',
  files('kirjaussivutesti/tst_kirjaussivutesti.cpp'),
  testidata,
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: kirjaussivutesti_moc)],
  # macOS: framework-Qt:llä Meson ei määrittele näitä, ja QtTestin hiiri- ja näppäinfunktiot puuttuisivat
  cpp_args: ['-DQT_GUI_LIB', '-DQT_WIDGETS_LIB'],
  build_rpath: qt_build_rpath,
)
test('kirjaussivutesti', kirjaussivutesti, suite: 'vakaus', env: test_env, timeout: 180)

vakaustesti_moc = qt6.compile_moc(
  sources: files('vakaustesti/tst_vakaustesti.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
vakaustesti = executable(
  'vakaustesti',
  files('vakaustesti/tst_vakaustesti.cpp'),
  testidata,
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: vakaustesti_moc)],
  build_rpath: qt_build_rpath,
)
test('vakaustesti', vakaustesti, suite: 'vakaus', env: test_env, timeout: 180)

leveystesti_moc = qt6.compile_moc(
  sources: files('leveystesti/tst_leveystesti.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
leveystesti = executable(
  'leveystesti',
  files('leveystesti/tst_leveystesti.cpp'),
  testidata,
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: leveystesti_moc)],
  build_rpath: qt_build_rpath,
)
test('leveystesti', leveystesti, suite: 'vakaus', env: test_env, timeout: 180)

alv_moc = qt6.compile_moc(
  sources: files('AlvLaskelmaTesti/tst_alvlaskelma.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
alv_laskelma_testi = executable(
  'AlvLaskelmaTesti',
  files('AlvLaskelmaTesti/tst_alvlaskelma.cpp'),
  testidata,
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: alv_moc)],
  build_rpath: qt_build_rpath,
)
test('AlvLaskelmaTesti', alv_laskelma_testi, suite: 'alv', env: test_env, timeout: 180)

selaustesti_moc = qt6.compile_moc(
  sources: files('selaustesti/tst_selaustesti.cpp'),
  include_directories: kitsas_inc,
  dependencies: app_moc_deps,
  extra_args: app_moc_args,
  method: qt_method,
)
selaustesti = executable(
  'selaustesti',
  files('selaustesti/tst_selaustesti.cpp'),
  testidata,
  include_directories: [kitsas_inc, unittest_inc],
  dependencies: [kitsas_dep, qt_test_dep, declare_dependency(sources: selaustesti_moc)],
  # macOS: framework-Qt:llä Meson ei määrittele näitä, ja QtTestin hiiri- ja näppäinfunktiot puuttuisivat
  cpp_args: ['-DQT_GUI_LIB', '-DQT_WIDGETS_LIB'],
  build_rpath: qt_build_rpath,
)
test('selaustesti', selaustesti, suite: 'vakaus', env: test_env, timeout: 180)

test(
  'sbom',
  py,
  args: [files('../tools/sbom/test_meson_to_cyclonedx.py')],
  suite: 'unit',
)
