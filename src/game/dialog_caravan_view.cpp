#include "precompiled.h"
#include "dialog_caravan_view.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "banners.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "caravan_set.h"
#include "external_string.h"
#include "font.h"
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
#include "town_list.h"

#include "va.h"

#include <assert.h>

DATA(0x00ab8ba8)
static t_external_string const k_text_no_caravans_global("caravan_view.no_caravans_global");
DATA(0x00ab8b90)
static t_external_string const k_text_no_caravans_town("caravan_view.no_caravans_town");
DATA(0x00ab8b78)
static t_external_string const k_text_title_global("caravan_view.title_global");
DATA(0x00ab8b60)
static t_external_string const k_text_title_town("caravan_view.title_town");
DATA(0x00ab8b48)
static t_external_string const k_text_day_subtext("caravan_view.day_subtext");
DATA(0x00ab8b30)
static t_external_string const k_text_days_subtext("caravan_view.days_subtext");
DATA(0x00ab8b18)
static t_external_string const k_text_days_help_balloon("caravan_view.days_help_balloon");
DATA(0x00ab8b00)
static t_external_string const k_text_days_right_click("caravan_view.days_right_click");
DATA(0x00ab8ae8)
static t_external_string const k_text_today("caravan_view.today_text");
DATA(0x00ab8ad0)
static t_external_string const k_text_today_right_click("caravan_view.today_right_click");
DATA(0x00ab8ab8)
static t_external_string const k_text_arrived("caravan_view.arrived_text");
DATA(0x00ab8aa0)
static t_external_string const k_text_arrived_right_click("caravan_view.arrived_right_click");
DATA(0x00ab8a88)
static t_external_string const k_text_location_self("caravan_view.location_self");
DATA(0x00ab8a70)
static t_external_string const k_text_location_other("caravan_view.location_other");
DATA(0x00ab8a68)
static t_bitmap_group_cache k_view_bitmaps("dialog.caravan_view");

VA(0x00695fa0, 0xc8)
t_dialog_caravan_view::t_dialog_caravan_view(t_window* parent, t_adventure_frame* frame, t_adventure_map* map)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame), m_map(map)
{
}

// Evidence: with `const` at layer, the own class of background and set_justification the function is exact with
// both compilers. set_center_horizontal(true) and a t_window* give the same instructions, and the debug build of
// 2002 cannot tell them apart; they cost the inliner more, or the function less, than the game allows. Other sums of
// such forms would do as well. The names ok_button and amount_background are ours, chosen by the places of the
// two variables in the frame of 2002.
VA(0x006962a0, 0x1d77)
bool t_dialog_caravan_view::init_dialog(t_town* town)
{
	m_town = town;

	t_keyword_replacer replacer;

	if (town != 0)
	{
		add_caravans_for_town(town, -1000);
		replacer.add_keyword("%town", town->get_name());
	}
	else
	{
		int                           player_number = m_map->get_local_player_number();
		t_player&                     player = m_map->get_local_player();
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
		if (town != 0)
			ok_dialog(replacer(k_text_no_caravans_town), true, "", true);
		else
			ok_dialog(k_text_no_caravans_global, true, "", true);
		return false;
	}
	m_bitmaps = k_view_bitmaps.get(0);
	m_banners = g_banners_55.get(0);

	t_help_block const& help = get_help_block("caravan_view");
	t_bitmap_layer const*  layer = m_bitmaps->find("background");
	t_bitmap_layer_window* background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this, true);

	layer = m_bitmaps->find("title scroll");
	new t_bitmap_layer_window(layer, t_screen_point(0, 0), background, true);

	std::string title;

	if (town != 0)
		title = replacer(k_text_title_town);
	else
		title = k_text_title_global;
	layer = m_bitmaps->find("title");

	t_text_window* title_window = new t_text_window(get_font(20), layer->get_rect(), background, title,
	                                                t_pixel_24(0, 0, 0), false, false);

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

	t_button* ok_button = new t_button(g_ok_button.get(0), layer->get_rect().top_left(), background, "");

	ok_button->set_click_handler(bound_handler(*this, &t_dialog_caravan_view::close_clicked));
	ok_button->add_hotkey(t_key_event(k_key_enter, 0));
	// Retail bug: the title gets the help of the button.
	set_help(title_window, help, "close");
	m_position = 0;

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

		new t_bitmap_layer_window(days_background, offset, background, true);
		new t_bitmap_layer_window(amount_background, offset, background, true);
		new t_bitmap_layer_window(rings_background, offset, background, true);
		new t_bitmap_layer_window(location_scroll, offset, background, true);

		m_visible_caravans[i].flag = new t_bitmap_layer_window(0, point + flag_offset, background, true);
		set_help(m_visible_caravans[i].flag, help, "flag");
		m_visible_caravans[i].days = new t_text_window(get_font(16), point + days_rect, background, "", t_pixel_24(0, 0, 0), false,
		                                 false);
		m_visible_caravans[i].days->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_visible_caravans[i].days->set_justification(k_justify_center);
		m_visible_caravans[i].days->set_help_balloon_text(k_text_days_help_balloon);
		m_visible_caravans[i].days_subtext = new t_text_window(get_font(12), point + days_subtext_rect, background, "",
		                                         t_pixel_24(0, 0, 0), false, false);
		m_visible_caravans[i].days_subtext->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_visible_caravans[i].days_subtext->set_justification(k_justify_center);
		m_visible_caravans[i].days_subtext->set_right_click_text(k_text_days_right_click);
		m_visible_caravans[i].days_subtext->set_help_balloon_text(k_text_days_help_balloon);
		m_visible_caravans[i].location = new t_text_window(get_font(16), point + location_rect, background, "", t_pixel_24(0, 0, 0),
		                                     false, false);
		m_visible_caravans[i].location->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_visible_caravans[i].location->set_justification(k_justify_center);
		set_help(m_visible_caravans[i].location, help, "location");
		m_visible_caravans[i].creatures = new t_creature_info_window(point + rings_offset, 0, k_skill_mastery_count,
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
	t_caravan_set::iterator caravan = m_map->get_caravans().get_lower_bound_of_destination(town);
	t_caravan_set::iterator end = m_map->get_caravans().end();

	while (caravan != end && (*caravan)->get_destination().get() == town)
	{
		if ((*caravan)->get_owner_number() != excluded_player)
			m_caravans.push_back(caravan->get());
		caravan++;
	}
}

