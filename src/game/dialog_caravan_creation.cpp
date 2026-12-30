#include "precompiled.h"
#include "dialog_caravan_creation.h"
#include "adv_dwelling.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "army.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "button.h"
#include "button_cache.h"
#include "caravan.h"
#include "creature.h"
#include "creature_array_window.h"
#include "creature_icon_window.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "footprint.h"
#include "format_string.h"
#include "handler.h"
#include "hero_keyword_replacer.h"
#include "interface_help.h"
#include "micro_map_window.h"
#include "minimum_maximum.h"
#include "player.h"
#include "replace_keywords.h"
#include "resurrect_heroes.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"
#include "town_list.h"
#include "town_list_bitmaps.h"
#include "town_window.h"

#include <algorithm>
#include <assert.h>

namespace
{
DATA_AT(0x00ab8978)
t_external_string const k_caravan_no_other_locations("caravan.no_other_locations");
DATA_AT(0x00ab8960)
t_external_string const k_caravan_no_other_locations_allied("caravan.no_other_locations_allied");
DATA_AT(0x00ab8948)
t_external_string const k_caravan_no_owned_troops("caravan.no_owned_troops");
DATA_AT(0x00ab8930)
t_external_string const k_caravan_title("caravan.title");
DATA_AT(0x00ab8918)
t_external_string const k_caravan_source_title("caravan.source_title"); // Dead in retail (never read)
DATA_AT(0x00ab8900)
t_external_string const k_caravan_destination_title("caravan.destination_title"); // Dead in retail (never read)
DATA_AT(0x00ab88e8)
t_external_string const k_caravan_location_title("caravan.location_title");
DATA_AT(0x00ab88d0)
t_external_string const k_caravan_from_town_text("caravan.from_town_text");
DATA_AT(0x00ab88b8)
t_external_string const k_caravan_to_town_text("caravan.to_town_text");
DATA_AT(0x00ab88a0)
t_external_string const k_caravan_unreachable_location_title("caravan.unreachable_location_title");
DATA_AT(0x00ab8888)
t_external_string const k_caravan_garrison_title("caravan.garrison_title");
DATA_AT(0x00ab8870)
t_external_string const k_caravan_new_caravan_title("caravan.new_caravan_title");
DATA_AT(0x00ab8858)
t_external_string const k_caravan_buy_none_1_day("caravan.buy_none_1_day");
DATA_AT(0x00ab8840)
t_external_string const k_caravan_buy_none_multiple_days("caravan.buy_none_multiple_days");
DATA_AT(0x00ab8828)
t_external_string const k_caravan_buy_none_permenantly_blocked("caravan.buy_none_permenantly_blocked");
DATA_AT(0x00ab8810)
t_external_string const k_caravan_buy_none_blocked_by_enemy("caravan.buy_none_blocked_by_enemy");
DATA_AT(0x00ab87f8)
t_external_string const k_caravan_buy_one_1_day("caravan.buy_one_1_day");
DATA_AT(0x00ab87e0)
t_external_string const k_caravan_buy_one_multiple_days("caravan.buy_one_multiple_days");
DATA_AT(0x00ab87c8)
t_external_string const k_caravan_buy_one_permenantly_blocked("caravan.buy_one_permenantly_blocked");
DATA_AT(0x00ab87b0)
t_external_string const k_caravan_buy_one_blocked_by_enemy("caravan.buy_one_blocked_by_enemy");
DATA_AT(0x00ab8798)
t_external_string const k_caravan_buy_multiple_1_day("caravan.buy_multiple_1_day");
DATA_AT(0x00ab8780)
t_external_string const k_caravan_buy_multiple_multiple_days("caravan.buy_multiple_multiple_days");
DATA_AT(0x00ab8768)
t_external_string const k_caravan_buy_multiple_permenantly_blocked("caravan.buy_multiple_permenantly_blocked");
DATA_AT(0x00ab8750)
t_external_string const k_caravan_buy_multiple_blocked_by_enemy("caravan.buy_multiple_blocked_by_enemy");
DATA_AT(0x00ab8738)
t_external_string const k_caravan_reachable_1_day_text("caravan.reachable_1_day_text");
DATA_AT(0x00ab8720)
t_external_string const k_text_reachable_multiple_days("caravan.reachable_multiple_days_text");
DATA_AT(0x00ab8708)
t_external_string const k_caravan_permenantly_blocked_text("caravan.permenantly_blocked_text");
DATA_AT(0x00ab86f0)
t_external_string const k_caravan_blocked_by_enemy_text("caravan.blocked_by_enemy_text");
DATA_AT(0x00ab86d8)
t_external_string const k_caravan_change_without_sending_text("caravan.change_without_sending_text");
DATA_AT(0x00ab86c0)
t_external_string const k_text_cancel_without_sending("caravan.cancel_without_sending_text");
DATA_AT(0x00ab86a8)
t_external_string const k_caravan_merge_failure("caravan.merge_failure");
DATA_AT(0x00ab8690)
t_external_string const k_dwelling_caravan_sent_1_day("caravan.dwelling_caravan_sent_1_day");
DATA_AT(0x00ab8678)
t_external_string const k_dwelling_caravan_sent_multiple_days("caravan.dwelling_caravan_sent_multiple_days");
DATA_AT(0x00ab8670)
t_bitmap_group_cache k_bitmaps("dialog.caravan_create");
}

VA(0x00687810, 0x8)
t_dialog_caravan_creation::t_location_ptr::operator t_adventure_object*()
{
	if (is_town)
		return town;
	return dwelling;
}

t_owned_adv_object* t_dialog_caravan_creation::t_location_ptr::operator->()
{
	if (is_town)
		return town;
	return dwelling;
}

VA(0x00687820, 0x25d)
t_dialog_caravan_creation::t_dialog_caravan_creation(t_adventure_map* map, t_town_window* town_window,
                                                     t_adventure_frame* frame, t_town* town)
	: t_window(k_invisible, town_window), t_adventure_frame_listener(frame), m_image(t_adv_object_list_image::k_mode_large),
	  m_map(map), m_town_window(town_window), m_town(town), m_town_path_finder(*map)
{
}

