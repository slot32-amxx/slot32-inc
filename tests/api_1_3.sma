// What version 1.3 has added. Never edit this file: if it does not compile without warnings
// or does not work with a newer slot32.inc, the new version breaks the plugins. New functions get a file of their own
#include <amxmodx>
#include <slot32>

#pragma semicolon 1

public plugin_init()
{
	register_plugin("Slot32 API 1.3", "1.0.0", "belomaxorka");
	s32_menu_register("API 1.3", "OnMenu");
}

public client_putinserver(id)
{
	// Later than the menu of api_1_2.sma
	set_task(0.7, "ShowMenu", id);
}

public ShowMenu(const id)
{
	s32_menu_start(id, "API 1.3", "Title");
	s32_menu_pages(1, 3);

	for (new i = 0; i < S32_PAGE_ITEMS; i++)
	{
		s32_menu_item("Text");
	}

	s32_menu_show("API 1.3");
}

public OnMenu(const id, const iKey)
{
	return iKey == S32_KEY_PREVIOUS || iKey == S32_KEY_NEXT ? PLUGIN_HANDLED : PLUGIN_CONTINUE;
}
