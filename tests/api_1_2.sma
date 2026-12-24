// Everything a plugin could use in version 1.2. Never edit this file: if it does not compile without warnings
// or does not work with a newer slot32.inc, the new version breaks the plugins. New functions get a file of their own
#include <amxmodx>
#include <slot32>

#pragma semicolon 1

new g_szAccess[32];

public plugin_init()
{
	register_plugin("Slot32 API 1.2", "1.0.0", "belomaxorka");
	s32_init("api12_tag", "API 1.2");
	bind_pcvar_string(create_cvar("api12_access", "t"), g_szAccess, charsmax(g_szAccess));
	AutoExecConfig(true, "api_1_2");

	s32_menu_register("API 1.2", "OnMenu");
}

public client_putinserver(id)
{
	new bool:bAccess = s32_has_access(id, g_szAccess);

	if (bAccess || s32_has_access(id, ""))
	{
		s32_print(id, "%d", bAccess);
	}

	set_task(0.5, "ShowMenu", id);
}

public ShowMenu(const id)
{
	s32_menu_start(id, "API 1.2", "%l %d %s", "YES", 1, s32_menu_accent("%d", 2));
	s32_menu_column("Price");
	s32_menu_info("Info");
	s32_menu_info("%s %l", s32_menu_box("%d", 1), "YES");
	s32_menu_item("Text");
	s32_menu_item(fmt("%l", "YES"), fmt("%d%%", 30));
	s32_menu_item(fmt("Text %s", s32_menu_note("%d$", 100)), "value", S32_ITEM_NORMAL, "right");
	s32_menu_gap();
	s32_menu_item("Text", .iState = S32_ITEM_CHOSEN);
	s32_menu_item("Text", .iState = S32_ITEM_DANGER);
	s32_menu_item("Text", .iState = S32_ITEM_DISABLED, .szRight = "right");
	s32_menu_show("API 1.2");
	s32_menu_show("API 1.2", "BACK");
	s32_menu_show("API 1.2", "");
}

public OnMenu(const id, const iKey)
{
	return iKey == S32_KEY_ZERO ? PLUGIN_HANDLED : PLUGIN_CONTINUE;
}
