#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstring>
#include <iostream>
#include <string_view>

namespace {

struct PluralCase {
  uint64_t count;
  const char* form;
};

int fail(const char* message) {
  std::cerr << "FAIL: " << message << '\n';
  return 1;
}

bool equals(const char* actual, std::string_view expected) {
  return actual != nullptr && std::string_view(actual) == expected;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 5) {
    std::cerr << "usage: catalog_test LOCALE TAG LANGUAGE CATALOG_ROOT\n";
    return 2;
  }

  std::array<char, 256> error{};
  plainroot_i18n_options_v1 options{};
  options.struct_size = sizeof(options);
  options.locale_name = argv[1];
  options.fallback_language_tag = "en-US";
  if (plainroot_i18n_initialize_v1(&options, error.data(), error.size()) !=
      PLAINROOT_I18N_RESULT_OK)
    return fail("could not initialize the requested locale");
  if (!equals(plainroot_i18n_language_tag_v1(), argv[2]))
    return fail("normalized language tag did not match the requested locale");
  if (plainroot_i18n_bind_domain_v1("plainroot-i18n-tests", argv[4],
                                  error.data(), error.size()) !=
      PLAINROOT_I18N_RESULT_OK)
    return fail("could not bind the fixture catalog");

  const std::string_view language(argv[3]);
  const std::string expected_open = "open-" + std::string(language);
  if (!equals(plainroot_i18n_pgettext_v1("plainroot-i18n-tests", "menu", "Open"),
              expected_open))
    return fail("contextual lookup did not return its catalog translation");

  std::array<PluralCase, 6> cases{};
  size_t case_count = 0;
  if (language == "de") {
    cases = {{{1, "one"}, {2, "many"}}};
    case_count = 2;
  } else if (language == "ru") {
    cases = {{{1, "one"}, {2, "few"}, {5, "many"},
              {21, "one"}, {22, "few"}, {25, "many"}}};
    case_count = 6;
  } else if (language == "ar") {
    cases = {{{0, "zero"}, {1, "one"}, {2, "two"},
              {3, "few"}, {11, "many"}, {100, "other"}}};
    case_count = 6;
  } else if (language == "he") {
    cases = {{{1, "one"}, {2, "many"}}};
    case_count = 2;
  } else {
    return fail("unknown fixture language");
  }

  for (size_t index = 0; index < case_count; ++index) {
    const auto& test_case = cases[index];
    const std::string expected = std::string(argv[3]) + "-" + test_case.form;
    const std::string expected_context =
        std::string(argv[3]) + "-context-" + test_case.form;
    if (!equals(plainroot_i18n_ngettext_v1("plainroot-i18n-tests", "item",
                                         "items", test_case.count),
                expected))
      return fail("plural lookup selected the wrong language form");
    if (!equals(plainroot_i18n_npgettext_v1(
                    "plainroot-i18n-tests", "inventory", "widget", "widgets",
                    test_case.count),
                expected_context))
      return fail("contextual plural lookup selected the wrong language form");
  }

  constexpr char missing[] = "missing fixture message";
  if (!equals(plainroot_i18n_gettext_v1("plainroot-i18n-tests", missing), missing))
    return fail("missing catalog entries did not fall back to source text");
  if (!equals(plainroot_i18n_gettext_v1("unbound-test-domain", "Open"), "Open"))
    return fail("unbound domains did not remain isolated");
  return 0;
}
