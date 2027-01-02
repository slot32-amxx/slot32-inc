// Copyright (c) 2026 Roman Kelesidis (belomaxorka)
// Released under the MIT License
//
// Shared code of the Slot32 plugins. It is compiled into every plugin:
// nothing has to be installed on the server for it.
//
// Requires AMX Mod X 1.9 or newer.
//
// For plugins:
// - S32_VERSION, s32_init(), s32_print(), s32_has_access(), s32_register_dictionary();
// - s32_menu_register(), s32_menu_start(), s32_menu_column(), s32_menu_pages(), s32_menu_info(), s32_menu_item(),
//   s32_menu_gap(), s32_menu_show(), s32_menu_accent(), s32_menu_note(), s32_menu_box();
// - S32_ITEM_NORMAL, S32_ITEM_CHOSEN, S32_ITEM_DANGER, S32_ITEM_DISABLED;
// - S32_KEY_ZERO, S32_KEY_PREVIOUS, S32_KEY_NEXT, S32_PAGE_ITEMS.
//
// Everything else is internal and may change, s32_menu_text(), s32_menu_add() and s32_menu_turn() too.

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
#define S32_VERSION 10500

stock g_iS32TagCvar;
stock g_szS32SharedTag[32];

/**
 * Prepares everything the plugins of the line have in common. Call it once in plugin_init(), before AutoExecConfig():
 *
 * - creates the cvar with the tag that s32_print() puts before the messages. The owner of the server can replace
 *   the tags of all plugins with one, "chat_tag" in configs/slot32.ini. A plugin that prints nothing to the chat
 *   calls s32_init() without parameters and gets no such cvar;
 * - starts the console message with a link to the project, one for all plugins on the server.
 *
 * What is added to it later works in every plugin without changes in its source.
 *
 * @param szTagCvar     Name of the tag cvar, "<prefix>_tag". Empty for no cvar, since 1.4.0
 * @param szTag         Default tag, usually the name of the plugin, up to 31 bytes. A longer one is cut
 */
stock s32_init(const szTagCvar[] = "", const szTag[] = "")
{
	if (szTagCvar[0])
	{
		g_iS32TagCvar = create_cvar(szTagCvar, szTag, _, "Tag before the messages, without the brackets, empty for no tag");
	}

	s32_start_ad();
}

/**
 * Prints a chat message in the common style: [Tag] message.
 * The brackets have the default color, the tag is green, the message has the color of the reader's team.
 *
 * It changes the language of "%l" in fmt(): do not call it between s32_menu_start() and s32_menu_show().
 *
 * @param id            Player index, 0 for everyone. Each player reads the message in their own language.
 *                      Bots and HLTV get nothing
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
		if (!s32_is_reader(iPlayer))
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

// Bots and HLTV proxies get no messages
stock bool:s32_is_reader(const id)
{
	return is_user_connected(id) && !is_user_bot(id) && !is_user_hltv(id);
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
 * Registers the language file of a plugin and the own file of the server owner next to it: for "killfade.txt" this is
 * "killfade_custom.txt". Call it in plugin_init() instead of register_dictionary(). "common.txt" and other files of
 * AMX Mod X are registered as usual.
 *
 * The own file is optional, the plugins never create or change it, and an update does not replace it. It has the same
 * format. Its texts are used instead of the official ones, what it does not have comes from the official file. It may
 * have other languages and keys too. Lines that start with ";" are comments.
 *
 * A wrong line is skipped and named in the log, the official text stays. A text needs the same %s and %d in the same
 * order as the English one, a key that the official file does not have can have none.
 *
 * @param szFile        Name of the official file, "<plugin>.txt"
 * @since 1.5.0
 */
