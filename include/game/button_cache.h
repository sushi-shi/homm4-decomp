// The images of buttons, read from the resource files.
#ifndef BUTTON_CACHE_H
#define BUTTON_CACHE_H

#include "abstract_resource_cache.h"
#include "bitmap_group.h"
#include "button_bitmaps.h"

class t_button_cache : public t_conversion_cache<t_bitmap_group_24, t_button_bitmaps>
{
public:
	t_button_cache(char const* name)
		: t_conversion_cache<t_bitmap_group_24, t_button_bitmaps>(name)
	{
	}
};

extern t_button_cache       g_cancel_button;
extern t_button_cache       g_checkbox;
extern t_button_cache       g_divide_button;
extern t_button_cache       g_divide_single_button;
extern t_button_cache       g_large_button;
extern t_button_cache const k_buy_button;
extern t_button_cache const k_close_button;
extern t_button_cache const k_learn_button;
extern t_button_cache const k_move_garrison_down_button;
extern t_button_cache const k_move_up_button;
extern t_button_cache       g_max_button;
extern t_button_cache       g_ok_button;
extern t_button_cache       g_surface_button;
extern t_button_cache       g_underground_button;

#endif
