#include "precompiled.h"
#include "dialog_caravan_view.h"
#include "adventure_map.h"
#include "adventure_frame.h"
#include "banners.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "caravan.h"
#include "caravan_set.h"
#include "creature_info_window.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "keyword_replacer.h"
#include "minimum_maximum.h"
#include "player.h"
#include "player_color.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town.h"
#include "town_list.h"

#include <assert.h>

namespace
{
DATA_AT(0x00ab8ba8)
t_external_string const k_no_caravans_global("caravan_view.no_caravans_global");
DATA_AT(0x00ab8b90)
t_external_string const k_no_caravans_town("caravan_view.no_caravans_town");
DATA_AT(0x00ab8b78)
t_external_string const k_title_global("caravan_view.title_global");
DATA_AT(0x00ab8b60)
t_external_string const k_title_town("caravan_view.title_town");
DATA_AT(0x00ab8b48)
t_external_string const k_day_subtext("caravan_view.day_subtext");
DATA_AT(0x00ab8b30)
t_external_string const k_days_subtext("caravan_view.days_subtext");
DATA_AT(0x00ab8b18)
t_external_string const k_days_help_balloon("caravan_view.days_help_balloon");
DATA_AT(0x00ab8b00)
t_external_string const k_days_right_click("caravan_view.days_right_click");
DATA_AT(0x00ab8ae8)
t_external_string const k_today_text("caravan_view.today_text");
DATA_AT(0x00ab8ad0)
t_external_string const k_today_right_click("caravan_view.today_right_click");
DATA_AT(0x00ab8ab8)
t_external_string const k_arrived_text("caravan_view.arrived_text");
DATA_AT(0x00ab8aa0)
t_external_string const k_arrived_right_click("caravan_view.arrived_right_click");
DATA_AT(0x00ab8a88)
t_external_string const k_location_self("caravan_view.location_self");
DATA_AT(0x00ab8a70)
t_external_string const k_location_other("caravan_view.location_other");
DATA_AT(0x00ab8a68)
t_bitmap_group_cache const k_view_bitmaps("dialog.caravan_view");

// For add_caravans_for_town: the caravans of all players. The name is ours.
int const k_no_excluded_player = -1000;
}

VA(0x00695fa0, 0xc8)
t_dialog_caravan_view::t_dialog_caravan_view(t_window* parent, t_adventure_frame* frame, t_adventure_map& map)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame), m_map(map)
{
}