stock s32_register_dictionary(const szFile[])
{
	new szOwn[64], szPath[PLATFORM_MAX_PATH], szOwnPath[PLATFORM_MAX_PATH];
	copy(szOwn, charsmax(szOwn), szFile);
	replace_string(szOwn, charsmax(szOwn), ".txt", "_custom.txt");
	s32_lang_path(szFile, szPath, charsmax(szPath));
	s32_lang_path(szOwn, szOwnPath, charsmax(szOwnPath));

	// -1: the file has not changed since an earlier map. AMX Mod X 1.9 keeps all texts until the server is restarted, so
	// the official ones are added again: the owner may have removed a line from the own file since then
	new bool:bKept = register_dictionary(szFile) == -1;
	new bool:bOwn = bool:file_exists(szOwnPath);

	if (!bKept && !bOwn)
	{
		return;
	}

	new Trie:tPlaces = TrieCreate();
	s32_read_dictionary(szFile, szPath, tPlaces, false, bKept);

	if (bOwn)
	{
		s32_read_dictionary(szOwn, szOwnPath, tPlaces, true, true);
	}

	TrieDestroy(tPlaces);
}

/**
 * Menus in the common look. The colors, brackets, numbers and empty lines are added here, the texts are plain:
 *
 *     [KillFade] Fade after a kill
 *
 *     1. Color: blue
 *     2. Status: enabled
 *
 *     0. Exit
 *
 * One menu is built at a time, for one player:
 *
 *     s32_menu_start(id, "KillFade", "%l", "KFD_MENU_TITLE");
 *     s32_menu_item(fmt("%l", "KFD_MENU_COLOR"), fmt("%l", "KFD_COLOR_BLUE"));
 *     s32_menu_show("KillFade Main");
 *
 * Parts of a text are marked with s32_menu_accent(), s32_menu_note() and s32_menu_box(). They can stand in the middle
 * of a translated sentence: s32_menu_start(id, "VoteMap", "%l", "VM_CHANGE_TO", s32_menu_accent("de_inferno")).
 *
 * The client shows about 500 bytes of a menu, the rest is cut off.
 */
enum S32MenuItem
{
	S32_ITEM_NORMAL,
	S32_ITEM_CHOSEN,    // yellow: the current choice in a list, or a special item such as "Own reason"
	S32_ITEM_DANGER,    // red: an item to be careful with, such as "Without a reason"
	S32_ITEM_DISABLED   // grey, the key does not work
};

/** Key number that the handler gets for the item "0". The first item is 0, the second one is 1. */
#define S32_KEY_ZERO 9

/** Key numbers of "8. Back" and "9. More" in a menu with pages. */
#define S32_KEY_PREVIOUS 7
#define S32_KEY_NEXT 8

/** Items on one page of a menu with pages. */
#define S32_PAGE_ITEMS 7

// Marks in the texts, replaced with the colors when it is known where the text stands
#define S32_MARK_ACCENT "^x01"
#define S32_MARK_NOTE "^x02"
#define S32_MARK_BOX "^x03"
#define S32_MARK_ACCENT_END "^x04"
#define S32_MARK_NOTE_END "^x05"
#define S32_MARK_BOX_END "^x06"

stock g_szS32Menu[512];
stock g_iS32MenuLength;
stock g_iS32MenuItems;
stock g_iS32MenuKeys;
stock g_iS32MenuPlayer;
stock g_iS32MenuPage;
stock g_iS32MenuPages;

/**
 * Registers a menu. Call it once in plugin_init() for every menu.
 *
 * @param szMenu        Name of the menu for s32_menu_show(), players do not see it. Has to be unique in the plugin, and
 *                      no name may contain another one: AMX Mod X takes "VoteMap" and "VoteMap Confirm" for the same
 *                      menu and calls only the first handler. Other plugins may have the same names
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
 * Marks what is important in a text: red in the title and the lines under it, yellow in an item.
 *
 * @param szFormat      Format string
 * @param ...           Format parameters
 *
 * @return              Marked text. The text is cut after 61 bytes, the two marks are added to it
 * @since 1.2.0
 */
stock s32_menu_accent(const szFormat[], any:...)
{
	new szText[64];
	vformat(szText, charsmax(szText) - 2, szFormat, 2);
	format(szText, charsmax(szText), "%s%s%s", S32_MARK_ACCENT, szText, S32_MARK_ACCENT_END);
	return szText;
}

/**
 * Puts a price, a condition or a property into round brackets: "AK-47 (2500$)". Grey in a disabled item.
 *
 * @param szFormat      Format string
 * @param ...           Format parameters
 *
 * @return              Marked text. The text is cut after 61 bytes, the two marks are added to it
 * @since 1.2.0
 */