namespace
{
	// Towns before dwellings, those of one kind next to each other.
	VA(0x00688170, 0xac)
	bool is_location_before(t_dialog_caravan_creation::t_location_ptr const& left,
	                        t_dialog_caravan_creation::t_location_ptr const& right)
	{
		if (left.is_town != right.is_town)
			return left.is_town;
		if (left.is_town)
			return left.town->get_type() < right.town->get_type();

		t_creature_type          left_type = static_cast<t_creature_type>(left.dwelling->get_major_subtype());
		t_creature_type          right_type = static_cast<t_creature_type>(right.dwelling->get_major_subtype());
		t_creature_traits const& left_traits = get_traits(left_type);
		t_creature_traits const& right_traits = get_traits(right_type);

		if (left_traits.alignment < right_traits.alignment)
			return true;
		if (left_traits.alignment > right_traits.alignment)
			return false;
		if (left_traits.level < right_traits.level)
			return true;
		if (left_traits.level > right_traits.level)
			return false;
		if (left_traits.experience < right_traits.experience)
			return true;
		if (left_traits.experience > right_traits.experience)
			return false;
		return left_type < right_type;
	}
}

// Chosen for the match, not proven: which texts are centered by set_center_horizontal. With two of
// the first six, both builds of Complete expand the same calls as the game; not with one or three.
// Complete, the Chinese edition and 2.2 all refuse none, four, six, all eight and the last two
// alone. Braces round the single statements in place of the `const` fit none of them.
//
// Evidence: `const` at the four layers makes no code, but costs the 26 tuples that the usual
// `x = layer->get_rect()` lacks. The debug build has the same calls, and only slots of locals
// differ. The program 1.0 does not confirm the two texts: with this code it needs at least four.
VA(0x00688220, 0x40e7)
bool t_dialog_caravan_creation::init_dialog()
{
	int       player_number = m_map->get_local_player_number();
	t_player* player = &m_map->get_local_player();
	bool      is_allied = false;

	if (m_town->get_owner_number() != player_number)
	{
		is_allied = true;

		t_army* army = m_town_window->get_trading_army(m_town).get();

		if (army == NULL || army->get_owner_number() != player_number)
		{
			ok_dialog(k_caravan_no_owned_troops, true, "", true);
			return false;
		}
	}
	m_selection[k_to_town] = 0;
	m_selection[k_from_town] = 0;

	t_town_list*          towns = player->get_towns();
	t_town_list::iterator town;

	for (town = towns->begin(); town != towns->end(); town++)
	{
		if ((*town).get() != m_town && (*town)->has(k_building_caravan))
		{
			m_locations[k_from_town].push_back(*town);
			if (!is_allied)
				m_locations[k_to_town].push_back(*town);
		}
	}
	if (!is_allied)
	{
		std::list<t_counted_ptr<t_adv_dwelling> > const&          dwellings = player->get_dwellings();
		std::list<t_counted_ptr<t_adv_dwelling> >::const_iterator dwelling;

		for (dwelling = dwellings.begin(); dwelling != dwellings.end(); dwelling++)
			m_locations[k_to_town].push_back(*dwelling);
	}
	if (m_locations[k_to_town].size() == 0 && m_locations[k_from_town].size() == 0)
	{
		if (m_town->get_owner_number() != player_number)
			ok_dialog(k_caravan_no_other_locations_allied, true, "", true);
		else
			ok_dialog(k_caravan_no_other_locations, true, "", true);
		return false;
	}
	std::stable_sort(m_locations[k_to_town].begin(), m_locations[k_to_town].end(), is_location_before);
	std::stable_sort(m_locations[k_from_town].begin(), m_locations[k_from_town].end(), is_location_before);

	for (std::vector<t_location_ptr>::iterator location = m_locations[k_to_town].begin();
	     location != m_locations[k_to_town].end(); location++)
	{
		t_shared_ptr<t_adventure_path_finder> finder(new t_adventure_path_finder(*m_map));

		m_origin_path_finders.push_back(finder);
		m_origin_is_enclosed.push_back(!setup_pathfinder(*location, *finder));
	}
	m_town_is_enclosed = !setup_pathfinder(m_town, m_town_path_finder);
	m_bitmaps = k_bitmaps.get();

	t_help_block const& help = get_help_block("caravan_create");
	t_keyword_replacer  replacer;

	replacer.add_keyword("%town", m_town->get_name());

	t_bitmap_layer const* layer = m_bitmaps->find("background");
	t_window*             background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	layer = m_bitmaps->find("title");

	t_text_window* text = new t_text_window(get_font(20), layer->get_rect(), background, k_caravan_title,
	                                        t_pixel_24(0, 0, 0));

	text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text->set_justification(k_justify_center);
	layer = m_bitmaps->find("text scroll");
	m_text_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("text");
	m_text = new t_text_window(get_font(18), layer->get_rect(), background, "", t_pixel_24(0, 0, 0));
	m_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_text->set_justification(k_justify_center);
	layer = m_bitmaps->find("buy_text_scroll");
	m_buy_text_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("buy_text");
	m_buy_text = new t_text_window(get_font(18), layer->get_rect(), background, "", t_pixel_24(0, 0, 0));
	m_buy_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_buy_text->set_justification(k_justify_center);
	layer = m_bitmaps->find("target_town_name");
	text = new t_text_window(get_font(18), layer->get_rect(), background, m_town->get_name(), t_pixel_24(0, 0, 0));
	text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text->set_justification(k_justify_center);
	m_image.set_town(m_town);

	t_bitmap_group* town_bitmaps = g_town_list_bitmaps.get(); // Dead in retail (never read)

	layer = m_bitmaps->find("target_town_picture");

	t_buffer_window* picture = new t_buffer_window(layer->get_rect().top_left(), background);

	picture->set_bitmap(m_image.get_bitmap());
	set_help(picture, help, "town");
	layer = m_bitmaps->find("target_town_map");

	t_screen_rect       rect = layer->get_rect();
	t_micro_map_window* map = new t_micro_map_window(rect.top_left(), background);

	map->set_renderer(&m_image.get_map_renderer(*m_map, m_map->get_local_player().get_team(), rect.size(),
	                                            g_town_marker.get()));
	set_help(map, help, "mini_mini_map");
	layer = m_bitmaps->find("target_town_frame");
	new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("scrollbar");
	m_scrollbar = new t_scrollbar(layer->get_rect().top_left(), layer->get_rect().height(), background, 0, 0, true);
	m_scrollbar->set_handler(bound_handler(*this, &t_dialog_caravan_creation::scroll));
	m_scrollbar->set_page_size(k_visible_count);
	layer = m_bitmaps->find("garrison_text_background");
	m_garrison_text_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("garrison_text");
	m_garrison_text = new t_text_window(get_font(16), layer->get_rect(), background, k_caravan_garrison_title,
	                                    t_pixel_24(0, 0, 0));
	m_garrison_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_garrison_text->set_center_horizontal();
	layer = m_bitmaps->find("caravan_text_background");
	m_caravan_text_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("caravan_text");
	m_caravan_text = new t_text_window(get_font(16), layer->get_rect(), background, k_caravan_new_caravan_title,
	                                   t_pixel_24(0, 0, 0));
	m_caravan_text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_caravan_text->set_center_horizontal();
	layer = m_bitmaps->find("ok_button");

	t_button* button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), background, "");

	button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::ok_clicked));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, help, "ok");
	layer = m_bitmaps->find("cancel_button");
	button = new t_button(g_cancel_button.get(), layer->get_rect().top_left(), background, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::cancel_clicked));
	button->add_hotkey(t_key_event(k_key_escape));
	set_help(button, help, "cancel");
	layer = m_bitmaps->find("double_ring_background");
	m_double_ring_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("single_ring_background");
	m_single_ring_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("caravan_ring_background");
	m_caravan_ring_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("double_split_button");
	m_double_split_button = new t_toggle_button(g_divide_button.get(), layer->get_rect().top_left(), background, false, "");
	m_double_split_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::split_clicked));
	set_help(m_double_split_button, help, "split");
	layer = m_bitmaps->find("single_split_button");
	m_single_split_button =
		new t_toggle_button(g_divide_single_button.get(), layer->get_rect().top_left(), background, false, "");
	m_single_split_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::split_clicked));
	set_help(m_single_split_button, help, "split");
	m_transport_button = create_button(m_bitmaps, "transport", background, t_screen_point(0, 0));
	m_transport_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::send_clicked));
	set_help(m_transport_button, help, "transport");
	m_move_garrison_button = create_button(m_bitmaps, "move_to_caravan_double_1", background, t_screen_point(0, 0));
	m_move_garrison_button->set_click_handler(
		bound_handler(*this, &t_dialog_caravan_creation::move_garrison_to_caravan_clicked));
	set_help(m_move_garrison_button, help, "Move_Garrison_To_Caravan");
	m_move_visiting_button = create_button(m_bitmaps, "move_to_caravan_double_2", background, t_screen_point(0, 0));
	m_move_visiting_button->set_click_handler(
		bound_handler(*this, &t_dialog_caravan_creation::move_visiting_to_caravan_clicked));
	set_help(m_move_visiting_button, help, "Move_Visiting_To_Caravan");
	m_move_single_button = create_button(m_bitmaps, "move_to_caravan_single", background, t_screen_point(0, 0));
	m_move_single_button->set_click_handler(
		bound_handler(*this, &t_dialog_caravan_creation::move_single_to_caravan_clicked));
	m_move_caravan_button = create_button(m_bitmaps, "move_back", background, t_screen_point(0, 0));
	m_move_caravan_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::move_caravan_clicked));
	set_help(m_move_caravan_button, help, "Move_Caravan");
	layer = m_bitmaps->find("from_town_released");
	m_from_town_button = new t_toggle_button(layer->get_rect().top_left(), background, false);
	set_button_layers(m_from_town_button, m_bitmaps, "from_town");
	m_from_town_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::from_town_clicked));
	if (m_locations[k_from_town].empty())
		m_from_town_button->enable(false);

	t_item_help const* item = &help["from_town"];

	m_from_town_button->set_help_balloon_text(replacer(item->name));
	m_from_town_button->set_right_click_text(replacer(item->help));
	layer = m_bitmaps->find("from_town_text");
	text = new t_text_window(get_font(16), layer->get_rect(), background, k_caravan_from_town_text, t_pixel_24(0, 0, 0));
	text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text->set_justification(k_justify_center);
	layer = m_bitmaps->find("to_town_released");
	m_to_town_button = new t_toggle_button(layer->get_rect().top_left(), background, false);
	set_button_layers(m_to_town_button, m_bitmaps, "to_town");
	m_to_town_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::to_town_clicked));
	if (m_locations[k_to_town].empty())
		m_to_town_button->enable(false);
	item = &help["to_town"];
	m_to_town_button->set_help_balloon_text(replacer(item->name));
	m_to_town_button->set_right_click_text(replacer(item->help));
	layer = m_bitmaps->find("to_town_text");
	text = new t_text_window(get_font(16), layer->get_rect(), background, k_caravan_to_town_text, t_pixel_24(0, 0, 0));
	text->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text->set_justification(k_justify_center);
	layer = m_bitmaps->find("caravan");
	m_caravan_window = new t_creature_array_window(layer->get_rect().top_left(), &m_caravan,
	                                               t_creature_array_window::k_layout_single, 0, background,
	                                               m_frame, true);
	m_caravan_window->set_change_handler(
		bound_handler(*this, &t_dialog_caravan_creation::caravan_creature_array_changed));
	layer = m_bitmaps->find("garrison");
	m_garrison_window = new t_creature_array_window(layer->get_rect().top_left(), NULL, t_creature_array_window::k_layout_upper,
	                                                0, background, m_frame, true);
	m_garrison_window->link_selection(m_caravan_window);

	t_screen_point point = layer->get_rect().top_left();

	point.y += m_garrison_window->get_frame_height();
	m_visiting_window = new t_creature_array_window(point, NULL, t_creature_array_window::k_layout_lower, 0, background,
	                                                m_frame, true);
	m_visiting_window->link_selection(m_caravan_window);
	m_visiting_window->move_before(m_garrison_window);
	m_single_window = new t_creature_array_window(layer->get_rect().top_left(), NULL, t_creature_array_window::k_layout_single,
	                                              0, background, m_frame, true);
	m_single_window->link_selection(m_caravan_window);

	t_screen_point single_point = layer->get_rect().top_left();

	single_point.y += (m_garrison_window->get_frame_height() + m_visiting_window->get_frame_height()
	                   - m_single_window->get_frame_height()) / 2;
	m_single_window->move(single_point);
	m_single_window->set_allow_drags(m_frame->can_act());
	m_visiting_window->set_allow_drags(m_frame->can_act());
	m_garrison_window->set_allow_drags(m_frame->can_act());
	layer = m_bitmaps->find("buy_button");
	m_buy_button = new t_button(k_buy_button.get(), layer->get_rect().top_left(), background, "");
	m_buy_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_creation::buy_clicked));
	item = &help["buy"];
	m_buy_button->set_help_balloon_text(replacer(item->name));
	m_buy_button->set_right_click_text(replacer(item->help));
	m_buy_button->add_hotkey(t_key_event(k_hotkey_buy.c_str()[0]));
	layer = m_bitmaps->find("buy_portrait");
	m_buy_portrait = new t_creature_icon_window(layer->get_rect(), background, NULL, false);
	layer = m_bitmaps->find("location_1");

	t_screen_rect         location_rect = layer->get_rect();
	t_bitmap_layer const* name_background = m_bitmaps->find("location_1_name_background");
	t_bitmap_layer const* frame = m_bitmaps->find("location_1_frame");
	t_bitmap_layer const* highlighted_frame = m_bitmaps->find("location_1_frame_highlighted");

	layer = m_bitmaps->find("location_1_picture");

	t_screen_rect picture_rect = layer->get_rect();

	layer = m_bitmaps->find("location_1_map");

	t_screen_rect map_rect = layer->get_rect();

	layer = m_bitmaps->find("location_1_name");

	t_screen_rect name_rect = layer->get_rect();
	int           count =
		minimum<unsigned int>(k_visible_count, maximum(m_locations[k_to_town].size(), m_locations[k_from_town].size()));

	for (int i = 0; i < count; i++)
	{
		t_screen_point position;

		if (i == 0)
			position = location_rect.top_left();
		else
		{
			std::string name = format_string("location_%d", i + 1);

			layer = m_bitmaps->find(name);
			position = layer->get_rect().top_left();
		}

		t_visible_location& visible = m_visible_locations[i];
		t_screen_point      offset = position - location_rect.top_left();

		visible.button = new t_button(frame->get_rect().top_left() + offset, background);
		visible.button->set_click_handler(
			add_2nd_argument(bound_handler(*this, &t_dialog_caravan_creation::location_clicked), i));
		visible.picture = new t_buffer_window(picture_rect.top_left() - frame->get_rect().top_left(), visible.button);
		visible.map = new t_micro_map_window(map_rect.top_left() - frame->get_rect().top_left(), visible.button);
		visible.frame = new t_bitmap_layer_window(frame, -frame->get_rect().top_left(), visible.button);
		visible.highlighted_frame =
			new t_bitmap_layer_window(highlighted_frame, -frame->get_rect().top_left(), visible.button);
		visible.highlighted_frame->set_visible(false);
		visible.name_background = new t_bitmap_layer_window(name_background, offset, background);
		visible.name = new t_text_window(get_font(18), name_rect + offset, background, "", t_pixel_24(0, 0, 0));
		visible.name->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		visible.name->set_justification(k_justify_center);
		visible.index = i;
	}

	t_screen_rect dialog_rect = m_bitmaps->get_rect();

	dialog_rect += (m_town_window->get_client_rect().size() - dialog_rect.size()) / 2;
	init(dialog_rect);
	if (!m_locations[k_to_town].empty())
		set_location_type(k_to_town);
	else
		set_location_type(k_from_town);
	return true;
}

