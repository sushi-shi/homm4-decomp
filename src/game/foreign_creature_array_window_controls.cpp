#include "precompiled.h"
#include "foreign_creature_array_window_controls.h"
#include "adventure_map.h"
#include "adventure_frame.h"
// Chosen for the match, not proven: these two lines stand the other way round than the alphabet.
#include "creature_array_window.h"
#include "adventure_map_window.h"
#include "creature_stack.h"
#include "drag_creature.h"
#include "function_handler.h"
#include "handler.h"
#include "minimum_maximum.h"

#include <algorithm>

namespace
{
	// Nothing can be taken from an ally. The player can give creatures, but no hero, and only to an
	// empty place or to creatures of the same kind.
	VA(0x0071cb70, 0xd6)
	void validate_allied_drag_drop(t_creature_array_window::t_drag_drop_validate_data const& data, bool& valid,
	                               int player_number)
	{
		t_drag_creature* creature = dynamic_cast<t_drag_creature*>(data.object);

		if (creature != 0)
		{
			if (creature->get_source_window()->get_army()->get_owner_number() != player_number)
			{
				valid = false;
				return;
			}
			if (creature->get_source_window() == data.window)
			{
				valid = true;
				return;
			}
			if (creature->get_data()->get_hero() != 0)
			{
				valid = false;
				return;
			}

			t_creature_stack const& stack = (*data.window->get_army())[data.slot];

			if (stack.get_number() > 0 && stack.get_creature_type() != creature->get_data()->get_creature_type())
			{
				valid = false;
				return;
			}
			valid = true;
			return;
		}
		valid = true;
	}

	// None of the ally's creatures may leave.
	VA(0x0071cc50, 0xa3)
	void allied_split_handler(t_creature_array_window::t_split_min_max_data& data, int player_number)
	{
		if (data.source->get_owner_number() != player_number)
			*data.source_minimum = maximum(1, (*data.source)[data.source_slot].get_number());
		if (data.dest->get_owner_number() != player_number)
			*data.dest_minimum = maximum(1, (*data.dest)[data.dest_slot].get_number());
	}
}

VA(0x0071cd00, 0xde)
void setup_foreign_creature_array_window_controls(t_adventure_map& map, t_creature_array_window* window)
{
	if (map.get_map_window() != 0 && map.get_map_window()->get_frame() != 0 &&
	    !map.get_map_window()->get_frame()->can_act())
	{
		window->set_allow_drags(false);
		return;
	}

	int player_number = map.get_local_player_number();

	window->set_drag_validate_handler(add_3rd_argument(function_3_handler(validate_allied_drag_drop), player_number));
	window->set_split_min_max_handler(add_2nd_argument(function_2_handler(allied_split_handler), player_number));
	if (player_number == window->get_army()->get_owner_number())
		window->set_allow_drags(true);
	else
		window->set_allow_drags(false);
}

VA(0x0071cde0, 0x36)
void clear_foreign_creature_array_window_controls(t_creature_array_window* window)
{
	window->set_allow_drags(true);
	window->set_drag_validate_handler(t_handler_2<t_creature_array_window::t_drag_drop_validate_data const&, bool&>());
	window->set_split_min_max_handler(t_handler_1<t_creature_array_window::t_split_min_max_data&>());
}
