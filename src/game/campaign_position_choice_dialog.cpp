#include "precompiled.h"

#include "campaign_position_choice.h"

#include <list>

#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "create_creature_button.h"
#include "creature_select_window.h"
#include "default_heroes.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "hero_portrait.h"
#include "map_header.h"
#include "player_setup.h"
#include "text_window.h"
#include "toggle_button.h"

#include "va.h"

// Our names: main_menu_player.misc of main_menu and Player.new_game of new_map_options_dialog.
extern t_external_string const k_text_human;
extern t_external_string const k_text_player;

int const k_portrait_size = 52;

namespace
{
struct t_position_selection_data
{
	std::list<t_player_color>      selected; // the last click stands first
	t_counted_ptr<t_toggle_button> buttons[k_player_color_count];
	unsigned char                  maximum_count;
};

VA(0x005adba0, 0xed)
void position_click(t_button* button, t_position_selection_data& data, t_player_color color)
{
	std::list<t_player_color>::iterator position;
	std::list<t_player_color>::iterator next;

	if (button->is_pressed())
	{
		for (position = data.selected.begin(); position != data.selected.end(); position = next)
		{
			next = position;
			++next;
			if (*position == color)
				data.selected.erase(position);
		}
		data.selected.push_front(color);
		while (data.selected.size() > data.maximum_count)
			data.buttons[data.selected.back()]->set_pressed(false);
		return;
	}
	if (data.selected.size() == 1)
	{
		button->set_pressed(true);
		return;
	}
	for (position = data.selected.begin(); position != data.selected.end(); position = next)
	{
		next = position;
		++next;
		if (*position == color)
			data.selected.erase(position);
	}
}
}

// Evidence: 95.75%. One inline decision differs: the original calls string::_Tidy for the text of format_string. Its budget
// is at least 2 of 154 tuples smaller there: the function itself has 11 to 57 tuples less than ours. The first test of
// is_enabled loads the byte, ours compares it in memory, and the scratch registers of the first half follow from that.
VA(0x005adc90, 0x960)
bool do_campaign_position_choice_dialog(t_campaign_position_choice const& choice, t_map_header const& header,
                                        std::vector<t_player_setup>& setups)
{
	create_default_player_setup_vector(header).swap(setups);
	if (choice.is_enabled)
	{

		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(0);

		dialog->set_text(choice.text, k_justify_center);
		dialog->add_cancel_button();
		dialog->add_ok_button();

		t_cached_ptr<t_bitmap_group> bitmaps = k_creature_select_bitmaps.get();
		t_position_selection_data    data;

		data.maximum_count = choice.maximum_count;

		int count = 0;

		for (t_player_color color = k_player_red; color < k_player_color_count; enum_incr(color))
		{
			if (choice.positions[color].is_enabled && header.is_present[color])
			{
				t_toggle_button* button = new t_toggle_button(t_screen_point(0, 0), dialog, data.maximum_count < 2);
				int              portrait = choice.positions[color].portrait;

				create_creature_button(button, bitmaps.get(), get_hero_portrait(portrait, k_portrait_size), "", false, 0);

				std::string name;
				std::string biography;

				if (choice.positions[color].has_custom_text)
				{
					name = choice.positions[color].name;
					biography = choice.positions[color].biography;
				}
				else
				{
					int biography_id = get_default_biography_id_from_portrait_id(portrait);

					if (biography_id >= 0)
						name = biography = get_default_name(biography_id);
				}
				button->set_right_click_text(biography);
				button->set_help_balloon_text(name);
				if (count == 0)
				{
					button->set_pressed(true);
					data.selected.push_back(color);
				}

				t_handler_3<t_button*, t_position_selection_data&, t_player_color> color_handler = function_3_handler(position_click);
				t_handler_2<t_button*, t_position_selection_data&>                 data_handler
					= add_3rd_argument<t_button*, t_position_selection_data&, t_player_color>(color_handler, color);
				t_handler_1<t_button*> click_handler
					= add_2nd_argument<t_button*, t_position_selection_data&>(data_handler, data);

				button->set_click_handler(click_handler);
				dialog->add_display_window(button, "");
				data.buttons[color] = button;
				count++;
			}
			else
				data.buttons[color] = 0;
		}

		std::vector<t_player_setup>::iterator setup;

		if (count < 2)
		{
			if (count == 1)
			{
				for (setup = setups.begin(); setup != setups.end(); ++setup)
					setup->is_human = data.buttons[setup->color] != 0;
			}
			return true;
		}
		dialog->open(false);
		if (!dialog->run_modal(false))
			return false;
		if (data.selected.empty())
			return false;

		int number = 1;

		for (setup = setups.begin(); setup != setups.end(); ++setup)
		{
			setup->is_human = false;
			for (std::list<t_player_color>::const_iterator selected = data.selected.begin(); selected != data.selected.end();
			     ++selected)
			{
				if (setup->color == *selected)
				{
					setup->is_human = true;
					if (data.selected.size() > 1)
					{
						setup->name = k_text_player.get() + format_string(" %i", number);
						number++;
					}
					else
						setup->name = k_text_human;
					break;
				}
			}
		}
	}
	return true;
}