stock s32_menu_note(const szFormat[], any:...)
{
	new szText[64];
	vformat(szText, charsmax(szText) - 2, szFormat, 2);
	format(szText, charsmax(szText), "%s%s%s", S32_MARK_NOTE, szText, S32_MARK_NOTE_END);
	return szText;
}

/**
 * Puts a command, a counter or the time left into square brackets: "Reset score [/rs]", "Ends in [29] days".
 * Keeps its color in a disabled item: it tells when the item can be used again.
 *
 * @param szFormat      Format string
 * @param ...           Format parameters
 *
 * @return              Marked text. The text is cut after 61 bytes, the two marks are added to it
 * @since 1.2.0
 */
stock s32_menu_box(const szFormat[], any:...)
{
	new szText[64];
	vformat(szText, charsmax(szText) - 2, szFormat, 2);
	format(szText, charsmax(szText), "%s%s%s", S32_MARK_BOX, szText, S32_MARK_BOX_END);
	return szText;
}

/**
 * Starts a new menu. After it "%l" in fmt() gives the language of this player, until s32_print() or another
 * SetGlobalTransTarget() changes it: print after s32_menu_show().
 *
 * @param id            Player who will see the menu
 * @param szName        Name of the plugin, shown in brackets
 * @param szFormat      Format string of the title: what the menu controls, what to choose or a question
 * @param ...           Format parameters
 * @since 1.2.0
 */
stock s32_menu_start(const id, const szName[], const szFormat[], any:...)
{
	new szTitle[128];
	SetGlobalTransTarget(id);
	vformat(szTitle, charsmax(szTitle), szFormat, 4);

	g_iS32MenuPlayer = id;
	g_iS32MenuPage = 0;
	g_iS32MenuPages = 1;
	g_iS32MenuItems = 0;
	g_iS32MenuKeys = 0;
	g_iS32MenuLength = 0;
	s32_menu_add(fmt("\r[\y%s\r]\w ", szName));
	s32_menu_text(szTitle, "\w", "\r");
}

/**
 * Adds the name of the right column to the title. Call it right after s32_menu_start().
 *
 * @param szText        Name of the column, for example "Price"
 * @since 1.2.0
 */
stock s32_menu_column(const szText[])
{
	s32_menu_add(fmt("\y\R%s", szText));
}

/**
 * Makes one page of a long list: the number of the page stands at the right end of the title, "8. Back" and "9. More"
 * under the items. Call it right after s32_menu_start(), not together with s32_menu_column(), then add at most
 * S32_PAGE_ITEMS items. With one page nothing is added.
 *
 * The handler gets S32_KEY_PREVIOUS and S32_KEY_NEXT and shows the other page.
 *
 * @param iPage         Page to show, the first one is 0
 * @param iPages        Number of pages
 * @since 1.3.0
 */
stock s32_menu_pages(const iPage, const iPages)
{
	g_iS32MenuPage = iPage;
	g_iS32MenuPages = iPages;

	if (iPages > 1)
	{
		s32_menu_add(fmt("\R%d/%d", iPage + 1, iPages));
	}
}

/**
 * Adds a line under the title. Call it before the first item.
 *
 * @param szFormat      Format string
 * @param ...           Format parameters
 * @since 1.2.0
 */
stock s32_menu_info(const szFormat[], any:...)
{
	new szText[128];
	vformat(szText, charsmax(szText), szFormat, 2);
	s32_menu_add("^n\w");
	s32_menu_text(szText, "\w", "\r");
}

/**
 * Adds an item with the next number, up to nine.
 *
 * @param szText        Text of the item
 * @param szValue       Current value, shown after a colon: "Color: blue". Empty for none
 * @param iState        One of the S32_ITEM_ constants
 * @param szRight       Text of the right column, empty for none
 * @since 1.2.0
 */
