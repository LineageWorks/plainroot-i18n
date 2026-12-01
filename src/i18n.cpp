#include <plainroot/i18n/i18n.h>

#include <libintl.h>

#include <plainroot/core/log.hpp>

#include <unicode/uloc.h>
#include <unicode/unum.h>
#include <unicode/ustring.h>
#include <unicode/utypes.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <locale.h>
#include <memory>
#include <mutex>
#include <new>
#include <string>
#include <string_view>
#include <unordered_map>

namespace {

struct RuntimeState {
  std::mutex mutex;
  bool initialized = false;
  std::string locale_name;
  std::string language_tag;
  plainroot_i18n_layout_direction_v1 layout_direction =
      PLAINROOT_I18N_LAYOUT_DIRECTION_LTR;
  std::string fallback_language_tag = "en-US";
  std::unordered_map<std::string, std::string> domains;
};

RuntimeState& runtime() {
  static RuntimeState state;
  return state;
}

void set_error(char* output, size_t size, const char* message) {
  if (output == nullptr || size == 0) return;
  std::snprintf(output, size, "%s", message);
}

bool valid_language_tag(std::string_view tag) {
  if (tag.empty() || tag.size() > 63 || tag.front() == '-' ||
      tag.back() == '-')
    return false;
  size_t start = 0;
  size_t part_index = 0;
  while (start < tag.size()) {
    const size_t end = tag.find('-', start);
    const size_t length = (end == std::string_view::npos ? tag.size() : end) - start;
    if (length == 0 || length > 8 || (part_index == 0 && length < 2))
      return false;
    for (size_t index = start; index < start + length; ++index) {
      const auto character = static_cast<unsigned char>(tag[index]);
      if (part_index == 0) {
        if (!std::isalpha(character)) return false;
      } else if (!std::isalnum(character)) {
        return false;
      }
    }
    ++part_index;
    if (end == std::string_view::npos) break;
    start = end + 1;
  }
  return true;
}

plainroot_i18n_layout_direction_v1 layout_direction_for_tag(
    std::string_view tag) {
  if (!valid_language_tag(tag)) return PLAINROOT_I18N_LAYOUT_DIRECTION_LTR;
  const std::string language_tag(tag);
  std::array<char, ULOC_FULLNAME_CAPACITY> locale_id{};
  int32_t parsed_length = 0;
  UErrorCode status = U_ZERO_ERROR;
  const int32_t locale_length = uloc_forLanguageTag(
      language_tag.c_str(), locale_id.data(),
      static_cast<int32_t>(locale_id.size()), &parsed_length, &status);
  if (U_FAILURE(status) ||
      parsed_length != static_cast<int32_t>(language_tag.size()) ||
      locale_length < 0 ||
      locale_length >= static_cast<int32_t>(locale_id.size()))
    return PLAINROOT_I18N_LAYOUT_DIRECTION_LTR;
  return uloc_isRightToLeft(locale_id.data())
             ? PLAINROOT_I18N_LAYOUT_DIRECTION_RTL
             : PLAINROOT_I18N_LAYOUT_DIRECTION_LTR;
}

bool locale_id_for_tag(std::string_view tag,
                       std::array<char, ULOC_FULLNAME_CAPACITY>* locale_id) {
  if (locale_id == nullptr || !valid_language_tag(tag)) return false;
  const std::string language_tag(tag);
  int32_t parsed_length = 0;
  UErrorCode status = U_ZERO_ERROR;
  const int32_t locale_length = uloc_forLanguageTag(
      language_tag.c_str(), locale_id->data(),
      static_cast<int32_t>(locale_id->size()), &parsed_length, &status);
  return U_SUCCESS(status) &&
      parsed_length == static_cast<int32_t>(language_tag.size()) &&
      locale_length >= 0 &&
      locale_length < static_cast<int32_t>(locale_id->size());
}

struct NumberFormatCache {
  std::string locale_id;
  uint32_t minimum_integer_digits = 0;
  uint32_t minimum_fraction_digits = 0;
  uint32_t maximum_fraction_digits = 0;
  uint32_t use_grouping = 0;
  bool initialized = false;
  std::unique_ptr<UNumberFormat, decltype(&unum_close)> formatter{
      nullptr, &unum_close};
};

UNumberFormat* cached_number_formatter(
    const char* locale_id, uint32_t minimum_integer_digits,
    uint32_t minimum_fraction_digits, uint32_t maximum_fraction_digits,
    uint32_t use_grouping, UErrorCode* status) {
  static thread_local NumberFormatCache cache;
  if (cache.initialized && cache.locale_id == locale_id &&
      cache.minimum_integer_digits == minimum_integer_digits &&
      cache.minimum_fraction_digits == minimum_fraction_digits &&
      cache.maximum_fraction_digits == maximum_fraction_digits &&
      cache.use_grouping == use_grouping) {
    *status = U_ZERO_ERROR;
    return cache.formatter.get();
  }

  std::unique_ptr<UNumberFormat, decltype(&unum_close)> formatter(
      unum_open(UNUM_DECIMAL, nullptr, 0, locale_id, nullptr, status),
      &unum_close);
  if (U_FAILURE(*status) || formatter == nullptr) return nullptr;
  unum_setAttribute(formatter.get(), UNUM_GROUPING_USED,
                    use_grouping != 0 ? 1 : 0);
  unum_setAttribute(formatter.get(), UNUM_MIN_INTEGER_DIGITS,
                    static_cast<int32_t>(minimum_integer_digits == 0
                        ? 1 : minimum_integer_digits));
  unum_setAttribute(formatter.get(), UNUM_MIN_FRACTION_DIGITS,
                    static_cast<int32_t>(minimum_fraction_digits));
  unum_setAttribute(formatter.get(), UNUM_MAX_FRACTION_DIGITS,
                    static_cast<int32_t>(maximum_fraction_digits));

  cache.locale_id = locale_id;
  cache.minimum_integer_digits = minimum_integer_digits;
  cache.minimum_fraction_digits = minimum_fraction_digits;
  cache.maximum_fraction_digits = maximum_fraction_digits;
  cache.use_grouping = use_grouping;
  cache.formatter = std::move(formatter);
  cache.initialized = true;
  return cache.formatter.get();
}

bool valid_domain(std::string_view domain) {
  if (domain.empty() || domain.size() > 127) return false;
  for (const unsigned char character : domain) {
    if (!((character >= 'a' && character <= 'z') ||
          (character >= 'A' && character <= 'Z') ||
          (character >= '0' && character <= '9') || character == '_' ||
          character == '-'))
      return false;
  }
  return true;
}

std::string normalize_locale(std::string_view locale,
                             std::string_view fallback) {
  const auto modifier = locale.find('@');
  std::string_view modifier_name;
  if (modifier != std::string_view::npos) {
    modifier_name = locale.substr(modifier + 1);
    locale = locale.substr(0, modifier);
  }
  const auto encoding = locale.find('.');
  if (encoding != std::string_view::npos) locale = locale.substr(0, encoding);
  if (locale == "C" || locale == "POSIX" || locale.empty())
    return std::string(fallback);

  std::string result;
  size_t part_index = 0;
  size_t start = 0;
  while (start <= locale.size()) {
    const size_t end = locale.find('_', start);
    const size_t length = (end == std::string_view::npos ? locale.size() : end) - start;
    if (length == 0) return std::string(fallback);
    std::string part(locale.substr(start, length));
    for (char& character : part) {
      const auto value = static_cast<unsigned char>(character);
      if (!((value >= 'a' && value <= 'z') ||
            (value >= 'A' && value <= 'Z') ||
            (value >= '0' && value <= '9')))
        return std::string(fallback);
    }
    if (!result.empty()) result.push_back('-');
    if (part_index == 0) {
      for (char& character : part)
        character = static_cast<char>(std::tolower(
            static_cast<unsigned char>(character)));
    } else if (part.size() == 4) {
      part[0] = static_cast<char>(std::toupper(
          static_cast<unsigned char>(part[0])));
      for (size_t index = 1; index < part.size(); ++index)
        part[index] = static_cast<char>(std::tolower(
            static_cast<unsigned char>(part[index])));
    } else if (part.size() == 2 || (part.size() == 3 &&
                                    std::isdigit(static_cast<unsigned char>(part[0])))) {
      for (char& character : part)
        character = static_cast<char>(std::toupper(
            static_cast<unsigned char>(character)));
    } else {
      for (char& character : part)
        character = static_cast<char>(std::tolower(
            static_cast<unsigned char>(character)));
    }
    result += part;
    ++part_index;
    if (end == std::string_view::npos) break;
    start = end + 1;
  }

  if (modifier_name == "latin" || modifier_name == "Latn") {
    const size_t first_dash = result.find('-');
    if (first_dash == std::string::npos)
      result += "-Latn";
    else
      result.insert(first_dash, "-Latn");
  }
  return valid_language_tag(result) ? result : std::string(fallback);
}

bool absolute_path(std::string_view path) {
  return !path.empty() && path.front() == '/' &&
         path.find('\0') == std::string_view::npos;
}

const char* resolve_locale_directory(const char* supplied,
                                     std::string* resolved) {
  if (supplied != nullptr) {
    if (!absolute_path(supplied)) return nullptr;
    *resolved = supplied;
    return resolved->c_str();
  }
  const char* override_directory = std::getenv("PLAINROOT_I18N_LOCALE_DIR");
  if (override_directory != nullptr && override_directory[0] != '\0') {
    if (!absolute_path(override_directory)) return nullptr;
    *resolved = override_directory;
  } else {
    *resolved = PLAINROOT_I18N_DEFAULT_LOCALE_DIR;
  }
  if (!absolute_path(*resolved)) return nullptr;
  return resolved->c_str();
}

bool domain_bound(const char* domain) {
  auto& state = runtime();
  std::lock_guard lock(state.mutex);
  return state.initialized && state.domains.contains(domain);
}

const char* fallback_plural(const char* singular, const char* plural,
                            uint64_t count) {
  return count == 1 ? singular : plural;
}

}  // namespace