void t_dialog_caravan_view::close_clicked(t_button* button)
{
	close(true);
}

void t_dialog_caravan_view::close_dialog()
{
	if (is_open())
		close(true);
}

VA(0x00698130, 0x5e)
void t_dialog_caravan_view::scroll(t_scrollbar* scrollbar, int position)
{
	assert(m_caravans.size() <= k_visible_count || position + k_visible_count <= m_caravans.size());
	m_position = position;

	int count = minimum<unsigned int>(k_visible_count, m_caravans.size());

	for (int i = 0; i < count; i++)
		update_visible(i);
}

VA(0x00698190, 0x36)
void t_dialog_caravan_view::selection_changed(t_creature_info_window* window, int slot, int index)
{
	if (slot == -1)
		return;
	for (int i = 0; i < k_visible_count; i++)
	{
		if (i != index && m_visible_caravans[i].creatures.get() != 0)
			m_visible_caravans[i].creatures->select_creature(-1);
	}
}

VA(0x006981d0, 0x6ec)
void t_dialog_caravan_view::update_visible(int index)
{
	int number = m_position + index;

	assert(number < m_caravans.size());

	if (m_visible_caravans[index].creatures.get() == 0)
		return;

	t_caravan const* caravan = m_caravans[number];
	int              owner_number = caravan->get_owner_number(); // Dead in retail (never read)
	t_player*        owner = caravan->get_owner();
	t_bitmap_layer*  layer = m_banners->find(k_player_color_keyword[owner->get_color()]);

	m_visible_caravans[index].flag->set_bitmap(layer, true);
	m_visible_caravans[index].creatures->set_army(caravan);
	if (same_team(owner, &m_map->get_local_player()))
	{
		m_visible_caravans[index].creatures->set_scouting_level(k_skill_mastery_count);
		m_visible_caravans[index].location->set_text(replace_keywords(k_text_location_self, "%origin", caravan->get_origin_name(),
		                                            "%destination", caravan->get_destination()->get_name()));
	}
	else
	{
		m_visible_caravans[index].creatures->set_scouting_level(k_mastery_none);
		m_visible_caravans[index].location->set_text(
			replace_keywords(k_text_location_other, "%destination", caravan->get_destination()->get_name()));
	}
	if (caravan->has_arrived())
	{
		m_visible_caravans[index].days->set_font(get_font(14));
		m_visible_caravans[index].days->set_text(k_text_arrived);
		m_visible_caravans[index].days->set_right_click_text(k_text_arrived_right_click);
		m_visible_caravans[index].days_subtext->set_visible(false);
		return;
	}

	// Evidence: in the debug build of 2002 get_arrival_day comes first, in one expression; the game asks for today first.
	int today = m_frame->get_displayed_day();
	int days = caravan->get_arrival_day() - today;

	if (days == 0)
	{
		m_visible_caravans[index].days->set_font(get_font(14));
		m_visible_caravans[index].days->set_text(k_text_today);
		m_visible_caravans[index].days->set_right_click_text(k_text_today_right_click);
		m_visible_caravans[index].days_subtext->set_visible(false);
	}
	else
	{
		m_visible_caravans[index].days->set_font(get_font(36));
		m_visible_caravans[index].days->set_text(format_string("%d", days));
		m_visible_caravans[index].days->set_right_click_text(k_text_days_right_click);
		m_visible_caravans[index].days_subtext->set_visible(true);
		if (days == 1)
			m_visible_caravans[index].days_subtext->set_text(k_text_day_subtext);
		else
			m_visible_caravans[index].days_subtext->set_text(k_text_days_subtext);
	}
}
