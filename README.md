# plainroot-i18n

`plainroot-i18n` provides process message-locale initialization and gettext
catalog lookup through a versioned C API. It does not own application wording
or translation files: each application and user-facing library owns its own
gettext domain and PO catalogs.

ABI v1 initializes `LC_MESSAGES` and binds domains before worker threads,
supports one active message locale per process, binds explicit domains to an
absolute locale root, and provides plain, contextual, plural, and
contextual-plural lookup. Translation results are borrowed UTF-8 strings.
Missing catalog entries fall back to the original message. ABI v1 does not
support runtime locale changes. It formats decimal numbers using ICU locale
data, including locale numbering systems and decimal/group separators.

The API also provides the active locale's common layout direction and a
language-tag query for component-specific language overrides. ICU locale data
resolves script and region subtags, so `az-Arab` is RTL while `ar-Latn` is LTR.
Malformed or unsupported tags default to LTR. Applications may override
direction for individual components, such as embedded text with a different
language from the application locale.

Consumers should call `plainroot_i18n_initialize_v1` during application startup,
then bind each owned domain with `plainroot_i18n_bind_domain_v1`. Passing a null
locale root uses `PLAINROOT_I18N_LOCALE_DIR`, if set, or the configured install
locale directory. Workspace staged runs set the override to the staged
`share/locale` tree.

For gettext extraction with xgettext, use these keyword specifications:

```text
--keyword=plainroot_i18n_gettext_v1:2
--keyword=plainroot_i18n_pgettext_v1:2c,3
--keyword=plainroot_i18n_ngettext_v1:2,3
--keyword=plainroot_i18n_npgettext_v1:2c,3,4
```

ICU4C is a private runtime dependency. Its locale data supplies the base for
direction and number formatting. Gettext
continues to own translated messages and catalog plural selection. ICU's C++
types stay behind the Plainroot C ABI.

The project uses ICU4C, gettext's installed runtime (`libintl`, which libc
provides on some systems), and Meson/pkg-config metadata. `xgettext`, `msgfmt`,
and `msgmerge` are catalog tooling, not runtime library dependencies.

## License

Copyright © 2026 Alexei Nasra. This project is licensed under the GNU Lesser
General Public License, version 3 or any later version. See [LICENSE](LICENSE)
and [COPYING](COPYING).