// Every caller expands it.
void t_dialog_caravan_creation::cancel()
{
	if (!m_caravan.empty() && !remerge_caravan())
		return;
	if (unselect())
	{
		m_modal_result = k_result_cancel;
		close();
	}
}

VA(0x0068c880, 0x45)
void t_dialog_caravan_creation::close_dialog()
{
	if (is_open())
		cancel();
}

VA(0x0068c8d0, 0x639)
void t_dialog_caravan_creation::buy_clicked(t_button* button)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	assert(m_location_type == k_to_town);
	if (m_location_type != k_to_town)
		return;

	t_location_ptr location = m_locations[k_to_town][m_selection[k_to_town]];

	assert(!location.is_town);
	if (location.is_town)
		return;

	t_adv_dwelling* dwelling = location.dwelling;
	int             days;

	if (get_travel_time_from_origin(m_selection[k_to_town], days) != k_reachable)
	{
		assert(false);
		return;
	}

	t_counted_ptr<t_caravan> caravan =
		new t_caravan(m_map, m_map->get_day() + days, dwelling, m_town, m_map->get_local_player_number());

	dwelling->run_recruit_dialog(this, m_frame, *caravan);
	m_town_window->update_materials();
	if (!caravan->empty())
	{
		send_caravan(caravan);
		dwelling->update_state();
		if (days == 1)
			ok_dialog(replace_keywords(k_dwelling_caravan_sent_1_day, "%destination", m_town->get_name()));
		else
			ok_dialog(replace_keywords(k_dwelling_caravan_sent_multiple_days, "%days", format_string("%d", days),
			                           "%destination", m_town->get_name()));
	}
	update_text_and_creators();
}

