#include "precompiled.h"
#include "dialog_caravan_arrivals.h"
#include "adventure_map.h"
#include "adventure_frame.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "caravan.h"
#include "caravan_set.h"
#include "creature_array.h"
#include "creature_array_window.h"
#include "external_string.h"
#include "foreign_creature_array_window_controls.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "keyword_replacer.h"
#include "minimum_maximum.h"
#include "player.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"
#include "town_window.h"

#include <assert.h>

DATA_AT(0x00ab8650)
static t_button_cache k_move_to_garrison_button("button.move_caravan_to_garrison");
DATA_AT(0x00ab8640)
static t_button_cache k_move_to_visiting_button("button.move_caravan_to_visiting");
DATA_AT(0x00ab8628)
static t_external_string const k_text_title("caravan_arrivals.title");
DATA_AT(0x00ab8610)
static t_external_string const k_text_arrivals("caravan_arrivals.text");
DATA_AT(0x00ab85f8)
static t_external_string const k_text_no_arrivals("caravan_arrivals.no_arrivals");
DATA_AT(0x00ab85f0)
static t_bitmap_group_cache k_arrival_bitmaps("dialog.caravan_arrival");

VA(0x00682b80, 0xf0)
t_dialog_caravan_arrivals::t_dialog_caravan_arrivals(t_town_window* town_window, t_town* town, t_adventure_map* map)
	: t_window(k_invisible, town_window), t_adventure_frame_listener(town_window->get_adventure_frame()), m_map(map),
	  m_town(town), m_town_window(town_window)
{
}

// Three caravans at once, each with a button that moves its creatures into the garrison and, if an
// army visits the town, one that moves them there.
//
// Evidence: `point` and `offset` stand inside the loop over the caravans: the debug build
// constructs `point` once for each. One thing speaks against it: the Chinese edition copies
// string::assign for "move_caravan_to_garrison_button", as our text does only with both in front
// of the loop.
VA(0x00682e10, 0x2171)
bool t_dialog_caravan_arrivals::init_dialog(t_creature_array* visiting_army)
{
	t_player& player = m_map->get_local_player();
	int       player_number = m_map->get_local_player_number();
	bool      is_foreign = m_town->get_owner_number() != player_number
	               || (visiting_army != NULL && visiting_army->get_owner_number() != player_number)
	               || !m_frame->can_act();

	t_keyword_replacer replacer;

	replacer.add_keyword("%town", m_town->get_name());

	t_caravan_set const&          caravans = player.get_caravans();
	t_caravan_set::const_iterator caravan_iterator;

	for (caravan_iterator = caravans.get_lower_bound_of_destination(m_town);
	     caravan_iterator != caravans.end() && (*caravan_iterator)->get_destination().get() == m_town;
	     caravan_iterator++)
	{
		if ((*caravan_iterator)->has_arrived())
			m_caravans.push_back(*caravan_iterator);
	}
	if (m_caravans.empty())
	{
		ok_dialog(replacer(k_text_no_arrivals), true, "", true);
		return false;
	}
	m_bitmaps = k_arrival_bitmaps.get();

	t_help_block const& help = get_help_block("caravan_arrival");
	t_help_block const& shared_help = get_help_block("shared");
	t_bitmap_layer*     layer = m_bitmaps->find("background");
	t_window*           background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	layer = m_bitmaps->find("text scroll");
	new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);
	layer = m_bitmaps->find("title scroll");
	new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);

	t_text_window* text_window;

	layer = m_bitmaps->find("title");
	text_window = new t_text_window(get_font(20), layer->get_rect(), background, replacer(k_text_title),
	                                t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	layer = m_bitmaps->find("text");
	text_window = new t_text_window(get_font(16), layer->get_rect(), background, replacer(k_text_arrivals),
	                                t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();

	t_button* button;

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), background, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_caravan_arrivals::ok_clicked));
	button->add_hotkey(t_key_event(k_key_enter));
	set_help(button, shared_help, "ok");

	t_bitmap_layer*                   army_background;
	t_creature_array_window::t_layout layout;

	if (visiting_army != NULL)
	{
		army_background = m_bitmaps->find("double_garrison_background");
		layer = m_bitmaps->find("double_garrison_rings");
		layout = t_creature_array_window::k_layout_upper;
	}
	else
	{
		army_background = m_bitmaps->find("single_garrison_background");
		layer = m_bitmaps->find("single_garrison_rings");
		layout = t_creature_array_window::k_layout_single;
	}
	new t_bitmap_layer_window(army_background, t_screen_point(0, 0), background);
	m_garrison_window = new t_creature_array_window(layer->get_rect().top_left(), m_town.get(), layout, 0, background,
	                                                m_frame, true);
	if (is_foreign)
		setup_foreign_creature_array_window_controls(*m_map, m_garrison_window);
	if (visiting_army != NULL)
	{
		t_screen_point position = layer->get_rect().top_left();

		position.y += m_garrison_window->get_frame_height();
		m_visiting_window = new t_creature_array_window(position, visiting_army, t_creature_array_window::k_layout_lower,
		                                                0, background, m_frame, true);
		m_visiting_window->link_selection(m_garrison_window);
		m_visiting_window->move_before(m_garrison_window);
		layer = m_bitmaps->find("move_garrison_button");
		button = new t_button(k_move_garrison_down_button.get(), layer->get_rect().top_left(), background, "");
		if (m_town->get_owner_number() == player_number && m_frame->can_act())
			button->set_click_handler(
				discard_argument<t_button*>(bound_handler(*this, &t_dialog_caravan_arrivals::move_garrison_clicked)));
		else
			button->enable(false);
		set_help(button, shared_help, "move_garrison_to_adjacent");
		layer = m_bitmaps->find("move_visiting_button");
		button = new t_button(k_move_up_button.get(), layer->get_rect().top_left(), background, "");
		if (visiting_army->get_owner_number() == player_number && m_frame->can_act())
			button->set_click_handler(
				discard_argument<t_button*>(bound_handler(*this, &t_dialog_caravan_arrivals::move_visiting_clicked)));
		else
			button->enable(false);
		set_help(button, shared_help, "move_adjacent_to_garrison");
		if (is_foreign)
			setup_foreign_creature_array_window_controls(*m_map, m_visiting_window);
	}
	if (m_caravans.size() > k_visible_count)
	{
		layer = m_bitmaps->find("scrollbar");

		t_scrollbar* scrollbar = new t_scrollbar(layer->get_rect().top_left(), layer->get_height(), background, 0,
		                                         m_caravans.size() - k_visible_count, true);

		scrollbar->set_page_size(k_visible_count);
		scrollbar->set_handler(bound_handler(*this, &t_dialog_caravan_arrivals::scroll));
	}

	int count = minimum<unsigned int>(k_visible_count, m_caravans.size());

	layer = m_bitmaps->find("caravan_1");

	t_screen_point  origin = layer->get_rect().top_left();
	t_bitmap_layer* caravan_background = m_bitmaps->find("caravan_background");

	layer = m_bitmaps->find("move_caravan_to_garrison_button");

	t_screen_point garrison_offset = layer->get_rect().top_left() - origin;

	layer = m_bitmaps->find("move_caravan_to_visiting_button");

	t_screen_point visiting_army_offset = layer->get_rect().top_left() - origin;

	layer = m_bitmaps->find("caravan_rings");

	t_screen_point caravan_rings_offset = layer->get_rect().top_left() - origin;

	for (int i = 0; i < count; i++)
	{
		t_screen_point point;

		if (i == 0)
			point = origin;
		else
		{
			layer = m_bitmaps->find(format_string("caravan_%d", i + 1));
			point = layer->get_rect().top_left();
		}

		t_screen_point offset = point - origin;

		new t_bitmap_layer_window(caravan_background, offset, background);
		button = new t_button(k_move_to_garrison_button.get(), point + garrison_offset, background, "");
		button->set_click_handler(discard_argument<t_button*>(
			add_argument(bound_handler(*this, &t_dialog_caravan_arrivals::move_to_garrison_clicked), i)));
		button->enable(m_frame->can_act());
		set_help(button, help, "move_caravan_to_garrison");
		if (visiting_army != NULL)
		{
			button = new t_button(k_move_to_visiting_button.get(), point + visiting_army_offset, background, "");
			button->set_click_handler(discard_argument<t_button*>(
				add_argument(bound_handler(*this, &t_dialog_caravan_arrivals::move_to_visiting_clicked), i)));
			button->enable(m_frame->can_act());
			set_help(button, help, "move_caravan_to_visiting");
		}
		m_visible_caravan_windows[i] =
			new t_creature_array_window(point + caravan_rings_offset, m_caravans[i].get(),
		                                t_creature_array_window::k_layout_single, 0, background, m_frame, true);
		m_visible_caravan_windows[i]->link_selection(m_garrison_window);
		if (is_foreign)
			setup_foreign_creature_array_window_controls(*m_map, m_visible_caravan_windows[i]);
	}

	t_screen_rect rect = m_bitmaps->get_rect();

	rect += (get_parent()->get_client_rect().size() - rect.size()) / 2;
	init(rect);
	return true;
}

