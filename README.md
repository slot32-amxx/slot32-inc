# slot32-inc

[![Download](https://img.shields.io/github/v/release/slot32-amxx/slot32-inc?label=download&color=ffb000)](https://github.com/slot32-amxx/slot32-inc/releases/latest)
[![AMX Mod X](https://img.shields.io/badge/AMX%20Mod%20X-1.9%20%7C%201.10-555)](#for-developers)
[![Build](https://github.com/slot32-amxx/slot32-inc/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/slot32-amxx/slot32-inc/actions/workflows/build.yml)

Include file with the code that all [Slot32](https://slot32-amxx.github.io) plugins share. It is compiled into every plugin.

**Server owners do not need it.** Download the plugins from the [website](https://slot32-amxx.github.io), they already contain everything.

## Shared settings

The plugins create `addons/amxmodx/configs/slot32.ini` on the first start. It applies to all Slot32 plugins on the server, changes take effect after a map change:

| Setting | Default | Description |
| --- | --- | --- |
| `console_ad` | `1` | A line with a link to the project in the console of the players, `0` to turn it off |
| `console_ad_interval` | `5` | Minutes between these lines, at least 1 |
| `chat_tag` | empty | One tag in the chat for all plugins, up to 31 bytes. The brackets are added by the plugins. Empty: every plugin has the tag from its own cvar, for example `rs_tag`. If it is set, these cvars are not used |

An existing file is never changed. To get a setting added by a newer version, add its line by hand or delete the file.

### Own texts and languages

An update replaces the language file of a plugin, for example `addons/amxmodx/data/lang/killfade.txt`. Write your own texts to a new file next to it, with `_custom` in the name: `killfade_custom.txt`. Updates never change this file, and the plugins do not create it.

```ini
[en]
KFD_MENU_TITLE = Screen color after a kill

[uk]
KFD_MENU_TITLE = Колір екрана після вбивства
```

- Your text is used instead of the official one. What your file does not have comes from the official file, so copy only the lines you want to change. After an update compare the two files if you want to translate new lines.
- A language is two letters in square brackets. You can add one that the plugin does not have.
- Keep `%s`, `%d` and the like, in the same order as in the official text. A percent sign is written `%%`.
- Save the file as UTF-8. Lines that start with `;` are comments.
- Changes take effect after a map change. With AMX Mod X 1.9 a language or a key that only your file had disappears after a restart of the server.

A line with a mistake is skipped and named in the log of AMX Mod X, the official text stays.

## For developers

Needs AMX Mod X 1.9 or newer, no modules. Every function is described in [slot32.inc](addons/amxmodx/scripting/include/slot32.inc).

| Function | Description |
| --- | --- |
| `s32_init` | Call once in `plugin_init`. Creates the cvar with the tag and starts the shared console line. Without parameters there is no such cvar, for plugins that print nothing to the chat |
| `s32_print` | Prints a chat message in the common style, in the language of each player |
| `s32_has_access` | Checks a player against the flags of an `_access` cvar, empty or `0` for everyone |
| `s32_register_dictionary` | Call in `plugin_init` instead of `register_dictionary` for the language file of the plugin. Also reads the own texts of the server owner from `<plugin>_custom.txt`, since 1.5.0 |
| `s32_menu_register`, `s32_menu_start`, `s32_menu_column`, `s32_menu_pages`, `s32_menu_info`, `s32_menu_item`, `s32_menu_gap`, `s32_menu_show` | A menu in the common look: the plugin gives the texts, the colors, brackets and numbers are added |
| `s32_menu_accent`, `s32_menu_note`, `s32_menu_box` | Mark a part of a text in a menu: important, in round or in square brackets |
| `S32_ITEM_NORMAL`, `S32_ITEM_CHOSEN`, `S32_ITEM_DANGER`, `S32_ITEM_DISABLED` | State of an item for `s32_menu_item` |
| `S32_KEY_ZERO`, `S32_KEY_PREVIOUS`, `S32_KEY_NEXT` | Keys `0`, `8. Back` and `9. More` in the handler of a menu. The first item is 0 |
| `S32_PAGE_ITEMS` | Items on one page of a menu with pages |
| `S32_VERSION` | Version of the file, `10203` is 1.2.3 |

Everything else in the file is internal and may change, including `s32_menu_text`, `s32_menu_add` and `s32_menu_turn`.

```pawn
#include <amxmodx>
#include <slot32>

#if S32_VERSION < 10000
	#error This plugin needs slot32.inc 1.0.0 or newer
#endif

public plugin_init()
{
	register_plugin("MyPlugin", "1.0.0", "belomaxorka");
	s32_init("mp_tag", "MyPlugin");
	AutoExecConfig(true, "myplugin");
}
```

A function is added only when two plugins need it. What a plugin could use in one version works the same way in all later ones, the files `tests/api_*.sma` watch over that.

## Building

Tests and releases are automated, see [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[MIT](LICENSE), Copyright (c) 2026 Roman Kelesidis ([belomaxorka](https://github.com/belomaxorka))

Trial line.