VA(0x0068cf20, 0x64)
void t_dialog_caravan_creation::cancel_clicked(t_button* button)
{
	if (!m_caravan.empty())
	{
		if (!yes_no_dialog(k_text_cancel_without_sending, true, true))
			return;
		if (!remerge_caravan())
			return;
	}
	if (!unselect())
		return;
	m_modal_result = k_result_cancel;
	close();
}

VA(0x0068cf90, 0x35)
void t_dialog_caravan_creation::caravan_creature_array_changed()
{
	m_transport_button->enable(!m_caravan.empty());
}

VA(0x0068cfd0, 0x4f)
void t_dialog_caravan_creation::from_town_clicked(t_button* button)
{
	if (m_location_type != k_from_town && unselect())
		set_location_type(k_from_town);
	m_from_town_button->set_pressed(m_location_type == k_from_town);
	m_to_town_button->set_pressed(m_location_type == k_to_town);
}

VA(0x0068d020, 0x3d)
void t_dialog_caravan_creation::location_clicked(t_button* button, int index)
{
	if (m_selection[m_location_type] == m_visible_locations[index].index)
		return;
	if (!unselect())
		return;
	set_selection(m_visible_locations[index].index);
}

VA(0x0068d060, 0x14b)
void t_dialog_caravan_creation::move_caravan_clicked(t_button* button)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	if (m_garrison_window->is_visible())
	{
		m_garrison_window->merge(m_caravan_window, true, true, true);
		m_visiting_window->merge(m_caravan_window, true, true, true);
	}
	else
		m_single_window->merge(m_caravan_window, true, true, true);
}

VA(0x0068d1b0, 0x134)
void t_dialog_caravan_creation::move_garrison_to_caravan_clicked(t_button* button)
{
	if (!m_frame->can_act())
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
	else
		m_caravan_window->merge(m_garrison_window, true, true, true);
}

VA(0x0068d2f0, 0x134)
void t_dialog_caravan_creation::move_single_to_caravan_clicked(t_button* button)
{
	if (!m_frame->can_act())
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
	else
		m_caravan_window->merge(m_single_window, true, true, true);
}

VA(0x0068d430, 0x134)
void t_dialog_caravan_creation::move_visiting_to_caravan_clicked(t_button* button)
{
	if (!m_frame->can_act())
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
	else
		m_caravan_window->merge(m_visiting_window, true, true, true);
}

