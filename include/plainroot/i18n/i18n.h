/**
 * @file
 * @brief Locale metadata and gettext catalog lookup for Plainroot applications.
 *
 * Initialize the process locale before binding gettext domains. Each
 * application's catalog lives under its domain. A locale root contains
 * language directories and their LC_MESSAGES catalogs.
 */

#ifndef PLAINROOT_I18N_I18N_H
#define PLAINROOT_I18N_I18N_H

#include <stddef.h>
#include <stdint.h>

#if defined _WIN32 || defined __CYGWIN__
#  ifdef PLAINROOT_I18N_BUILD
#    define PLAINROOT_I18N_API __declspec(dllexport)
#  else
#    define PLAINROOT_I18N_API __declspec(dllimport)
#  endif
#elif defined __GNUC__
#  define PLAINROOT_I18N_API __attribute__((visibility("default")))
#else
#  define PLAINROOT_I18N_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define PLAINROOT_I18N_ABI_VERSION 1u

typedef enum plainroot_i18n_result_v1 {
  PLAINROOT_I18N_RESULT_OK = 0,
  PLAINROOT_I18N_RESULT_INVALID_ARGUMENT = 1,
  PLAINROOT_I18N_RESULT_ALREADY_INITIALIZED = 2,
  PLAINROOT_I18N_RESULT_UNSUPPORTED_LOCALE = 3,
  PLAINROOT_I18N_RESULT_NOT_INITIALIZED = 4,
  PLAINROOT_I18N_RESULT_DOMAIN_CONFLICT = 5,
  PLAINROOT_I18N_RESULT_OUT_OF_MEMORY = 6,
  PLAINROOT_I18N_RESULT_INTERNAL_ERROR = 7,
  PLAINROOT_I18N_RESULT_INSUFFICIENT_SPACE = 8,
} plainroot_i18n_result_v1;

typedef enum plainroot_i18n_layout_direction_v1 {
  PLAINROOT_I18N_LAYOUT_DIRECTION_LTR = 1,
  PLAINROOT_I18N_LAYOUT_DIRECTION_RTL = 2,
} plainroot_i18n_layout_direction_v1;

typedef struct plainroot_i18n_options_v1 {
  uint32_t struct_size;
  /** Optional POSIX locale name. NULL selects the session environment. */
  const char *locale_name;
  /** BCP 47 fallback used when the active locale is C or POSIX. */
  const char *fallback_language_tag;
} plainroot_i18n_options_v1;

PLAINROOT_I18N_API uint32_t plainroot_i18n_abi_version(void);

/** Initialize LC_MESSAGES once, before starting worker threads. Bind all
 * gettext domains before starting worker threads as well. The library
 * supports one active message locale per process in ABI v1. A repeated call
 * returns ALREADY_INITIALIZED. The function changes no other locale category.
 * If the session environment names an unavailable locale, it falls back to C
 * and returns OK; an explicitly requested unavailable locale is an error. */
PLAINROOT_I18N_API plainroot_i18n_result_v1 plainroot_i18n_initialize_v1(
    const plainroot_i18n_options_v1 *options, char *error_buffer,
    size_t error_buffer_size);

/** Bind a gettext domain to a locale root. The root must be absolute and
 * contains `<locale>/LC_MESSAGES/<domain>.mo`. If locale_directory is NULL, use
 * PLAINROOT_I18N_LOCALE_DIR or the configured installation locale directory.
 * Binding the same domain to a different root returns DOMAIN_CONFLICT. */
PLAINROOT_I18N_API plainroot_i18n_result_v1 plainroot_i18n_bind_domain_v1(
    const char *domain, const char *locale_directory, char *error_buffer,
    size_t error_buffer_size);

/** The active language tag is normalized to BCP 47 for text layout. The
 * returned pointer is process-owned and remains valid until process exit.
 * Returns NULL before initialization. */
PLAINROOT_I18N_API const char *plainroot_i18n_language_tag_v1(void);

/** Return the common layout direction for the active language. Before
 * initialization this returns LTR. The result is a locale-derived default;
 * applications may still override direction for individual components. */
PLAINROOT_I18N_API plainroot_i18n_layout_direction_v1
plainroot_i18n_get_layout_direction_v1(void);

/** Return the common layout direction for a BCP 47 language tag, using ICU's
 * locale data. Script and region subtags are resolved according to the locale
 * data. NULL or malformed tags default to LTR. */
PLAINROOT_I18N_API plainroot_i18n_layout_direction_v1
plainroot_i18n_get_layout_direction_for_tag_v1(const char *language_tag);

/** Format a finite decimal number using ICU locale data. A NULL language_tag
 * uses the active process locale and requires prior initialization. A
 * non-NULL BCP 47 tag can be used before initialization and may specify a
 * numbering system with a Unicode extension, for example "ar-EG-u-nu-latn".
 * Set minimum_integer_digits to 1 for ordinary numbers or a larger value for
 * zero-padded fields. Fraction digits are limited to 20. Set use_grouping to
 * zero for compact fields such as dates and times. output_length receives the
 * required UTF-8 byte count excluding the NUL terminator. If the output buffer
 * is too small, INSUFFICIENT_SPACE is returned and output_length is still set.
 * ICU formatting keeps its locale data and types private behind this API. */
PLAINROOT_I18N_API plainroot_i18n_result_v1
plainroot_i18n_format_number_for_tag_v1(
    const char *language_tag, double value, uint32_t minimum_integer_digits,
    uint32_t minimum_fraction_digits, uint32_t maximum_fraction_digits,
    uint32_t use_grouping, char *output_utf8, size_t output_capacity,
    size_t *output_length);

/** Translation pointers are borrowed from the source message or catalog and
 * remain valid until process exit. Unbound domains and missing entries fall
 * back to the source text. Pass complete UTF-8 messages, not fragments. */
PLAINROOT_I18N_API const char *plainroot_i18n_gettext_v1(
    const char *domain, const char *message);
PLAINROOT_I18N_API const char *plainroot_i18n_pgettext_v1(
    const char *domain, const char *context, const char *message);
PLAINROOT_I18N_API const char *plainroot_i18n_ngettext_v1(
    const char *domain, const char *singular, const char *plural,
    uint64_t count);
PLAINROOT_I18N_API const char *plainroot_i18n_npgettext_v1(
    const char *domain, const char *context, const char *singular,
    const char *plural, uint64_t count);

#ifdef __cplusplus
}
#endif

#endif