extern "C" {

uint32_t plainroot_i18n_abi_version(void) { return PLAINROOT_I18N_ABI_VERSION; }

plainroot_i18n_result_v1 plainroot_i18n_initialize_v1(
    const plainroot_i18n_options_v1* options, char* error_buffer,
    size_t error_buffer_size) {
  if (options == nullptr || options->struct_size < sizeof(*options)) {
    set_error(error_buffer, error_buffer_size, "invalid localization options");
    return PLAINROOT_I18N_RESULT_INVALID_ARGUMENT;
  }
  if (options->fallback_language_tag != nullptr &&
      !valid_language_tag(options->fallback_language_tag)) {
    set_error(error_buffer, error_buffer_size,
              "fallback language tag must be a valid BCP 47 tag");
    return PLAINROOT_I18N_RESULT_INVALID_ARGUMENT;
  }

  auto& state = runtime();
  std::lock_guard lock(state.mutex);
  if (state.initialized) {
    set_error(error_buffer, error_buffer_size,
              "localization runtime is already initialized");
    return PLAINROOT_I18N_RESULT_ALREADY_INITIALIZED;
  }
  const char* selected = setlocale(LC_MESSAGES,
                                   options->locale_name == nullptr
                                       ? ""
                                       : options->locale_name);
  if (selected == nullptr && options->locale_name != nullptr) {
    set_error(error_buffer, error_buffer_size,
              "requested message locale is not installed");
    return PLAINROOT_I18N_RESULT_UNSUPPORTED_LOCALE;
  }
  if (selected == nullptr) {
    selected = setlocale(LC_MESSAGES, "C");
    (void)plainroot::core::logging::write(
        PLAINROOT_LOG_LEVEL_WARN, "plainroot-i18n",
        "session message locale is unavailable; using C locale");
  }
  if (selected == nullptr) {
    set_error(error_buffer, error_buffer_size,
              "unable to select a message locale");
    return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;
  }

  try {
    state.locale_name = selected;
    state.fallback_language_tag = options->fallback_language_tag == nullptr
                                      ? "en-US"
                                      : options->fallback_language_tag;
    state.language_tag = normalize_locale(state.locale_name,
                                          state.fallback_language_tag);
    state.layout_direction = layout_direction_for_tag(state.language_tag);
    state.initialized = true;
  } catch (const std::bad_alloc&) {
    set_error(error_buffer, error_buffer_size,
              "unable to allocate localization state");
    return PLAINROOT_I18N_RESULT_OUT_OF_MEMORY;
  }
  set_error(error_buffer, error_buffer_size, "");
  return PLAINROOT_I18N_RESULT_OK;
}

plainroot_i18n_result_v1 plainroot_i18n_bind_domain_v1(
    const char* domain, const char* locale_directory, char* error_buffer,
    size_t error_buffer_size) {
  if (domain == nullptr || !valid_domain(domain)) {
    set_error(error_buffer, error_buffer_size, "invalid gettext domain");
    return PLAINROOT_I18N_RESULT_INVALID_ARGUMENT;
  }
  auto& state = runtime();
  std::lock_guard lock(state.mutex);
  if (!state.initialized) {
    set_error(error_buffer, error_buffer_size,
              "initialize localization before binding a domain");
    return PLAINROOT_I18N_RESULT_NOT_INITIALIZED;
  }
  std::string directory;
  const char* resolved_directory =
      resolve_locale_directory(locale_directory, &directory);
  if (resolved_directory == nullptr) {
    set_error(error_buffer, error_buffer_size,
              "locale directory must be an absolute path");
    return PLAINROOT_I18N_RESULT_INVALID_ARGUMENT;
  }
  const auto existing = state.domains.find(domain);
  if (existing != state.domains.end()) {
    if (existing->second == resolved_directory) {
      set_error(error_buffer, error_buffer_size, "");
      return PLAINROOT_I18N_RESULT_OK;
    }
    set_error(error_buffer, error_buffer_size,
              "gettext domain is already bound to another directory");
    return PLAINROOT_I18N_RESULT_DOMAIN_CONFLICT;
  }
  std::unordered_map<std::string, std::string>::iterator inserted;
  try {
    inserted = state.domains.emplace(domain, resolved_directory).first;
  } catch (const std::bad_alloc&) {
    set_error(error_buffer, error_buffer_size,
              "unable to allocate gettext domain state");
    return PLAINROOT_I18N_RESULT_OUT_OF_MEMORY;
  }
  if (bindtextdomain(domain, resolved_directory) == nullptr ||
      bind_textdomain_codeset(domain, "UTF-8") == nullptr) {
    state.domains.erase(inserted);
    set_error(error_buffer, error_buffer_size,
              "gettext could not bind the domain");
    return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;
  }
  set_error(error_buffer, error_buffer_size, "");
  return PLAINROOT_I18N_RESULT_OK;
}

const char* plainroot_i18n_language_tag_v1(void) {
  auto& state = runtime();
  std::lock_guard lock(state.mutex);
  return state.initialized ? state.language_tag.c_str() : nullptr;
}

plainroot_i18n_layout_direction_v1 plainroot_i18n_get_layout_direction_v1(void) {
  auto& state = runtime();
  std::lock_guard lock(state.mutex);
  return state.initialized ? state.layout_direction
                           : PLAINROOT_I18N_LAYOUT_DIRECTION_LTR;
}

plainroot_i18n_layout_direction_v1
plainroot_i18n_get_layout_direction_for_tag_v1(const char* language_tag) {
  return language_tag == nullptr
             ? PLAINROOT_I18N_LAYOUT_DIRECTION_LTR
             : layout_direction_for_tag(language_tag);
}

plainroot_i18n_result_v1 plainroot_i18n_format_number_for_tag_v1(
    const char* language_tag, double value, uint32_t minimum_integer_digits,
    uint32_t minimum_fraction_digits, uint32_t maximum_fraction_digits,
    uint32_t use_grouping, char* output_utf8, size_t output_capacity,
    size_t* output_length) {
  if (output_length != nullptr) *output_length = 0;
  if (output_utf8 != nullptr && output_capacity != 0) output_utf8[0] = '\0';
  if (!std::isfinite(value) || minimum_integer_digits > 32 ||
      minimum_fraction_digits > maximum_fraction_digits ||
      maximum_fraction_digits > 20 || use_grouping > 1 ||
      (output_utf8 == nullptr && output_capacity != 0) ||
      output_length == nullptr)
    return PLAINROOT_I18N_RESULT_INVALID_ARGUMENT;

  try {
    std::string selected_tag;
    if (language_tag == nullptr) {
      auto& state = runtime();
      std::lock_guard lock(state.mutex);
      if (!state.initialized) return PLAINROOT_I18N_RESULT_NOT_INITIALIZED;
      selected_tag = state.language_tag;
    } else {
      selected_tag = language_tag;
    }

    std::array<char, ULOC_FULLNAME_CAPACITY> locale_id{};
    if (!locale_id_for_tag(selected_tag, &locale_id))
      return PLAINROOT_I18N_RESULT_INVALID_ARGUMENT;

    UErrorCode status = U_ZERO_ERROR;
    UNumberFormat* formatter = cached_number_formatter(
        locale_id.data(), minimum_integer_digits, minimum_fraction_digits,
        maximum_fraction_digits, use_grouping, &status);
    if (U_FAILURE(status) || formatter == nullptr)
      return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;

    std::array<UChar, 512> local_buffer{};
    UChar* formatted = local_buffer.data();
    std::basic_string<UChar> extended_buffer;
    status = U_ZERO_ERROR;
    int32_t formatted_length = unum_formatDouble(
        formatter, value, formatted, static_cast<int32_t>(local_buffer.size()),
        nullptr, &status);
    if (status == U_BUFFER_OVERFLOW_ERROR) {
      extended_buffer.resize(formatted_length);
      formatted = extended_buffer.data();
      status = U_ZERO_ERROR;
      formatted_length = unum_formatDouble(formatter, value, formatted,
                                           formatted_length, nullptr, &status);
    }
    if (U_FAILURE(status) || formatted_length < 0)
      return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;

    int32_t utf8_length = 0;
    status = U_ZERO_ERROR;
    (void)u_strToUTF8(nullptr, 0, &utf8_length, formatted,
                      formatted_length, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status))
      return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;
    if (utf8_length < 0) return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;
    *output_length = static_cast<size_t>(utf8_length);
    if (output_utf8 == nullptr || output_capacity <= *output_length)
      return PLAINROOT_I18N_RESULT_INSUFFICIENT_SPACE;

    status = U_ZERO_ERROR;
    const auto destination_capacity = static_cast<int32_t>(std::min(
        output_capacity, static_cast<size_t>(INT32_MAX)));
    u_strToUTF8(output_utf8, destination_capacity, nullptr,
                formatted, formatted_length, &status);
    if (U_FAILURE(status)) {
      output_utf8[0] = '\0';
      return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;
    }
    return PLAINROOT_I18N_RESULT_OK;
  } catch (const std::bad_alloc&) {
    return PLAINROOT_I18N_RESULT_OUT_OF_MEMORY;
  } catch (...) {
    return PLAINROOT_I18N_RESULT_INTERNAL_ERROR;
  }
}