// Takes the places out of the lists that do not belong to the player any more.
//
// Evidence: the place in front of i is taken before erase and goes back into i at the end, not
// earlier; on which line it is taken leaves no trace. The Mac version has these statements in this
// order, takes nothing from erase, and steps back at the end of the body.
VA(0x0068d570, 0x4dd)
void t_dialog_caravan_creation::on_towns_changed()
{
	if (!is_open())
		return;
	if (m_town->get_information_level() < k_mastery_grandmaster)
	{
		cancel();
		return;
	}

	bool changed = false;
	int  position = m_visible_locations[0].index;

	for (t_location_type type = k_to_town; type < k_location_type_count; enum_incr(type))
	{
		std::vector<t_location_ptr>::iterator i;

		for (i = m_locations[type].begin(); i != m_locations[type].end(); i++)
		{
			if ((*i)->get_owner_number() == m_map->get_local_player_number())
				continue;

			int index = i - m_locations[type].begin();

			changed = true;
			if (m_location_type == type && position > index)
				position--;

			std::vector<t_location_ptr>::iterator previous = i - 1; // stays valid when i is erased

			m_locations[type].erase(i);
			// Retail bug: the flag in m_origin_is_enclosed stays, so that the places behind it get
			// the answer of the one before them.
			if (type == k_to_town)
				m_origin_path_finders.erase(m_origin_path_finders.begin() + index);
			if (m_selection[type] > index || m_selection[type] >= m_locations[type].size())
				m_selection[type]--;
			if (m_location_type == type && position > 0 && position + k_visible_count > m_locations[type].size())
				position--;
			i = previous;
		}
	}
	if (m_locations[k_to_town].empty() && m_locations[k_from_town].empty())
	{
		cancel();
		return;
	}
	if (m_locations[k_to_town].empty())
	{
		m_to_town_button->enable(false);
		if (m_location_type == k_to_town)
		{
			set_location_type(k_from_town);
			return;
		}
	}
	else if (m_locations[k_from_town].empty())
	{
		m_from_town_button->enable(false);
		if (m_location_type == k_from_town)
		{
			set_location_type(k_to_town);
			return;
		}
	}

	int location_count = m_locations[m_location_type].size();

	if (!changed)
		return;

	int count = std::_cpp_min<int>(k_visible_count, location_count - position);
	int i;

	for (i = 0; i < count; i++)
	{
		m_visible_locations[i].index = position + i;
		update_location(i);
	}
	for (; i < k_visible_count; i++)
		show_location(i, false);
	update_text_and_creators();
	if (location_count <= k_visible_count)
		m_scrollbar->set_visible(false);
	else
	{
		m_scrollbar->set_visible(true);
		m_scrollbar->set_limits(0, location_count - k_visible_count);
		m_scrollbar->set_position(position);
	}
}

VA(0x0068da50, 0x38)
void t_dialog_caravan_creation::ok_clicked(t_button* button)
{
	if (!m_caravan.empty())
		send_current_caravan();
	if (!unselect())
		return;
	m_modal_result = k_result_ok;
	close();
}

VA(0x0068da90, 0x80)
void t_dialog_caravan_creation::scroll(t_scrollbar* scrollbar, int position)
{
	int location_count = m_locations[m_location_type].size();

	assert(position < location_count);
	assert(position == 0 || position <= location_count - k_visible_count);

	int available = location_count - position;
	int count = std::_cpp_min<int>(k_visible_count, available);

	for (int i = 0; i < count; i++)
	{
		m_visible_locations[i].index = position + i;
		update_location(i);
	}
}

VA(0x0068db10, 0x14c)
void t_dialog_caravan_creation::send_clicked(t_button* button)
{
	if (!m_frame->can_act())
	{
		ok_dialog(m_frame->get_cannot_act_text(), true, "", true);
		return;
	}
	assert(!m_caravan.empty());
	if (!m_caravan.empty())
		send_current_caravan();
	m_transport_button->enable(false);
}

VA(0x0068dc60, 0x1cc)
void t_dialog_caravan_creation::split_clicked(t_button* button)
{
	if (button->is_pressed())
	{
		m_garrison_window->set_divide_mode(bound_handler(*this, &t_dialog_caravan_creation::cancel_split_mode));
		m_caravan_window->set_divide_mode(bound_handler(*this, &t_dialog_caravan_creation::cancel_split_mode));
		m_visiting_window->set_divide_mode(bound_handler(*this, &t_dialog_caravan_creation::cancel_split_mode));
		m_single_window->set_divide_mode(bound_handler(*this, &t_dialog_caravan_creation::cancel_split_mode));
	}
	else
		cancel_split_mode();
}

VA(0x0068de30, 0x52)
void t_dialog_caravan_creation::to_town_clicked(t_button* button)
{
	if (m_location_type != k_to_town && unselect())
		set_location_type(k_to_town);
	m_from_town_button->set_pressed(m_location_type == k_from_town);
	m_to_town_button->set_pressed(m_location_type == k_to_town);
}

VA(0x0068de90, 0x4b)
void t_dialog_caravan_creation::cancel_split_mode()
{
	m_single_split_button->set_pressed(false);
	m_double_split_button->set_pressed(false);
	m_garrison_window->cancel_divide_mode();
	m_caravan_window->cancel_divide_mode();
	m_visiting_window->cancel_divide_mode();
	m_single_window->cancel_divide_mode();
}

// Retail bug: the path finder looks at all armies on the map, also at those that the player cannot
// see. So the window says that an enemy blocks the way where none is shown, and a longer time where
// the caravan has to go around one.
VA(0x0068dee0, 0x1ea)
t_dialog_caravan_creation::t_pathfind_result t_dialog_caravan_creation::get_travel_time_from_origin(int index, int& days)
{
	if (m_origin_is_enclosed[index])
		return k_unreachable;

	t_adventure_path_finder&     finder = *m_origin_path_finders[index];
	t_footprint const&           footprint = m_town->get_footprint();
	t_adv_map_point              position = m_town->get_position();
	t_map_point_2d               point;
	t_map_point_2d               size = footprint.get_size();
	t_adventure_path_data const* best = NULL;

	for (point.row = 0; point.row < size.row; point.row++)
	{
		for (point.column = 0; point.column < size.column; point.column++)
		{
			if (footprint.is_trigger_cell(point))
			{
				t_adventure_path_data const& data = finder.get_data(point + position);

				if (data.is_reached && (best == NULL || best->move_cost > data.move_cost))
					best = &data;
			}
		}
	}
	if (best == NULL)
		return k_unreachable;
	if (best->blocked_by_enemy)
		return k_blocked_by_enemy;
	days = (best->move_cost + k_caravan_movement - 1) / k_caravan_movement;
	if (days < 1)
		days = 1;
	return k_reachable;
}

