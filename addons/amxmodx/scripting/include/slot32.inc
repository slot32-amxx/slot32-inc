// Copyright (c) 2026 Roman Kelesidis (belomaxorka)
// Released under the MIT License
//
// Shared code of the Slot32 plugins. It is compiled into every plugin:
// nothing has to be installed on the server for it.
//
// Requires AMX Mod X 1.9 or newer.
//
// For plugins: S32_VERSION, s32_init(), s32_print(), s32_has_access(), s32_menu_*(). Everything else is internal and may change.

#if defined _slot32_included
	#endinput
#endif
#define _slot32_included

#include <amxmodx>

/**
 * Version of this file: major * 10000 + minor * 100 + patch.
 *
 * A plugin states the oldest version it can be built with:
 *
 *     #if S32_VERSION < 10000
 *         #error This plugin needs slot32.inc 1.0.0 or newer
 *     #endif
 */
#define S32_VERSION 10100

stock g_szS32Tag[32];
stock g_szS32SharedTag[32];

/**
 * Prepares everything the plugins of the line have in common. Call it once in plugin_init(), before AutoExecConfig():
 *
 * - creates the cvar with the tag that s32_print() puts before the messages. The owner of the server can replace
 *   the tags of all plugins with one, "chat_tag" in configs/slot32.ini;
 * - starts the console message with a link to the project, one for all plugins on the server.
 *
 * What is added to it later works in every plugin without changes in its source.
 *
 * @param szTagCvar     Name of the tag cvar, "<prefix>_tag"
 * @param szTag         Default tag, usually the name of the plugin, up to 31 bytes
 */
stock s32_init(const szTagCvar[], const szTag[])
{
	bind_pcvar_string(create_cvar(szTagCvar, szTag, _, "Tag before the messages, without the brackets, empty for no tag"), g_szS32Tag, charsmax(g_szS32Tag));
	s32_start_ad();
}

/**
 * Prints a chat message in the common style: [Tag] message.
 * The brackets have the default color, the tag is green, the message has the color of the reader's team.
 *
 * @param id            Player index, 0 for everyone. Each player reads the message in their own language
 * @param szFormat      Format string, "%l" for the language keys
 * @param ...           Format parameters
 */
stock s32_print(const id, const szFormat[], any:...)
{
	new szMessage[192], szTag[32];
	new iFirst = id ? id : 1;
	new iLast = id ? id : MaxClients;

	s32_get_tag(szTag, charsmax(szTag));

	for (new iPlayer = iFirst; iPlayer <= iLast; iPlayer++)
	{
		if (!is_user_connected(iPlayer) || is_user_bot(iPlayer))
		{
			continue;
		}

		SetGlobalTransTarget(iPlayer);
		vformat(szMessage, charsmax(szMessage), szFormat, 3);

		if (szTag[0])
		{
			client_print_color(iPlayer, print_team_default, "^1[^4%s^1] ^3%s", szTag, szMessage);
		}
		else
		{
			client_print_color(iPlayer, print_team_default, "^3%s", szMessage);
		}
	}
}

/**
 * Checks whether a player may use something that the owner of the server limits with a "<prefix>_access" cvar.
 * The flags are read on every call, so a player who gets or loses them is noticed at once.
 *
 * @param id            Player index
 * @param szFlags       Value of the cvar: flags from users.ini, any of them is enough. Empty or "0" for everyone
 *
 * @return              True if the player has access
 * @since 1.2.0
 */
stock bool:s32_has_access(const id, const szFlags[])
{
	// read_flags() would take "0" for a real flag
	if (!szFlags[0] || szFlags[0] == '0')
	{
		return true;
	}

	return (get_user_flags(id) & read_flags(szFlags)) != 0;
}

/**
 * Menus in the common look: a title, an optional line under it, up to nine items and "0. Exit" or "0. Back".
 *
 *     [KillFade] Fade after a kill
 *
 *     1. Color: blue
 *     2. Status: enabled
 *
 *     0. Exit
 *
 * The colors, brackets and numbers are added here, the texts are plain. One menu is built at a time, for one player:
 *
 *     s32_menu_start(id, "KillFade", "%l", "KFD_MENU_TITLE");
 *     s32_menu_item(fmt("%l", "KFD_MENU_COLOR"), fmt("%l", "KFD_COLOR_BLUE"));
 *     s32_menu_show("KillFade Main");
 *
 * The client shows about 500 bytes of a menu, the rest is cut off.
 */
enum S32MenuItem
{
	S32_ITEM_NORMAL,
	S32_ITEM_CHOSEN,    // the current choice in a list, yellow
	S32_ITEM_DISABLED   // grey, the key does not work
};