const char* plainroot_i18n_gettext_v1(const char* domain,
                                    const char* message) {
  if (domain == nullptr || message == nullptr || !domain_bound(domain))
    return message;
  return dgettext(domain, message);
}

const char* plainroot_i18n_pgettext_v1(const char* domain, const char* context,
                                     const char* message) {
  if (domain == nullptr || context == nullptr || message == nullptr ||
      !domain_bound(domain))
    return message;
  try {
    std::string key(context);
    key.push_back('\004');
    key += message;
    const char* translation = dgettext(domain, key.c_str());
    return std::strcmp(translation, key.c_str()) == 0 ? message : translation;
  } catch (const std::bad_alloc&) {
    return message;
  }
}

const char* plainroot_i18n_ngettext_v1(const char* domain, const char* singular,
                                     const char* plural, uint64_t count) {
  if (singular == nullptr || plural == nullptr || domain == nullptr ||
      count > ULONG_MAX || !domain_bound(domain))
    return singular == nullptr || plural == nullptr
               ? singular
               : fallback_plural(singular, plural, count);
  return dngettext(domain, singular, plural, static_cast<unsigned long>(count));
}

const char* plainroot_i18n_npgettext_v1(const char* domain,
                                      const char* context,
                                      const char* singular,
                                      const char* plural, uint64_t count) {
  if (domain == nullptr || context == nullptr || singular == nullptr ||
      plural == nullptr || count > ULONG_MAX || !domain_bound(domain))
    return singular == nullptr || plural == nullptr
               ? singular
               : fallback_plural(singular, plural, count);
  try {
    std::string key(context);
    key.push_back('\004');
    key += singular;
    const char* translation = dngettext(
        domain, key.c_str(), plural, static_cast<unsigned long>(count));
    return std::strcmp(translation, key.c_str()) == 0
               ? fallback_plural(singular, plural, count)
               : translation;
  } catch (const std::bad_alloc&) {
    return fallback_plural(singular, plural, count);
  }
}

}  // extern "C"
