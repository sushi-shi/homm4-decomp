// The rings of an army without the means to change it. The user selects a creature by a click.
#ifndef CREATURE_INFO_WINDOW_H
#define CREATURE_INFO_WINDOW_H

#include "bitmap_group.h"
#include "bitmap_layer_cache_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "creature_array.h"
#include "handler.h"
#include "screen_point.h"
#include "skill_type.h"
#include "text_window.h"
#include "window.h"

class t_creature_info_window : public t_window
{
public:
	// The index of a table with the columns and rows of the rings.
	//
	// Evidence: the names of the values are ours.
	enum t_layout
	{
		k_layout_single, // one row, the ends closed on their side
		k_layout_top,    // the upper row of two armies
		k_layout_bottom, // the lower row of two armies
		k_layout_double  // two rows for one army
	};

	t_creature_info_window(t_screen_point const& point, t_creature_array const* army, t_skill_mastery scouting_level,
	                       t_layout layout, t_window* parent);

	t_creature_array const* get_army()
	{
		return m_army;
	}
	int                     get_frame_height() const;
	t_creature_stack const* get_selected_army(); // the selected stack, or NULL
	void                    select_creature(int slot); // -1: none
	void                    select_first();
	void                    set_army(t_creature_array const* army);
	void                    set_highlight(int slot, bool highlight);
	void                    set_scouting_level(t_skill_mastery level);
	void                    set_select_handler(t_handler_2<t_creature_info_window*, int> handler)
	{
		m_select_handler = handler;
	}
	void update();

private:
	struct t_creature_portrait_window
	{
		t_counted_ptr<t_bitmap_layer_cache_window> m_portrait;
		t_counted_ptr<t_window>                    m_ring;
		t_counted_ptr<t_window>                    m_highlighted_ring;
		t_counted_ptr<t_text_window>               m_inset_text; // always empty
		t_counted_ptr<t_text_window>               m_number_text;
	}; // SIZE(t_creature_portrait_window, 0x14)

	t_creature_array const*                   m_army;
	t_counted_ptr<t_window>                   m_frame; // Dead in retail (never used): only get_frame_height() reads it
	t_cached_ptr<t_bitmap_group>              m_unknown_cc; // Dead in retail (never used): the constructor shows it, nothing names it
	t_cached_ptr<t_bitmap_group>              m_unknown_d4; // Dead in retail (never used): the same
	t_cached_ptr<t_bitmap_group>              m_ring_bitmaps;
	t_handler_2<t_creature_info_window*, int> m_select_handler;
	int                                       m_selected_slot;
	t_skill_mastery                           m_scouting_level;
	t_creature_portrait_window                m_portraits[t_creature_array::k_size];
}; // SIZE(t_creature_info_window, 0x17c)

#endif
