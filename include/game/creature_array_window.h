// The rings of an army with its creatures.
//
// Partial: the functions that the dialogs call, the size and the members that they reach in place.
#ifndef CREATURE_ARRAY_WINDOW_H
#define CREATURE_ARRAY_WINDOW_H

#include "handler.h"
#include "screen_point.h"
#include "window.h"

class t_adventure_frame;
class t_creature_array;

class t_creature_array_window : public t_window
{
public:
	// The names are ours.
	enum t_layout
	{
		k_layout_single,
		k_layout_upper,
		k_layout_lower
	};

	t_creature_array_window(t_screen_point const& point, t_creature_array* army, t_layout layout, int unknown_1,
	                        t_window* parent, t_adventure_frame* frame, bool unknown_2, bool unknown_3);

	t_creature_array* get_army()
	{
		return m_army;
	}
	int get_selected_slot() const // below 0 without a selection
	{
		return m_selected_slot;
	}
	void link_selection(t_creature_array_window* other);
	void select_creature(int slot);
	void set_allow_drags(bool allow_drags)
	{
		m_allow_drags = allow_drags;
	}
	void set_select_handler(t_handler_2<t_creature_array_window*, int> handler);

private:
	char              m_unknown_c4[8];
	bool              m_allow_drags;
	t_creature_array* m_army;
	char              m_unknown_d4[0x3c];
	int               m_selected_slot;
	char              m_unknown_114[0x1ac];
};

#endif
