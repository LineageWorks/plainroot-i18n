api_test = executable(
  'plainroot-i18n-api-tests',
  'api_test.cpp',
  link_with: i18n_library,
  dependencies: core_dep,
  include_directories: include_directories('../include'),
  build_by_default: get_option('build_tests'),
)
test('i18n API validation and source fallback', api_test)

direction_test = executable(
  'plainroot-i18n-direction-tests',
  'direction_test.cpp',
  link_with: i18n_library,
  dependencies: core_dep,
  include_directories: include_directories('../include'),
  build_by_default: get_option('build_tests'),
)
test('i18n active layout direction', direction_test)

direction_c_test = executable(
  'plainroot-i18n-direction-c-tests',
  'direction_c_test.c',
  link_with: i18n_library,
  dependencies: core_dep,
  include_directories: include_directories('../include'),
  build_by_default: get_option('build_tests'),
)
test('i18n C API layout direction', direction_c_test)

subdir('po')

catalog_test = executable(
  'plainroot-i18n-catalog-tests',
  'catalog_test.cpp',
  link_with: i18n_library,
  dependencies: core_dep,
  include_directories: include_directories('../include'),
  build_by_default: get_option('build_tests'),
)

catalog_root = meson.project_build_root() / 'tests' / 'po'
foreach locale_case : [
  ['de', 'de_DE.UTF-8', 'de-DE'],
  ['ru', 'ru_RU.UTF-8', 'ru-RU'],
  ['ar', 'ar_EG.UTF-8', 'ar-EG'],
  ['he', 'he_IL.UTF-8', 'he-IL'],
]
  test(
    'i18n catalog lookups ' + locale_case[0],
    catalog_test,
    args: [locale_case[1], locale_case[2], locale_case[0], catalog_root],
    env: ['LANGUAGE=' + locale_case[0]],
  )
endforeach