/** Key number that the handler gets for "0. Exit" and "0. Back". The first item is 0, the second one is 1. */
#define S32_KEY_ZERO 9

stock g_szS32Menu[512];
stock g_iS32MenuLength;
stock g_iS32MenuItems;
stock g_iS32MenuKeys;
stock g_iS32MenuPlayer;

/**
 * Registers a menu. Call it once in plugin_init() for every menu.
 *
 * @param szMenu        Name of the menu for s32_menu_show(), players do not see it. Has to be unique on the server
 * @param szHandler     Public function(id, iKey). Called only for the keys of the items that are not disabled and for
 *                      S32_KEY_ZERO. Return PLUGIN_HANDLED from it
 * @since 1.2.0
 */
stock s32_menu_register(const szMenu[], const szHandler[])
{
	// "Exit" and "Back"
	register_dictionary("common.txt");
	register_menucmd(register_menuid(szMenu), 1023, szHandler);
}

/**
 * Starts a new menu. After it "%l" in fmt() gives the language of this player.
 *
 * @param id            Player who will see the menu
 * @param szName        Name of the plugin, shown in brackets
 * @param szFormat      Format string of the title: what the menu is about
 * @param ...           Format parameters
 * @since 1.2.0
 */
stock s32_menu_start(const id, const szName[], const szFormat[], any:...)
{
	new szTitle[96];
	SetGlobalTransTarget(id);
	vformat(szTitle, charsmax(szTitle), szFormat, 4);

	g_iS32MenuPlayer = id;
	g_iS32MenuItems = 0;
	g_iS32MenuKeys = 1 << S32_KEY_ZERO;
	g_iS32MenuLength = formatex(g_szS32Menu, charsmax(g_szS32Menu), "\r[\y%s\r]\w %s^n", szName, szTitle);
}

/**
 * Adds a line under the title. Call it before the first item.
 *
 * @param szText        Text of the line
 * @param szValue       What is important in it, shown in brackets after the text. Empty for none
 * @since 1.2.0
 */
stock s32_menu_info(const szText[], const szValue[] = "")
{
	s32_menu_add(fmt("\w%s", szText));

	if (szValue[0])
	{
		s32_menu_add(fmt(" \r[\y%s\r]", szValue));
	}

	s32_menu_add("^n");
}

/**
 * Adds an item with the next number, up to nine.
 *
 * @param szText        Text of the item
 * @param szValue       Current value, shown after a colon: "Color: blue". Empty for none
 * @param szNote        Price or condition, shown in brackets: "Gold AK47 (8000$)". Empty for none
 * @param iState        S32_ITEM_NORMAL, S32_ITEM_CHOSEN or S32_ITEM_DISABLED
 * @since 1.2.0
 */
stock s32_menu_item(const szText[], const szValue[] = "", const szNote[] = "", const S32MenuItem:iState = S32_ITEM_NORMAL)
{
	if (g_iS32MenuItems == 9)
	{
		return;
	}

	if (!g_iS32MenuItems)
	{
		s32_menu_add("^n");
	}

	new bool:bDisabled = iState == S32_ITEM_DISABLED;

	if (!bDisabled)
	{
		g_iS32MenuKeys |= 1 << g_iS32MenuItems;
	}

	g_iS32MenuItems++;
	s32_menu_add(fmt("%s%d.%s %s", bDisabled ? "\d" : "\r", g_iS32MenuItems, bDisabled ? "" : iState == S32_ITEM_CHOSEN ? "\y" : "\w", szText));

	if (szValue[0])
	{
		s32_menu_add(fmt(bDisabled ? ": %s" : ": \y%s", szValue));
	}

	if (szNote[0])
	{
		s32_menu_add(fmt(bDisabled ? " (%s)" : " \r(\y%s\r)", szNote));
	}

	s32_menu_add("^n");
}

/**
 * Shows the menu that has been built. It stays open until the player presses a key.
 *
 * Do not call it in client_putinserver(): show_menu() of AMX Mod X can crash the server there, seen with a fake client.
 *
 * @param szMenu        Name from s32_menu_register()
 * @param bBack         True for "0. Back" in a menu that was opened from another one, false for "0. Exit"
 * @since 1.2.0
 */
stock s32_menu_show(const szMenu[], const bool:bBack = false)
{
	s32_menu_add(fmt("^n\r0.\w %l", bBack ? "BACK" : "EXIT"));
	show_menu(g_iS32MenuPlayer, g_iS32MenuKeys, g_szS32Menu, _, szMenu);
}

stock s32_menu_add(const szText[])
{
	g_iS32MenuLength += copy(g_szS32Menu[g_iS32MenuLength], charsmax(g_szS32Menu) - g_iS32MenuLength, szText);
}