stock s32_menu_item(const szText[], const szValue[] = "", const S32MenuItem:iState = S32_ITEM_NORMAL, const szRight[] = "")
{
	if (g_iS32MenuItems == (g_iS32MenuPages > 1 ? S32_PAGE_ITEMS : 9))
	{
		return;
	}

	new szColor[3] = "\w";

	switch (iState)
	{
		case S32_ITEM_CHOSEN: szColor = "\y";
		case S32_ITEM_DANGER: szColor = "\r";
		case S32_ITEM_DISABLED: szColor = "\d";
	}

	new bool:bDisabled = iState == S32_ITEM_DISABLED;

	if (!bDisabled)
	{
		g_iS32MenuKeys |= 1 << g_iS32MenuItems;
	}

	s32_menu_add(g_iS32MenuItems ? "^n" : "^n^n");
	g_iS32MenuItems++;
	s32_menu_add(fmt("%s%d.%s ", bDisabled ? "\d" : "\r", g_iS32MenuItems, szColor));
	s32_menu_text(szText, szColor, bDisabled ? "\d" : "\y");

	if (szValue[0])
	{
		s32_menu_add(bDisabled ? ": " : ": \y");
		s32_menu_text(szValue, bDisabled ? "\d" : "\y", bDisabled ? "\d" : "\y");
	}

	if (szRight[0])
	{
		s32_menu_add(fmt("%s\R%s", bDisabled ? "\d" : "\y", szRight));
	}
}

/**
 * Adds an empty line before the next item, to separate a group of items. The numbers go on.
 *
 * @since 1.2.0
 */
stock s32_menu_gap()
{
	if (g_iS32MenuItems)
	{
		s32_menu_add("^n");
	}
}

/**
 * Shows the menu that has been built. It stays open until the player presses a key.
 *
 * Call it once after every s32_menu_start(): it adds the last items to the text, a second call would add them again.
 *
 * Do not call it in client_putinserver(): show_menu() of AMX Mod X can crash the server there, seen with a fake client.
 *
 * @param szMenu        Name from s32_menu_register()
 * @param szZeroKey     Language key of the item "0": "EXIT", "BACK" in a menu that was opened from another one, or a key
 *                      of the plugin that says what refusing means, for example "Keep the map". Empty for no such item
 * @since 1.2.0
 */
stock s32_menu_show(const szMenu[], const szZeroKey[] = "EXIT")
{
	if (g_iS32MenuPages > 1)
	{
		s32_menu_add("^n");
		s32_menu_turn(S32_KEY_PREVIOUS, "BACK", g_iS32MenuPage > 0);
		s32_menu_turn(S32_KEY_NEXT, "MORE", g_iS32MenuPage < g_iS32MenuPages - 1);
	}

	if (szZeroKey[0])
	{
		g_iS32MenuKeys |= 1 << S32_KEY_ZERO;
		s32_menu_add(g_iS32MenuPages > 1 ? "^n" : "^n^n");
		s32_menu_add(fmt("\r0.\w %l", szZeroKey));
	}

	show_menu(g_iS32MenuPlayer, g_iS32MenuKeys, g_szS32Menu, _, szMenu);
}

// Internal: "8. Back" and "9. More"
stock s32_menu_turn(const iKey, const szKey[], const bool:bPossible)
{
	if (bPossible)
	{
		g_iS32MenuKeys |= 1 << iKey;
		s32_menu_add(fmt("^n\r%d.\w %l", iKey + 1, szKey));
	}
	else
	{
		s32_menu_add(fmt("^n\d%d. %l", iKey + 1, szKey));
	}
}

// Internal: replaces the marks. szColor is the color of the text around them
stock s32_menu_text(const szText[], const szColor[], const szAccent[])
{
	new szResult[256], szEnd[8];
	new bool:bDisabled = szColor[1] == 'd';
	copy(szResult, charsmax(szResult), szText);

	replace_string(szResult, charsmax(szResult), S32_MARK_ACCENT, szAccent);
	replace_string(szResult, charsmax(szResult), S32_MARK_ACCENT_END, szColor);
	replace_string(szResult, charsmax(szResult), S32_MARK_NOTE, bDisabled ? "(" : "\r(\y");
	// No fmt() in a condition: plugins built with 1.9 run out of the heap
	formatex(szEnd, charsmax(szEnd), bDisabled ? ")" : "\r)%s", szColor);
	replace_string(szResult, charsmax(szResult), S32_MARK_NOTE_END, szEnd);
	replace_string(szResult, charsmax(szResult), S32_MARK_BOX, "\r[\y");
	formatex(szEnd, charsmax(szEnd), "\r]%s", szColor);
	replace_string(szResult, charsmax(szResult), S32_MARK_BOX_END, szEnd);
	s32_menu_add(szResult);
}