VA(0x0068e0d0, 0x181)
t_dialog_caravan_creation::t_pathfind_result t_dialog_caravan_creation::get_travel_time_to_destination(int  index,
                                                                                                       int& days)
{
	if (m_town_is_enclosed)
		return k_unreachable;

	t_adventure_object*          destination = m_locations[k_from_town][index];
	t_footprint const&           footprint = destination->get_footprint();
	t_adv_map_point              position = destination->get_position();
	t_map_point_2d               point;
	t_map_point_2d               size = footprint.get_size();
	t_adventure_path_data const* best = NULL;

	for (point.row = 0; point.row < size.row; point.row++)
	{
		for (point.column = 0; point.column < size.column; point.column++)
		{
			if (footprint.is_trigger_cell(point))
			{
				t_adventure_path_data const& data = m_town_path_finder.get_data(point + position);

				if (data.is_reached && (best == NULL || best->move_cost > data.move_cost))
					best = &data;
			}
		}
	}
	if (best == NULL)
		return k_unreachable;
	if (best->blocked_by_enemy)
		return k_blocked_by_enemy;
	days = (best->move_cost + k_caravan_movement - 1) / k_caravan_movement;
	if (days < 1)
		days = 1;
	return k_reachable;
}

VA(0x0068e260, 0x62)
void t_dialog_caravan_creation::show_location(int index, bool visible)
{
	if (m_visible_locations[index].button != NULL)
	{
		m_visible_locations[index].button->set_visible(visible);
		m_visible_locations[index].map->set_visible(visible);
		m_visible_locations[index].name->set_visible(visible);
		m_visible_locations[index].name_background->set_visible(visible);
		m_visible_locations[index].frame->set_visible(visible);
		m_visible_locations[index].picture->set_visible(visible);
	}
}

VA(0x0068e2d0, 0x234)
bool t_dialog_caravan_creation::remerge_caravan()
{
	t_creature_array_window* window;
	t_creature_array_window* other_window;

	if (m_garrison_window->is_visible())
	{
		window = m_garrison_window;
		other_window = m_visiting_window;
	}
	else
	{
		window = m_single_window;
		other_window = NULL;
	}
	window->merge(m_caravan_window, true, true, true);
	if (other_window != NULL)
		other_window->merge(m_caravan_window, true, true, true);
	if (m_caravan.empty())
		return true;

	t_creature_array* army = window->get_army();
	t_creature_array* other_army;

	if (other_window != NULL)
		other_army = other_window->get_army();
	else
		other_army = NULL;

	army->consolidate();
	if (other_army != NULL)
		other_army->consolidate();
	window->merge(m_caravan_window, true, true, true);
	if (other_window != NULL)
		other_window->merge(m_caravan_window, true, true, true);
	if (m_caravan.empty())
		return true;
	if (other_window != NULL)
	{
		window->merge(other_window, true, true, true);
		army->consolidate();
		window->merge(m_caravan_window, true, true, true);
		other_window->merge(m_caravan_window, true, true, true);
		if (m_caravan.empty())
			return true;
	}
	assert(false);
	ok_dialog(k_caravan_merge_failure);
	return false;
}

VA(0x0068e510, 0x99)
void t_dialog_caravan_creation::send_caravan(t_counted_ptr<t_caravan> caravan)
{
	m_map->add_caravan(caravan);
	m_map->get_local_player().add(caravan);
}

VA(0x0068e5b0, 0x21e)
void t_dialog_caravan_creation::send_current_caravan()
{
	if (m_caravan.empty())
		return;

	t_location_ptr           location = m_locations[m_location_type][m_selection[m_location_type]];
	t_counted_ptr<t_caravan> caravan;
	int                      days;

	if (m_location_type == k_to_town)
	{
		if (get_travel_time_from_origin(m_selection[m_location_type], days) != k_reachable)
		{
			assert(false);
			return;
		}
		caravan = new t_caravan(m_map, m_map->get_day() + days, location, m_town, m_map->get_local_player_number());
		location->update_state();
	}
	else
	{
		if (get_travel_time_to_destination(m_selection[m_location_type], days) != k_reachable)
		{
			assert(false);
			return;
		}
		assert(location.is_town);
		if (!location.is_town)
			return;
		caravan = new t_caravan(m_map, m_map->get_day() + days, m_town, location.town, m_map->get_local_player_number());
		m_town->update_state();
	}
	caravan->swap(m_caravan);
	send_caravan(caravan);
	m_caravan_window->update();
}

VA(0x0068e7d0, 0x1bf)
void t_dialog_caravan_creation::set_location_type(t_location_type type)
{
	m_location_type = type;

	int count = m_locations[m_location_type].size();
	int i;

	for (i = 0; i < k_visible_count; i++)
		show_location(i, i < count);
	if (count <= k_visible_count)
	{
		m_scrollbar->set_visible(false);
		scroll(NULL, 0);
	}
	else
	{
		m_scrollbar->set_visible(true);
		m_scrollbar->set_limits(0, count - k_visible_count);

		int position;

		if (m_selection[m_location_type] + k_visible_count > count)
			position = count - k_visible_count;
		else
			position = m_selection[m_location_type];
		m_scrollbar->set_position(position);
		scroll(NULL, position);
	}
	m_from_town_button->set_pressed(m_location_type == k_from_town);
	m_to_town_button->set_pressed(m_location_type == k_to_town);
	set_selection(m_selection[m_location_type]);
}

VA(0x0068e990, 0x165)
bool t_dialog_caravan_creation::setup_pathfinder(t_adventure_object* origin, t_adventure_path_finder& finder)
{
	m_path_armies.push_back(
		new t_creature_array_wrapper(m_map, m_map->get_local_player_number(), k_caravan_movement));

	t_counted_ptr<t_creature_array_wrapper> army = m_path_armies.back();

	return start_object_adjacent_pathfind(finder, *origin, *army, k_path_search_caravan,
	                                      bound_handler(*army, &t_creature_array_wrapper::set_position));
}

VA(0x0068eb00, 0x77)
void t_dialog_caravan_creation::set_selection(int index)
{
	int visible_index = m_selection[m_location_type] - m_visible_locations[0].index;

	if (visible_index >= 0 && visible_index < k_visible_count)
		m_visible_locations[visible_index].highlighted_frame->set_visible(false);
	m_selection[m_location_type] = index;

	int new_index = m_selection[m_location_type] - m_visible_locations[0].index;
	if (new_index >= 0 && new_index < k_visible_count)
		m_visible_locations[new_index].highlighted_frame->set_visible(true);
	update_text_and_creators();
}

