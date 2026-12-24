// One of two plugins that share the console message. Every message is written to ad_test.txt
#define S32_AD_MINUTE 2.0
#define S32_ON_AD OnAd

#include <amxmodx>
#include <slot32>

#pragma semicolon 1

public plugin_init()
{
	register_plugin("Ad Test B", "1.0.0", "belomaxorka");
	// A plugin without a tag takes part in it too
	s32_init();
}

OnAd()
{
	write_file("ad_test.txt", fmt("b %.1f", get_gametime()));
}