// Three caravans at once: the banner of the owner, the days, the creatures and the way.
//
// Evidence: `const` at layer, the class of background and set_justification follow from the calls
// that the game copies; the debug build does not show them. The names ok_button and
// amount_background are ours, chosen by the places of the two variables in its frame.
VA(0x006962a0, 0x1d77)
bool t_dialog_caravan_view::init_dialog(t_town* town)
{
	m_town = town;

	t_keyword_replacer replacer;

	if (town != NULL)
	{
		add_caravans_for_town(town, k_no_excluded_player);
		replacer.add_keyword("%town", town->get_name());
	}
	else
	{
		int                           player_number = m_map.get_local_player_number();
		t_player&                     player = m_map.get_local_player();
		t_caravan_set const&          caravans = player.get_caravans();
		t_caravan_set::const_iterator caravan;

		for (caravan = caravans.begin(); caravan != caravans.end(); caravan++)
			m_caravans.push_back(caravan->get());

		t_counted_ptr<t_town_list> towns = player.get_towns();
		t_town_list::iterator      current;

		for (current = towns->begin(); current != towns->end(); ++current)
			add_caravans_for_town(*current, player_number);
	}
	if (m_caravans.empty())
	{
		if (town != NULL)
			ok_dialog(replacer(k_no_caravans_town), true, "", true);
		else
			ok_dialog(k_no_caravans_global, true, "", true);
		return false;
	}
	m_bitmaps = k_view_bitmaps.get();
	m_banners = g_banners_55.get();

	t_help_block const&    help = get_help_block("caravan_view");
	t_bitmap_layer const*  layer = m_bitmaps->find("background");
	t_bitmap_layer_window* background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	layer = m_bitmaps->find("title scroll");
	new t_bitmap_layer_window(layer, t_screen_point(0, 0), background);

	std::string title;

	if (town != NULL)
		title = replacer(k_title_town);
	else
		title = k_title_global;
	layer = m_bitmaps->find("title");

	t_text_window* title_window = new t_text_window(get_font(20), layer->get_rect(), background, title,
	                                                t_pixel_24(0, 0, 0));

	title_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	title_window->set_justification(k_justify_center);
	if (m_caravans.size() > k_visible_count)
	{
		layer = m_bitmaps->find("scrollbar");

		t_scrollbar* scrollbar = new t_scrollbar(layer->get_rect().top_left(), layer->get_rect().height(), background, 0,
		                                         m_caravans.size() - k_visible_count, true);

		scrollbar->set_handler(bound_handler(*this, &t_dialog_caravan_view::scroll));
		scrollbar->set_page_size(k_visible_count);
	}
	layer = m_bitmaps->find("close_button");

	t_button* ok_button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), background, "");

	ok_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_view::close_clicked));
	ok_button->add_hotkey(t_key_event(k_key_enter));
	// Retail bug: the title gets the help of the button.
	set_help(title_window, help, "close");
	m_first_visible = 0;

	int count = minimum<unsigned int>(k_visible_count, m_caravans.size());

	layer = m_bitmaps->find("caravan_1");

	t_screen_point origin = layer->get_rect().top_left();

	layer = m_bitmaps->find("flag_1");

	t_screen_point flag_offset = layer->get_rect().top_left() - origin;

	layer = m_bitmaps->find("days_text");

	t_screen_rect days_rect = layer->get_rect() - origin;

	layer = m_bitmaps->find("days_subtext");

	t_screen_rect days_subtext_rect = layer->get_rect() - origin;

	layer = m_bitmaps->find("caravan_rings");

	t_screen_point rings_offset = layer->get_rect().top_left() - origin;

	layer = m_bitmaps->find("location");

	t_screen_rect location_rect = layer->get_rect() - origin;

	t_bitmap_layer* days_background = m_bitmaps->find("days_background");
	t_bitmap_layer* amount_background = m_bitmaps->find("number_background");
	t_bitmap_layer* rings_background = m_bitmaps->find("rings_background");
	t_bitmap_layer* location_scroll = m_bitmaps->find("location_scroll");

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

		new t_bitmap_layer_window(days_background, offset, background);
		new t_bitmap_layer_window(amount_background, offset, background);
		new t_bitmap_layer_window(rings_background, offset, background);
		new t_bitmap_layer_window(location_scroll, offset, background);

		m_visible_caravans[i].flag = new t_bitmap_layer_window(NULL, point + flag_offset, background);
		set_help(m_visible_caravans[i].flag, help, "flag");
		m_visible_caravans[i].days = new t_text_window(get_font(16), point + days_rect, background, "", t_pixel_24(0, 0, 0));
		m_visible_caravans[i].days->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_visible_caravans[i].days->set_justification(k_justify_center);
		m_visible_caravans[i].days->set_help_balloon_text(k_days_help_balloon);
		m_visible_caravans[i].days_subtext = new t_text_window(get_font(12), point + days_subtext_rect, background, "",
		                                         t_pixel_24(0, 0, 0));
		m_visible_caravans[i].days_subtext->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_visible_caravans[i].days_subtext->set_justification(k_justify_center);
		m_visible_caravans[i].days_subtext->set_right_click_text(k_days_right_click);
		m_visible_caravans[i].days_subtext->set_help_balloon_text(k_days_help_balloon);
		m_visible_caravans[i].location = new t_text_window(get_font(16), point + location_rect, background, "", t_pixel_24(0, 0, 0));
		m_visible_caravans[i].location->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_visible_caravans[i].location->set_justification(k_justify_center);
		set_help(m_visible_caravans[i].location, help, "location");
		m_visible_caravans[i].creatures = new t_creature_info_window(point + rings_offset, NULL, k_skill_mastery_count,
		                                               t_creature_info_window::k_layout_single, background);

		t_handler_2<t_creature_info_window*, int> handler =
			add_3rd_argument(bound_handler(*this, &t_dialog_caravan_view::selection_changed), i);

		m_visible_caravans[i].creatures->set_select_handler(handler);
		update_visible(i);
	}

	t_screen_rect rect = m_bitmaps->get_rect();

	rect += (get_parent()->get_client_rect().size() - rect.size()) / 2;
	init(rect);
	return true;
}

