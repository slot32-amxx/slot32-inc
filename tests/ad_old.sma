// A plugin built with slot32.inc 1.0.0, next to the ones with the new version. Every message is written to ad_test.txt
#define S32_AD_MINUTE 2.0
#define S32_ON_AD OnAd

#include <amxmodx>
#include "../../../../.deps/slot32_1_0/addons/amxmodx/scripting/include/slot32.inc"

#pragma semicolon 1

#if S32_VERSION != 10000
	#error This test needs slot32.inc 1.0.0
#endif

public plugin_init()
{
	register_plugin("Ad Test Old", "1.0.0", "belomaxorka");
	s32_init("ado_tag", "Ad Test");
}

OnAd()
{
	write_file("ad_test.txt", fmt("o %.1f", get_gametime()));
}
