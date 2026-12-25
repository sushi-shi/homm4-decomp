// The row that shows how much of each material a player owns.
//
// Evidence: only the declaration, from the four functions of the unit (0x0078fda0) and the
// constructor of the window that buys buildings (0x005a5d60).
#ifndef MATERIAL_DISPLAY_H
#define MATERIAL_DISPLAY_H

#include <bitset>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "material.h"
#include "screen_point.h"
#include "text_window.h"
#include "window.h"

class t_player;

class t_material_display
{
public:
	t_material_display()
		: m_player(0)
	{
		m_is_visible = true;
		m_visible_materials.set();
	}

	// The layers have the names of the materials, those of the places for the
	// numbers end in "_number".
	void init(t_cached_ptr<t_bitmap_group> bitmaps, t_player* player, t_screen_point origin, t_window* parent);
	void set_material_visible(t_material material, bool visible);
	void set_player(t_player* player) // shown at the next update
	{
		m_player = player;
	}
	void set_visible(bool visible);
	void update();

protected:
	t_counted_ptr<t_text_window>  m_numbers[k_material_count];
	t_player*                     m_player;
	std::bitset<k_material_count> m_visible_materials;
	t_counted_ptr<t_window>       m_icons[k_material_count];
	bool                          m_is_visible;
}; // SIZE(t_material_display, 0x44)

#endif
