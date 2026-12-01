#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstring>
#include <iostream>
#include <limits>
#include <vector>

namespace {

int failures = 0;

void check(bool condition, const char* description) {
  if (condition) return;
  std::cerr << "FAIL: " << description << '\n';
  ++failures;
}

}  // namespace

int main() {
  check(plainroot_i18n_abi_version() == PLAINROOT_I18N_ABI_VERSION,
        "reports the public ABI version");
  check(plainroot_i18n_language_tag_v1() == nullptr,
        "has no language tag before initialization");
  check(plainroot_i18n_get_layout_direction_v1() ==
            PLAINROOT_I18N_LAYOUT_DIRECTION_LTR,
        "defaults to LTR before initialization");
  check(plainroot_i18n_get_layout_direction_for_tag_v1(nullptr) ==
            PLAINROOT_I18N_LAYOUT_DIRECTION_LTR,
        "defaults to LTR for a missing tag");

  struct DirectionCase {
    const char* tag;
    plainroot_i18n_layout_direction_v1 direction;
  };
  constexpr DirectionCase direction_cases[] = {
      {"en-US", PLAINROOT_I18N_LAYOUT_DIRECTION_LTR},
      {"de-DE", PLAINROOT_I18N_LAYOUT_DIRECTION_LTR},
      {"ru-RU", PLAINROOT_I18N_LAYOUT_DIRECTION_LTR},
      {"ar", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"ar-EG", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"he-IL", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"fa-IR", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"ur-PK", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"az-Arab", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"ar-Latn", PLAINROOT_I18N_LAYOUT_DIRECTION_LTR},
      {"en-Arab", PLAINROOT_I18N_LAYOUT_DIRECTION_RTL},
      {"en-u-nu-arab", PLAINROOT_I18N_LAYOUT_DIRECTION_LTR},
      {"not_a_tag", PLAINROOT_I18N_LAYOUT_DIRECTION_LTR},
  };
  for (const auto& test_case : direction_cases) {
    check(plainroot_i18n_get_layout_direction_for_tag_v1(test_case.tag) ==
              test_case.direction,
          "derives direction from common language and script subtags");
  }

  const double largest = std::numeric_limits<double>::max();
  size_t length = 0;
  check(plainroot_i18n_format_number_for_tag_v1(
            "en-u-nu-mathbold", largest, 1, 0, 0, 0, nullptr, 0, &length) ==
            PLAINROOT_I18N_RESULT_INSUFFICIENT_SPACE && length == 309 * 4,
        "sizes large numbers using four-byte decimal digits");
  std::vector<char> number(length + 1);
  check(plainroot_i18n_format_number_for_tag_v1(
            "en-u-nu-mathbold", largest, 1, 0, 0, 0, number.data(),
            number.size(), &length) == PLAINROOT_I18N_RESULT_OK &&
            std::strlen(number.data()) == 309 * 4,
        "formats large numbers into the caller's sized buffer");

  std::array<char, 256> error{};
  check(plainroot_i18n_bind_domain_v1("test-domain", "/", error.data(),
                                    error.size()) ==
            PLAINROOT_I18N_RESULT_NOT_INITIALIZED,
        "requires initialization before domain binding");

  plainroot_i18n_options_v1 options{};
  options.struct_size = sizeof(options);
  options.locale_name = "invalid-plainroot-test-locale";
  check(plainroot_i18n_initialize_v1(&options, error.data(), error.size()) ==
            PLAINROOT_I18N_RESULT_UNSUPPORTED_LOCALE,
        "rejects an unavailable explicit locale without initializing");
  check(plainroot_i18n_language_tag_v1() == nullptr,
        "remains uninitialized after rejecting a locale");

  options.locale_name = "C";
  options.fallback_language_tag = "en-US";
  check(plainroot_i18n_initialize_v1(&options, error.data(), error.size()) ==
            PLAINROOT_I18N_RESULT_OK,
        "initializes with the C locale");
  const char* language_tag = plainroot_i18n_language_tag_v1();
  check(language_tag != nullptr && std::strcmp(language_tag, "en-US") == 0,
        "uses the configured fallback language tag for the C locale");
  check(plainroot_i18n_get_layout_direction_v1() ==
            PLAINROOT_I18N_LAYOUT_DIRECTION_LTR,
        "reports direction for the active fallback language");

  check(plainroot_i18n_bind_domain_v1("test-domain", "relative/path",
                                    error.data(), error.size()) ==
            PLAINROOT_I18N_RESULT_INVALID_ARGUMENT,
        "rejects a relative catalog directory");
  check(plainroot_i18n_bind_domain_v1("bad.domain", "/", error.data(),
                                    error.size()) ==
            PLAINROOT_I18N_RESULT_INVALID_ARGUMENT,
        "rejects an invalid domain name");
  check(plainroot_i18n_bind_domain_v1("test-domain", "/", error.data(),
                                    error.size()) == PLAINROOT_I18N_RESULT_OK,
        "binds a valid domain to an absolute catalog directory");
  check(plainroot_i18n_bind_domain_v1("test-domain", "/", error.data(),
                                    error.size()) == PLAINROOT_I18N_RESULT_OK,
        "allows an identical domain binding");
  check(plainroot_i18n_bind_domain_v1("test-domain", "/usr", error.data(),
                                    error.size()) ==
            PLAINROOT_I18N_RESULT_DOMAIN_CONFLICT,
        "rejects rebinding a domain to a different directory");

  constexpr char source[] = "A source message";
  check(std::strcmp(plainroot_i18n_gettext_v1("test-domain", source), source) ==
            0,
        "falls back to the source message when a catalog entry is absent");
  check(std::strcmp(plainroot_i18n_gettext_v1("unbound-domain", source),
                    source) == 0,
        "does not require binding a domain to use source text");
  check(std::strcmp(plainroot_i18n_pgettext_v1("test-domain", "button",
                                            source), source) == 0,
        "contextual lookup falls back to its source message");
  check(std::strcmp(plainroot_i18n_ngettext_v1("test-domain", "one item",
                                              "many items", 1),
                    "one item") == 0 &&
            std::strcmp(plainroot_i18n_ngettext_v1("test-domain", "one item",
                                                "many items", 2),
                        "many items") == 0,
        "plural lookup selects singular and plural source fallbacks");
  check(std::strcmp(plainroot_i18n_npgettext_v1(
                        "test-domain", "inventory", "one item",
                        "many items", 1),
                    "one item") == 0 &&
            std::strcmp(plainroot_i18n_npgettext_v1(
                            "test-domain", "inventory", "one item",
                            "many items", 2),
                        "many items") == 0,
        "contextual plural lookup selects source fallbacks");
  check(plainroot_i18n_initialize_v1(&options, error.data(), error.size()) ==
            PLAINROOT_I18N_RESULT_ALREADY_INITIALIZED,
        "rejects a second process-wide initialization");

  return failures == 0 ? 0 : 1;
}