VA(0x00684f90, 0x15)
void t_dialog_caravan_arrivals::close_dialog()
{
	if (is_open())
		ok_clicked(NULL);
}

VA(0x00684fb0, 0x1f)
void t_dialog_caravan_arrivals::move_garrison_clicked()
{
	assert(m_visiting_window);
	if (m_visiting_window)
		m_visiting_window->merge(m_garrison_window, true, true, true);
}

VA(0x00684fd0, 0x20)
void t_dialog_caravan_arrivals::move_to_garrison_clicked(int index)
{
	m_garrison_window->merge(m_visible_caravan_windows[index], true, true, true);
}

VA(0x00684ff0, 0x26)
void t_dialog_caravan_arrivals::move_to_visiting_clicked(int index)
{
	assert(m_visiting_window);
	if (m_visiting_window)
		m_visiting_window->merge(m_visible_caravan_windows[index], true, true, true);
}

VA(0x00685020, 0x1d)
void t_dialog_caravan_arrivals::move_visiting_clicked()
{
	assert(m_visiting_window);
	if (m_visiting_window)
		m_garrison_window->merge(m_visiting_window, true, true, true);
}

VA(0x00685040, 0x7e)
void t_dialog_caravan_arrivals::ok_clicked(t_button* button)
{
	for (int i = 0; i < m_caravans.size(); i++)
	{
		t_counted_ptr<t_caravan>& caravan = m_caravans[i];

		if (caravan->empty())
		{
			caravan->get_owner()->remove(caravan);
			m_map->remove_caravan(caravan);
		}
	}
	close();
}

VA(0x006850c0, 0x7d)
void t_dialog_caravan_arrivals::scroll(t_scrollbar* scrollbar, int position)
{
	for (int i = 0; i < k_visible_count; i++)
	{
		if (m_visible_caravan_windows[i])
		{
			assert(position + i < m_caravans.size());
			if (position + i < m_caravans.size())
				m_visible_caravan_windows[i]->set_army(m_caravans[position + i].get());
			else
				m_visible_caravan_windows[i]->set_army(NULL);
			m_visible_caravan_windows[i]->select_creature(t_creature_array::k_no_slot);
		}
	}
}