// The config of the plugin sets its cvar after the shared settings are read, so the two tags are kept apart
stock s32_get_tag(szTag[], const iLen)
{
	copy(szTag, iLen, g_szS32SharedTag[0] ? g_szS32SharedTag : g_szS32Tag);
}

// Plugins built with different versions of this file share the settings file and the localinfo key.
// Never change the name of the file, of the settings or of the key.

#define S32_AD_TEXT "[Slot32] Plugins for Counter-Strike 1.6 servers: https://slot32-amxx.github.io"
#define S32_AD_LOCALINFO "_s32_ad_time"
// Not 0, or remove_task() in a plugin would stop the message
#define S32_AD_TASK 320001

// Tests make the minute shorter
#if !defined S32_AD_MINUTE
	#define S32_AD_MINUTE 60.0
#endif

stock bool:g_bS32SettingsRead;
stock bool:g_bS32Ad = true;
stock Float:g_flS32AdInterval = 5.0;

// Whichever timer fires first prints the message, the other plugins see that and wait
stock s32_start_ad()
{
	// The game time starts from zero on every map
	set_localinfo(S32_AD_LOCALINFO, "");
	s32_read_settings();

	if (g_bS32Ad)
	{
		set_task(g_flS32AdInterval, "s32_ad_task", S32_AD_TASK, .flags = "b");
	}
}

public s32_ad_task()
{
	new szTime[16];
	new Float:flNow = get_gametime();

	get_localinfo(S32_AD_LOCALINFO, szTime, charsmax(szTime));

	// Another plugin has just printed it. The timers may differ by a few frames
	if (szTime[0] && flNow - str_to_float(szTime) < g_flS32AdInterval * 0.9)
	{
		return;
	}

	float_to_str(flNow, szTime, charsmax(szTime));
	set_localinfo(S32_AD_LOCALINFO, szTime);

	for (new id = 1; id <= MaxClients; id++)
	{
		if (is_user_connected(id) && !is_user_bot(id))
		{
			client_print(id, print_console, "%s", S32_AD_TEXT);
		}
	}

#if defined S32_ON_AD
	S32_ON_AD();
#endif
}

// These settings are not cvars: a cvar gets into the generated config of the plugin that happens to be loaded first
stock s32_read_settings()
{
	if (g_bS32SettingsRead)
	{
		return;
	}

	g_bS32SettingsRead = true;

	new szPath[PLATFORM_MAX_PATH], szLine[128], szKey[32], szValue[32];
	get_localinfo("amxx_configsdir", szPath, charsmax(szPath));
	add(szPath, charsmax(szPath), "/slot32.ini");

	new Float:flMinutes = 5.0;

	if (!file_exists(szPath))
	{
		s32_create_settings(szPath);
	}

	new iFile = fopen(szPath, "rt");

	while (iFile && fgets(iFile, szLine, charsmax(szLine)))
	{
		trim(szLine);

		if (!szLine[0] || szLine[0] == ';')
		{
			continue;
		}

		strtok2(szLine, szKey, charsmax(szKey), szValue, charsmax(szValue), '=', TRIM_FULL);

		if (equal(szKey, "console_ad"))
		{
			g_bS32Ad = str_to_num(szValue) != 0;
		}
		else if (equal(szKey, "console_ad_interval"))
		{
			flMinutes = str_to_float(szValue);
		}
		else if (equal(szKey, "chat_tag"))
		{
			copy(g_szS32SharedTag, charsmax(g_szS32SharedTag), szValue);
		}
	}

	if (iFile)
	{
		fclose(iFile);
	}

	g_flS32AdInterval = floatmax(flMinutes, 1.0) * S32_AD_MINUTE;
}

// Keep the lines shorter than 120 bytes: version 1.0.0 would read the rest of a longer one as a setting
stock s32_create_settings(const szPath[])
{
	new iFile = fopen(szPath, "wt");

	if (!iFile)
	{
		return;
	}

	fputs(iFile, "; Settings shared by all Slot32 plugins. Changes take effect after a map change.^n^n");
	fputs(iFile, "; Message with a link to the project in the console of the players: 1 to show, 0 to turn off^n");
	fputs(iFile, "console_ad = 1^n^n");
	fputs(iFile, "; Minutes between the messages, at least 1^n");
	fputs(iFile, "console_ad_interval = 5^n^n");
	fputs(iFile, "; One tag in the chat for all Slot32 plugins, up to 31 bytes. The brackets are added by the plugins^n");
	fputs(iFile, "; Empty: every plugin has its own tag. If it is set, the tag cvars of the plugins are not used^n");
	fputs(iFile, "chat_tag =^n");
	fclose(iFile);
}
