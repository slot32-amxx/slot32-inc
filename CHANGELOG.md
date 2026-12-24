# Changelog

Versions follow [semantic versioning](https://semver.org).

## 1.4.0 - 2026-12-24

Plugins only have to be built again.

### Changed

- `s32_init` can be called without parameters. A plugin that prints nothing to the chat then has no cvar with a tag, which would do nothing.

## 1.3.0 - 2026-12-24

Plugins only have to be built again.

### Added

- `s32_menu_pages`: long lists in menus are divided into pages with "8. Back" and "9. More".

## 1.2.0 - 2026-12-24

Plugins only have to be built again.

### Added

- `s32_has_access`: checks a player against the flags of an `_access` cvar. Empty or `0` means everyone.
- `s32_menu_register`, `s32_menu_start`, `s32_menu_show` and other `s32_menu_` functions: menus that look the same in all plugins.

## 1.1.0 - 2026-12-24

Plugins only have to be built again.

### Added

- `chat_tag` in `configs/slot32.ini`: one tag in the chat for all Slot32 plugins on the server. Empty by default, then every plugin has its own tag as before. A file that already exists is not changed, add the line by hand.

## 1.0.0 - 2026-12-23

### Added

- `s32_init`: creates the cvar with the tag and starts one console line with a link to the project, shared by all Slot32 plugins on the server.
- `s32_print`: chat messages in the common style, to one player or to everyone, each in their own language.
- `S32_VERSION`: a plugin can refuse to build with a version that is too old.
- `configs/slot32.ini`: turns the console line off and changes its interval for all plugins at once.
