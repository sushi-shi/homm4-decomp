#include "precompiled.h"

#include "standard_fonts.h"

#include <algorithm>
#include <string>

#include "elements_of.h"
#include "font.h"
#include "pointer_cache.h"

DATA_AT(0x00aceda8)
static std::string const k_font_name = "prose_antique";

namespace
{
	DATA_AT(0x00aceda0)
	t_pointer_cache<t_font> g_font_9("small fonts5");
	DATA_AT(0x00aced98)
	t_pointer_cache<t_font> g_font_11("small fonts6");
	DATA_AT(0x00aced90)
	t_pointer_cache<t_font> g_font_12(k_font_name + ".12");
	DATA_AT(0x00aced88)
	t_pointer_cache<t_font> g_font_14(k_font_name + ".14");
	DATA_AT(0x00aced80)
	t_pointer_cache<t_font> g_font_16(k_font_name + ".16");
	DATA_AT(0x00aced78)
	t_pointer_cache<t_font> g_font_18(k_font_name + ".18");
	DATA_AT(0x00aced70)
	t_pointer_cache<t_font> g_font_20(k_font_name + ".20");
	DATA_AT(0x00aced68)
	t_pointer_cache<t_font> g_font_22(k_font_name + ".22");
	DATA_AT(0x00aced60)
	t_pointer_cache<t_font> g_font_24(k_font_name + ".24");
	DATA_AT(0x00aced58)
	t_pointer_cache<t_font> g_font_26(k_font_name + ".26");
	DATA_AT(0x00aced50)
	t_pointer_cache<t_font> g_font_28(k_font_name + ".28");
	DATA_AT(0x00aced48)
	t_pointer_cache<t_font> g_font_30(k_font_name + ".30");
	DATA_AT(0x00aced40)
	t_pointer_cache<t_font> g_font_32(k_font_name + ".32");
	DATA_AT(0x00aced38)
	t_pointer_cache<t_font> g_font_34(k_font_name + ".34");
	DATA_AT(0x00aced30)
	t_pointer_cache<t_font> g_font_36(k_font_name + ".36");

	struct t_sized_font
	{
		int                      height;
		t_pointer_cache<t_font>* cache;
	};

	// The heights of the lines, which are not always those in the names.
	DATA_AT(0x00a84798)
	t_sized_font g_fonts[] = {
		{ 9, &g_font_9 },
		{ 11, &g_font_11 },
		{ 12, &g_font_12 },
		{ 14, &g_font_14 },
		{ 16, &g_font_16 },
		{ 18, &g_font_18 },
		{ 20, &g_font_20 },
		{ 23, &g_font_22 },
		{ 25, &g_font_24 },
		{ 27, &g_font_26 },
		{ 29, &g_font_28 },
		{ 30, &g_font_30 },
		{ 33, &g_font_32 },
		{ 34, &g_font_34 },
		{ 36, &g_font_36 },
	};
	int const    k_font_count = ELEMENTS_OF(g_fonts);

	struct t_search_font
	{
		bool operator()(t_sized_font const& font, int height) const
		{
			return font.height < height;
		}
	};
}

VA(0x00875bc0, 0x62)
t_cached_ptr<t_font> get_font(int height)
{
	// The search leaves out the last font, so that it always finds one.
	t_sized_font* begin = g_fonts;
	t_sized_font* end = g_fonts + k_font_count - 1;
	t_sized_font* font = std::lower_bound(begin, end, height, t_search_font());

	if (font != begin && font->height > height)
		font--;
	return font->cache->get();
}