// Internal
stock s32_menu_add(const szText[])
{
	g_iS32MenuLength += copy(g_szS32Menu[g_iS32MenuLength], charsmax(g_szS32Menu) - g_iS32MenuLength, szText);
}

// The config of the plugin sets its cvar after the shared settings are read, so the two tags are kept apart
stock s32_get_tag(szTag[], const iLen)
{
	szTag[0] = EOS;

	if (g_szS32SharedTag[0])
	{
		copy(szTag, iLen, g_szS32SharedTag);
	}
	else if (g_iS32TagCvar)
	{
		// Unlike bind_pcvar_string() and copy(), it does not cut a long tag in the middle of a letter
		get_pcvar_string(g_iS32TagCvar, szTag, iLen);
	}
}

// The longest line of the chat without the longest tag. A longer text works, but players may not see the end
#define S32_LANG_LONG 149

stock s32_lang_path(const szFile[], szPath[], const iLen)
{
	get_localinfo("amxx_datadir", szPath, iLen);
	add(szPath, iLen, "/lang/");
	add(szPath, iLen, szFile);
}

// The own file is not given to register_dictionary(): on AMX Mod X 1.9 it would skip an own file that has not changed
// after an update of the official one, and it checks nothing. "50%active" in a text stops the server, %a is a pointer.
// The official file is read for the %s and %d of its English texts, and added if bAdd is true
stock s32_read_dictionary(const szFile[], const szPath[], const Trie:tPlaces, const bool:bOwn, const bool:bAdd)
{
	static szLine[640], szText[512];
	new szKey[64], szLang[3], szPlaces[32], szExpected[32];
	new iFile = fopen(szPath, "rt");
	new bool:bSkipped;

	// A line longer than the buffer is cut, fgets() drops the rest
	for (new iLine = 1; iFile && fgets(iFile, szLine, charsmax(szLine)); iLine++)
	{
		if (iLine == 1)
		{
			replace_string(szLine, charsmax(szLine), "^xEF^xBB^xBF", "");
		}

		if (!s32_is_utf8(szLine))
		{
			if (bOwn)
			{
				log_amx("%s: line %d is not in UTF-8, it and the lines after it are not used. Save the file as UTF-8", szFile, iLine);
			}

			break;
		}

		new bool:bCut = strlen(szLine) == charsmax(szLine);
		trim(szLine);

		if (!szLine[0] || szLine[0] == ';' || equal(szLine, "//", 2))
		{
			continue;
		}

		if (szLine[0] == '[')
		{
			bSkipped = !isalpha(szLine[1]) || !isalpha(szLine[2]) || szLine[3] != ']';
			formatex(szLang, charsmax(szLang), "%c%c", char_to_lower(szLine[1]), char_to_lower(szLine[2]));

			if (bSkipped && bOwn)
			{
				log_amx("%s: line %d is not a language, its texts are not used. A language has two letters, for example [en]", szFile, iLine);
			}

			continue;
		}

		if (!szLang[0] && !bSkipped)
		{
			bSkipped = true;

			if (bOwn)
			{
				log_amx("%s: line %d has no language above it and is not used. Write one first, for example [en]", szFile, iLine);
			}
		}

		if (bSkipped)
		{
			continue;
		}

		if (strtok2(szLine, szKey, charsmax(szKey), szText, charsmax(szText), '=', TRIM_FULL) < 1)
		{
			if (bOwn)
			{
				log_amx("%s: line %d is not used, it has to be: KEY = text", szFile, iLine);
			}

			continue;
		}

		if (bCut || strlen(szText) == charsmax(szText))
		{
			if (bOwn)
			{
				log_amx("%s: line %d is not used, the text of %s is longer than %d bytes", szFile, iLine, szKey, charsmax(szText) - 1);
			}

			continue;
		}

		s32_get_places(szText, szPlaces, charsmax(szPlaces));

		if (!bOwn && equal(szLang, "en"))
		{
			TrieSetString(tPlaces, szKey, szPlaces);
		}

		if (bOwn)
		{
			szExpected[0] = EOS;
			new bool:bOfficial = TrieGetString(tPlaces, szKey, szExpected, charsmax(szExpected));

			if (!equal(szPlaces, szExpected))
			{
				if (!bOfficial)
				{
					log_amx("%s: line %d is not used, %s is not an official key and has to be without %s. Write a percent sign as %%%%", szFile, iLine, szKey, szPlaces);
				}
				else if (szExpected[0])
				{
					log_amx("%s: line %d is not used, %s needs %s in this order. Write a percent sign as %%%%", szFile, iLine, szKey, szExpected);
				}
				else
				{
					log_amx("%s: line %d is not used, %s has to be without %s. Write a percent sign as %%%%", szFile, iLine, szKey, szPlaces);
				}

				continue;
			}

			if (strlen(szText) > S32_LANG_LONG)
			{
				log_amx("%s: line %d is used, but the text of %s has %d bytes. Players may not see the end after %d", szFile, iLine, szKey, strlen(szText), S32_LANG_LONG);
			}
		}

		if (bAdd)
		{
			s32_convert_text(szText);
			AddTranslation(szLang, CreateLangKey(szKey), szText);
		}
	}

	if (iFile)
	{
		fclose(iFile);
	}
}

