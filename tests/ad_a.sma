// One of two plugins that share the console message. Every message is written to ad_test.txt
#define S32_AD_MINUTE 2.0
#define S32_ON_AD OnAd

#include <amxmodx>
#include <slot32>

#pragma semicolon 1

public plugin_init()
{
	register_plugin("Ad Test A", "1.0.0", "belomaxorka");
	s32_init("ada_tag", "Ad Test");
	// hltv_test.sma has a menu with the same name
	s32_menu_register("Slot32 Keys", "OnKeys");
}

public OnKeys(const id, const iKey)
{
	write_file("test_results.txt", "FAIL key: the handler of another plugin with the same name of the menu was called");
	return PLUGIN_HANDLED;
}

OnAd()
{
	write_file("ad_test.txt", fmt("a %.1f", get_gametime()));
}
