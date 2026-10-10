#ifndef LATTICE_I18N_I18N_H
#define LATTICE_I18N_I18N_H

#include <stddef.h>
#include <stdint.h>

#if defined _WIN32 || defined __CYGWIN__
#  ifdef LATTICE_I18N_BUILD
#    define LATTICE_I18N_API __declspec(dllexport)
#  else
#    define LATTICE_I18N_API __declspec(dllimport)
#  endif
#elif defined __GNUC__
#  define LATTICE_I18N_API __attribute__((visibility("default")))
#else
#  define LATTICE_I18N_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define LATTICE_I18N_ABI_VERSION 1u

typedef enum lattice_i18n_result_v1 {
  LATTICE_I18N_RESULT_OK = 0,
  LATTICE_I18N_RESULT_INVALID_ARGUMENT = 1,
  LATTICE_I18N_RESULT_ALREADY_INITIALIZED = 2,
  LATTICE_I18N_RESULT_UNSUPPORTED_LOCALE = 3,
  LATTICE_I18N_RESULT_NOT_INITIALIZED = 4,
  LATTICE_I18N_RESULT_DOMAIN_CONFLICT = 5,
  LATTICE_I18N_RESULT_OUT_OF_MEMORY = 6,
  LATTICE_I18N_RESULT_INTERNAL_ERROR = 7,
} lattice_i18n_result_v1;

typedef struct lattice_i18n_options_v1 {
  uint32_t struct_size;
  /* Optional POSIX locale name. NULL selects the session environment. */
  const char *locale_name;
  /* BCP 47 fallback used when the active locale is C or POSIX. */
  const char *fallback_language_tag;
} lattice_i18n_options_v1;

LATTICE_I18N_API uint32_t lattice_i18n_abi_version(void);

/* Initialize LC_MESSAGES once, before starting worker threads. Bind all
 * gettext domains before starting worker threads as well. The library
 * supports one active message locale per process in ABI v1. A repeated call
 * returns ALREADY_INITIALIZED. The function changes no other locale category.
 * If the session environment names an unavailable locale, it falls back to C
 * and returns OK; an explicitly requested unavailable locale is an error. */
LATTICE_I18N_API lattice_i18n_result_v1 lattice_i18n_initialize_v1(
    const lattice_i18n_options_v1 *options, char *error_buffer,
    size_t error_buffer_size);

/* Bind a gettext domain to a locale root. The root must be absolute and
 * contains <locale>/LC_MESSAGES/<domain>.mo. If locale_directory is NULL, use
 * LATTICE_I18N_LOCALE_DIR or the configured installation locale directory.
 * Binding the same domain to a different root returns DOMAIN_CONFLICT. */
LATTICE_I18N_API lattice_i18n_result_v1 lattice_i18n_bind_domain_v1(
    const char *domain, const char *locale_directory, char *error_buffer,
    size_t error_buffer_size);

/* The active language tag is normalized to BCP 47 for text layout. The
 * returned pointer is process-owned and remains valid until process exit.
 * Returns NULL before initialization. */
LATTICE_I18N_API const char *lattice_i18n_language_tag_v1(void);

/* Translation pointers are borrowed from the source message or catalog and
 * remain valid until process exit. Unbound domains and missing entries fall
 * back to the source text. Pass complete UTF-8 messages, not fragments. */
LATTICE_I18N_API const char *lattice_i18n_gettext_v1(
    const char *domain, const char *message);
LATTICE_I18N_API const char *lattice_i18n_pgettext_v1(
    const char *domain, const char *context, const char *message);
LATTICE_I18N_API const char *lattice_i18n_ngettext_v1(
    const char *domain, const char *singular, const char *plural,
    uint64_t count);
LATTICE_I18N_API const char *lattice_i18n_npgettext_v1(
    const char *domain, const char *context, const char *singular,
    const char *plural, uint64_t count);

#ifdef __cplusplus
}
#endif

#endif
