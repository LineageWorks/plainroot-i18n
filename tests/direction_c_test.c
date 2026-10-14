#include <plainroot/i18n/i18n.h>

int main(void) {
  return plainroot_i18n_get_layout_direction_for_tag_v1("ar-EG") ==
                 PLAINROOT_I18N_LAYOUT_DIRECTION_RTL
             ? 0
             : 1;
}
