#include <plainroot/i18n/i18n.h>

#include <array>
#include <cstring>
#include <iostream>

int main() {
  std::array<char, 256> error{};
  plainroot_i18n_options_v1 options{};
  options.struct_size = sizeof(options);
  options.locale_name = "C";
  options.fallback_language_tag = "ar-EG";
  if (plainroot_i18n_initialize_v1(&options, error.data(), error.size()) !=
      PLAINROOT_I18N_RESULT_OK) {
    std::cerr << "FAIL: could not initialize the Arabic fallback locale: "
              << error.data() << '\n';
    return 1;
  }
  if (std::strcmp(plainroot_i18n_language_tag_v1(), "ar-EG") != 0) {
    std::cerr << "FAIL: active language tag did not use the Arabic fallback\n";
    return 1;
  }
  if (plainroot_i18n_get_layout_direction_v1() !=
      PLAINROOT_I18N_LAYOUT_DIRECTION_RTL) {
    std::cerr << "FAIL: active Arabic fallback direction was not RTL\n";
    return 1;
  }
  return 0;
}
