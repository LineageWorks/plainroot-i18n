project(
  'plainroot-i18n',
  ['c', 'cpp'],
  version: '0.1.0',
  license: 'LGPL-3.0-or-later',
  license_files: ['LICENSE', 'COPYING'],
  meson_version: '>= 1.3.0',
  default_options: [
    'warning_level=3',
    'cpp_std=c++23',
    'default_library=shared',
  ],
)

core_dep = dependency('plainroot-core', version: '>= 0.1.0')
icu_uc_dep = dependency('icu-uc')
icu_dep = dependency('icu-i18n')
cpp = meson.get_compiler('cpp')
intl_dep = cpp.find_library('intl', required: false)
intl_dependencies = []
if intl_dep.found()
  intl_dependencies += [intl_dep]
endif
if not cpp.has_function('dgettext', prefix: '#include <libintl.h>',
                        dependencies: intl_dependencies)
  error('gettext runtime with dgettext is required')
endif

locale_dir = join_paths(get_option('prefix'), get_option('localedir'))
i18n_library = library(
  'plainroot-i18n',
  'src/i18n.cpp',
  dependencies: [core_dep, icu_uc_dep, icu_dep] + intl_dependencies,
  include_directories: include_directories('include'),
  cpp_args: [
    '-DPLAINROOT_I18N_BUILD',
    '-DPLAINROOT_I18N_DEFAULT_LOCALE_DIR="' + locale_dir + '"',
    '-fvisibility-inlines-hidden',
  ],
  version: meson.project_version(),
  soversion: '0',
  gnu_symbol_visibility: 'hidden',
  link_args: ['-Wl,--version-script=' +
    (meson.current_source_dir() / 'plainroot-i18n.map')],
  link_depends: files('plainroot-i18n.map'),
  install: true,
)

install_headers(
  'include/plainroot/i18n/i18n.h',
  subdir: 'plainroot/i18n',
)

pkg = import('pkgconfig')
pkg.generate(
  i18n_library,
  name: 'plainroot-i18n',
  description: 'Locale metadata and gettext catalog lookup for PlainrootDE',
  version: meson.project_version(),
  subdirs: '.',
  requires: ['plainroot-core >= 0.1.0'],
  requires_private: ['icu-i18n', 'icu-uc'],
  libraries_private: intl_dep.found() ? ['intl'] : [],
)

subdir('tests')
