// The rings of an army without the means to change it. The user selects a creature by a click.
//
// Evidence: only the declaration, from the constructor (0x0064e450), the destructor and the small functions of the unit.
#ifndef CREATURE_INFO_WINDOW_H
#define CREATURE_INFO_WINDOW_H

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "handler.h"
#include "screen_point.h"
#include "skill.h"
#include "text_window.h"
#include "window.h"

class t_creature_info_window : public t_window
{
public:
	enum t_layout // the index of a table with the number of columns and rows; the names of the values are ours
	{
		k_layout_single
	};

	t_creature_info_window(t_screen_point const& point, t_creature_array const* army, t_skill_mastery scouting_level,
	                       t_layout layout, t_window* parent);

	t_creature_stack const* get_selected_army();
	void                    select_creature(int slot); // -1: none
	void                    select_first();
	void                    set_army(t_creature_array const* army);
	void                    set_highlight(int slot, bool highlight);
	void                    set_scouting_level(t_skill_mastery level);
	void                    set_select_handler(t_handler_2<t_creature_info_window*, int> handler);
	void                    update();

private:
	struct t_creature_portrait_window
	{
		t_counted_ptr<t_window> m_unknown_0;
		t_counted_ptr<t_window> m_ring;
		t_counted_ptr<t_window> m_highlighted_ring;
		t_counted_ptr<t_window> m_unknown_c;
		t_counted_ptr<t_window> m_unknown_10;
	};

	t_creature_array const*                   m_army;
	t_counted_ptr<t_window>                   m_unknown_c8;
	t_cached_ptr<t_bitmap_group>              m_unknown_cc;
	t_cached_ptr<t_bitmap_group>              m_unknown_d4;
	t_cached_ptr<t_bitmap_group>              m_ring_bitmaps;
	t_handler_2<t_creature_info_window*, int> m_select_handler;
	int                                       m_selected_slot;
	t_skill_mastery                           m_scouting_level;
	t_creature_portrait_window                m_portraits[7];
};

#endif