VA(0x0068eb80, 0x1af)
bool t_dialog_caravan_creation::unselect()
{
	if (!m_caravan.empty())
	{
		if (!yes_no_dialog(k_caravan_change_without_sending_text, true, true))
			return false;
		if (!remerge_caravan())
			return false;
	}
	cancel_split_mode();
	if (m_visiting_army.get() != NULL)
	{
		t_adventure_frame* frame = m_map->get_map_window()->get_frame();
		t_town*            town;

		if (m_location_type == k_from_town)
			town = m_town;
		else
		{
			t_location_ptr const& location = m_locations[m_location_type][m_selection[m_location_type]];

			assert(location.is_town);
			town = location.town;
		}

		t_army* army = frame->create_army(town, m_visiting_army, m_temporary_army);

		m_town_window->set_trading_army(town, army);
		frame->update_army(m_visiting_army);
	}
	m_visiting_window->set_army(NULL);
	m_visiting_army = NULL;
	m_temporary_army = NULL;
	return true;
}

VA(0x0068ed30, 0x4b6)
void t_dialog_caravan_creation::update_location(int index)
{
	int               location_index = m_visible_locations[index].index;
	t_location_ptr    location = m_locations[m_location_type][location_index];
	int               days;
	t_pathfind_result result;

	if (m_location_type == k_from_town)
		result = get_travel_time_to_destination(location_index, days);
	else
		result = get_travel_time_from_origin(location_index, days);

	std::string text;

	if (result == k_reachable)
		text = replace_keywords(k_caravan_location_title, "%name", location->get_name(), "%days", format_string("%d", days));
	else
		text = replace_keywords(k_caravan_unreachable_location_title, "%name", location->get_name());
	m_visible_locations[index].name->set_text(text);
	if (location.is_town)
		m_image.set_town(location.town);
	else
		m_image.set_dwelling(location.dwelling);
	m_visible_locations[index].picture->set_bitmap(m_image.get_bitmap());

	t_screen_point size = m_bitmaps->find("location_1_map")->get_rect().size();

	m_visible_locations[index].map->set_renderer(
		&m_image.get_map_renderer(*m_map, m_map->get_local_player().get_team(), size, g_town_marker.get()));
	m_visible_locations[index].button->set_released_image(m_visible_locations[index].picture);
	m_visible_locations[index].button->set_visible(true);
	m_visible_locations[index].highlighted_frame->set_visible(m_visible_locations[index].index == m_selection[m_location_type]);
}