VA(0x00698020, 0x10d)
void t_dialog_caravan_view::add_caravans_for_town(t_town* town, int excluded_player)
{
	t_caravan_set::iterator caravan = m_map.get_caravans().get_lower_bound_of_destination(town);
	t_caravan_set::iterator end = m_map.get_caravans().end();

	while (caravan != end && (*caravan)->get_destination().get() == town)
	{
		if ((*caravan)->get_owner_number() != excluded_player)
			m_caravans.push_back(caravan->get());
		caravan++;
	}
}

void t_dialog_caravan_view::close_clicked(t_button* button)
{
	close();
}

void t_dialog_caravan_view::close_dialog()
{
	if (is_open())
		close();
}

VA(0x00698130, 0x5e)
void t_dialog_caravan_view::scroll(t_scrollbar* scrollbar, int position)
{
	assert(m_caravans.size() <= k_visible_count || position + k_visible_count <= m_caravans.size());
	m_first_visible = position;

	int count = minimum<unsigned int>(k_visible_count, m_caravans.size());

	for (int i = 0; i < count; i++)
		update_visible(i);
}

VA(0x00698190, 0x36)
void t_dialog_caravan_view::selection_changed(t_creature_info_window* window, int slot, int index)
{
	if (slot == t_creature_array::k_no_slot)
		return;
	for (int i = 0; i < k_visible_count; i++)
	{
		if (i != index && m_visible_caravans[i].creatures.get() != NULL)
			m_visible_caravans[i].creatures->select_creature(t_creature_array::k_no_slot);
	}
}

VA(0x006981d0, 0x6ec)
void t_dialog_caravan_view::update_visible(int index)
{
	int number = m_first_visible + index;

	assert(number < m_caravans.size());

	if (m_visible_caravans[index].creatures.get() == NULL)
		return;

	t_caravan const* caravan = m_caravans[number];
	int              owner_number = caravan->get_owner_number(); // Dead in retail (never read)
	t_player*        owner = caravan->get_owner();
	t_bitmap_layer*  layer = m_banners->find(k_player_color_keyword[owner->get_color()]);

	m_visible_caravans[index].flag->set_bitmap(layer, true);
	m_visible_caravans[index].creatures->set_army(caravan);
	if (same_team(owner, &m_map.get_local_player()))
	{
		m_visible_caravans[index].creatures->set_scouting_level(k_skill_mastery_count);
		m_visible_caravans[index].location->set_text(replace_keywords(k_location_self, "%origin", caravan->get_origin_name(),
		                                            "%destination", caravan->get_destination()->get_name()));
	}
	else
	{
		m_visible_caravans[index].creatures->set_scouting_level(k_mastery_none);
		m_visible_caravans[index].location->set_text(
			replace_keywords(k_location_other, "%destination", caravan->get_destination()->get_name()));
	}
	if (caravan->has_arrived())
	{
		m_visible_caravans[index].days->set_font(get_font(14));
		m_visible_caravans[index].days->set_text(k_arrived_text);
		m_visible_caravans[index].days->set_right_click_text(k_arrived_right_click);
		m_visible_caravans[index].days_subtext->set_visible(false);
		return;
	}

	// Evidence: in the debug build get_arrival_day comes first, in one expression; the
	// game asks for today first.
	int today = m_frame->get_displayed_day();
	int days = caravan->get_arrival_day() - today;

	if (days == 0)
	{
		m_visible_caravans[index].days->set_font(get_font(14));
		m_visible_caravans[index].days->set_text(k_today_text);
		m_visible_caravans[index].days->set_right_click_text(k_today_right_click);
		m_visible_caravans[index].days_subtext->set_visible(false);
	}
	else
	{
		m_visible_caravans[index].days->set_font(get_font(36));
		m_visible_caravans[index].days->set_text(format_string("%d", days));
		m_visible_caravans[index].days->set_right_click_text(k_days_right_click);
		m_visible_caravans[index].days_subtext->set_visible(true);
		if (days == 1)
			m_visible_caravans[index].days_subtext->set_text(k_day_subtext);
		else
			m_visible_caravans[index].days_subtext->set_text(k_days_subtext);
	}
}