// "%s has %02d%%" gives "%s %d"
stock s32_get_places(const szText[], szPlaces[], const iLen)
{
	new iWritten;
	szPlaces[0] = EOS;

	for (new i = 0; szText[i]; i++)
	{
		if (szText[i] != '%')
		{
			continue;
		}

		do
		{
			i++;
		}
		while (szText[i] == '-' || szText[i] == '.' || isdigit(szText[i]));

		// AMX Mod X prints a single percent sign at the end as it is
		if (!szText[i])
		{
			return;
		}

		if (szText[i] == '%')
		{
			continue;
		}

		// No letter after it: a percent sign that is not doubled, AMX Mod X would not print it
		iWritten += formatex(szPlaces[iWritten], iLen - iWritten, isalpha(szText[i]) ? "%s%%%c" : "%s%%", iWritten ? " " : "", szText[i]);
	}
}

// What register_dictionary() does with a text: no quotes around it, ^n, ^t and the colors
stock s32_convert_text(szText[])
{
	new iLast = strlen(szText) - 1, iRead, iWritten;

	if (iLast > 0 && szText[0] == '"' && szText[iLast] == '"')
	{
		szText[iLast] = EOS;
		iRead = 1;
	}

	while (szText[iRead])
	{
		new iLetter = szText[iRead++];

		if (iLetter == '^^')
		{
			switch (szText[iRead])
			{
				case 'n': iLetter = '^n';
				case 't': iLetter = '^t';
				case '1' .. '4': iLetter = szText[iRead] - '0';
			}

			if (iLetter != '^^')
			{
				iRead++;
			}
		}

		szText[iWritten++] = iLetter;
	}

	szText[iWritten] = EOS;
}

stock bool:s32_is_utf8(const szText[])
{
	new iMore;

	for (new i = 0; szText[i]; i++)
	{
		new iByte = szText[i] & 0xFF;

		if (iMore)
		{
			if ((iByte & 0xC0) != 0x80)
			{
				return false;
			}

			iMore--;
		}
		else if (iByte >= 0xF0)
		{
			iMore = 3;
		}
		else if (iByte >= 0xE0)
		{
			iMore = 2;
		}
		else if (iByte >= 0xC0)
		{
			iMore = 1;
		}
		else if (iByte >= 0x80)
		{
			return false;
		}
	}

	// A long line may be cut in the middle of a letter
	return true;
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
		if (s32_is_reader(id))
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
	new bool:bFirstLine = true;

	// A line longer than the buffer is cut: fgets() drops the rest, up to 4 KB. Checked on 1.9 and 1.10
	while (iFile && fgets(iFile, szLine, charsmax(szLine)))
	{
		// Notepad may put this mark at the start of the file
		if (bFirstLine)
		{
			bFirstLine = false;
			replace_string(szLine, charsmax(szLine), "^xEF^xBB^xBF", "");
		}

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
stock TryBroken() { return undefined_name }
this does not compile