// Chosen for the match, not proven: braces round both arms of each `if` with `else`. The original
// costs 17 to 57 tuples more than the text without them, for it copies the destructor of the text
// for one creature that cannot be reached. The braces cost 26 and make no code. The program 1.0
// allows up to 47, so what is missing may be older than can_act(). Without can_act() the text has
// the size and the calls of the debug build, and it is the program 1.0 in every instruction but the
// offsets, once get_local_player takes the pointer as the 1.0 does.
//
// `const` at every local that does not change costs 21 and fits as well: Complete and the Chinese
// edition take both forms and refuse the text without either. The older programs have other text.
//
// Evidence: get() at the twelve texts would cost 48, one too many for the 1.0.
VA(0x0068f1f0, 0x184f)
void t_dialog_caravan_creation::update_text_and_creators()
{
	t_location_ptr    location = m_locations[m_location_type][m_selection[m_location_type]];
	int               days;
	t_pathfind_result result;

	if (location.is_town)
	{
		t_town* origin;
		t_town* destination;

		if (m_location_type == k_to_town)
		{
			origin = location.town;
			destination = m_town;
			result = get_travel_time_from_origin(m_selection[m_location_type], days);
		}
		else
		{
			origin = m_town;
			destination = location.town;
			result = get_travel_time_to_destination(m_selection[m_location_type], days);
		}

		bool is_reachable;

		switch (result)
		{
			case k_reachable:
				if (days == 1)
				{
					m_text->set_text(replace_keywords(k_caravan_reachable_1_day_text, "%origin", origin->get_name(), "%destination",
					                                  destination->get_name()));
				}
				else
				{
					m_text->set_text(replace_keywords(k_text_reachable_multiple_days, "%origin", origin->get_name(),
					                                  "%destination", destination->get_name(), "%days",
					                                  format_string("%d", days)));
				}
				is_reachable = true;
				break;
			case k_blocked_by_enemy:
				m_text->set_text(replace_keywords(k_caravan_blocked_by_enemy_text, "%origin", origin->get_name(), "%destination",
				                                  destination->get_name()));
				is_reachable = false;
				break;
			case k_unreachable:
				m_text->set_text(replace_keywords(k_caravan_permenantly_blocked_text, "%origin", origin->get_name(), "%destination",
				                                  destination->get_name()));
				is_reachable = false;
				break;
			default:
				assert(false);
				return;
		}
		m_buy_button->set_visible(false);
		m_buy_portrait->set_visible(false);
		m_buy_text_background->set_visible(false);
		m_buy_text->set_visible(false);

		m_visiting_army = m_town_window->get_trading_army(origin);

		t_player* player = &m_map->get_local_player();
		int       player_number = m_map->get_local_player_number();

		// An empty army waits beside the town for creatures that shall leave it. unselect takes it
		// off the map again if none came.
		if (m_visiting_army.get() == NULL && player->can_create_army())
		{
			t_adv_map_point point;

			m_temporary_army = new t_army;
			m_temporary_army->set_owner(m_map->get_local_player_number());
			if (origin->find_adjacent_space(point, *m_temporary_army))
			{
				m_visiting_army = m_temporary_army;
				m_visiting_army->place(*m_map, point);
			}
			else
			{
				m_temporary_army = NULL;
			}
		}

		bool has_two_armies = m_visiting_army.get() != NULL && origin->get_owner_number() == player_number;
		m_visiting_window->set_army(m_visiting_army);
		m_garrison_window->set_army(&origin->get_garrison());
		if (!has_two_armies)
		{
			if (origin->get_owner_number() == player_number)
			{
				m_single_window->set_army(&origin->get_garrison());
				m_move_single_button->set_help_balloon_text(m_move_garrison_button->get_help_balloon_text());
				m_move_single_button->set_right_click_text(m_move_garrison_button->get_right_click_text());
			}
			else
			{
				m_single_window->set_army(m_visiting_army);
				m_move_single_button->set_help_balloon_text(m_move_visiting_button->get_help_balloon_text());
				m_move_single_button->set_right_click_text(m_move_visiting_button->get_right_click_text());
			}
		}
		m_garrison_text_background->set_visible(true);
		m_garrison_text->set_visible(true);
		m_double_ring_background->set_visible(has_two_armies);
		m_double_split_button->set_visible(has_two_armies);
		m_garrison_window->set_visible(has_two_armies);
		m_move_garrison_button->set_visible(has_two_armies && is_reachable);
		m_visiting_window->set_visible(has_two_armies);
		m_move_visiting_button->set_visible(has_two_armies && is_reachable);
		m_single_ring_background->set_visible(!has_two_armies);
		m_move_single_button->set_visible(!has_two_armies && is_reachable);
		m_single_split_button->set_visible(!has_two_armies);
		m_single_window->set_visible(!has_two_armies);
		m_caravan_ring_background->set_visible(is_reachable);
		m_caravan_text_background->set_visible(is_reachable);
		m_caravan_text->set_visible(is_reachable);
		m_caravan_window->set_visible(is_reachable);
		m_move_caravan_button->set_visible(is_reachable);
		m_text_background->set_visible(true);
		m_text->set_visible(true);
		// check_bonus_buildings wakes the heroes, too, but without a window it does not say so.
		resurrect_heroes(*origin, k_text_resurrect_heroes, this);
		if (m_visiting_army.get() != NULL)
		{
			resurrect_heroes(*m_visiting_army, k_text_resurrect_heroes, this);
			m_visiting_army->visit_town(origin);
		}
		origin->check_bonus_buildings(m_visiting_army, NULL, true);
		m_visiting_window->update();
		m_garrison_window->update();
		m_single_window->update();
	}
	else
	{
		assert(m_location_type == k_to_town);

		t_adv_dwelling* dwelling = location.dwelling;
		t_town*         destination = m_town;

		result = get_travel_time_from_origin(m_selection[m_location_type], days);

		int                     population = dwelling->get_population();
		t_creature_type         creature_type = dwelling->get_creature_type();
		t_creature              creature(creature_type, population);
		t_hero_keyword_replacer replacer;
		bool                    can_buy;

		replacer.add_creature(population, creature_type, false);
		replacer.add_keyword("%origin", dwelling->get_name());
		replacer.add_keyword("%destination", destination->get_name());
		replacer.add_keyword("%population", format_string("%d", population));
		switch (result)
		{
			case k_reachable:
				replacer.add_keyword("%days", format_string("%d", days));
				if (population <= 0)
				{
					if (days == 1)
					{
						m_buy_text->set_text(replacer(k_caravan_buy_none_1_day));
					}
					else
					{
						m_buy_text->set_text(replacer(k_caravan_buy_none_multiple_days));
					}
					can_buy = false;
				}
				else if (population == 1)
				{
					if (days == 1)
					{
						m_buy_text->set_text(replacer(k_caravan_buy_one_1_day));
					}
					else
					{
						m_buy_text->set_text(replacer(k_caravan_buy_one_multiple_days));
					}
					can_buy = true;
				}
				else
				{
					if (days == 1)
					{
						m_buy_text->set_text(replacer(k_caravan_buy_multiple_1_day));
					}
					else
					{
						m_buy_text->set_text(replacer(k_caravan_buy_multiple_multiple_days));
					}
					can_buy = true;
				}
				break;
			case k_blocked_by_enemy:
				if (population <= 0)
				{
					m_buy_text->set_text(replacer(k_caravan_buy_none_blocked_by_enemy));
				}
				else if (population == 1)
				{
					m_buy_text->set_text(replacer(k_caravan_buy_one_blocked_by_enemy));
				}
				else
				{
					m_buy_text->set_text(replacer(k_caravan_buy_multiple_blocked_by_enemy));
				}
				can_buy = false;
				break;
			case k_unreachable:
				if (population <= 0)
				{
					m_buy_text->set_text(replacer(k_caravan_buy_none_permenantly_blocked));
				}
				else if (population == 1)
				{
					m_buy_text->set_text(replacer(k_caravan_buy_one_permenantly_blocked));
				}
				else
				{
					m_buy_text->set_text(replacer(k_caravan_buy_multiple_permenantly_blocked));
				}
				can_buy = false;
				break;
			default:
				assert(false);
				return;
		}
		m_buy_portrait->set_visible(true);
		m_buy_portrait->set_creature(&creature, false);
		m_buy_button->set_visible(true);
		m_buy_button->enable(can_buy && m_frame->can_act());
		m_buy_text_background->set_visible(true);
		m_buy_text->set_visible(true);
		m_garrison_text_background->set_visible(false);
		m_garrison_text->set_visible(false);
		m_double_ring_background->set_visible(false);
		m_double_split_button->set_visible(false);
		m_garrison_window->set_visible(false);
		m_visiting_window->set_visible(false);
		m_single_ring_background->set_visible(false);
		m_single_split_button->set_visible(false);
		m_single_window->set_visible(false);
		m_caravan_ring_background->set_visible(false);
		m_caravan_text_background->set_visible(false);
		m_caravan_text->set_visible(false);
		m_caravan_window->set_visible(false);
		m_text_background->set_visible(false);
		m_text->set_visible(false);
		m_move_garrison_button->set_visible(false);
		m_move_visiting_button->set_visible(false);
		m_move_single_button->set_visible(false);
		m_move_caravan_button->set_visible(false);
	}
	m_transport_button->enable(false);
}

// Page up and page down go to the next place.
VA(0x00690ca0, 0x171)
bool t_dialog_caravan_creation::key_down(t_key_event event)
{
	if (event.check_key_event(k_key_page_up) || event.check_key_event(k_key_page_down))
	{
		int  index;
		bool is_valid;

		if (event.check_key_event(k_key_page_up))
		{
			index = m_selection[m_location_type] - 1;
			is_valid = index >= 0;
		}
		else
		{
			index = m_selection[m_location_type] + 1;
			is_valid = index < m_locations[m_location_type].size();
		}
		if (is_valid)
		{
			if (m_visible_locations[0].index > index)
				m_scrollbar->set_position(index);
			else if (m_visible_locations[k_visible_count - 1].index < index)
				m_scrollbar->set_position(index - (k_visible_count - 1));
			for (int i = 0; i < k_visible_count; i++)
			{
				if (m_visible_locations[i].index == index)
				{
					location_clicked(NULL, i);
					break;
				}
			}
			return true;
		}
	}
	return t_window::key_down(event);
}
