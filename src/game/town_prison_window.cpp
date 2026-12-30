#include "precompiled.h"
#include "town_prison_window.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "banners.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "creature_rings.h"
#include "elements_of.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "hero.h"
#include "interface_help.h"
#include "player.h"
#include "player_color.h"
#include "portrait_size.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"

int const k_frame_count = 7;

DATA_AT(0x00ad0238)
extern t_external_string const k_text_class_level("class_level.dialog");

namespace
{
	DATA_AT(0x00ad0220)
	t_external_string const k_text_title("town_prison_prison_title.misc");
	DATA_AT(0x00ad0208)
	t_external_string const k_text_no_prisoners("town_prison_no_prisoners.misc");
	t_bitmap_group_cache k_prison_bitmaps("dialog.prison");
}

DATA_AT(0x00a85e3c)
static char const* k_ring_names[] = { "vertical_top", "vertical_middle", "vertical_bottom" };

int const k_ring_count = ELEMENTS_OF(k_ring_names);

// The places of the names above. The names of the values are ours.
enum
{
	k_ring_top,
	k_ring_middle,
	k_ring_bottom
};

// Shows the heroes held in the town's prison. With no prisoner the constructor only says so and
// closes the window again before anything is built. Otherwise one frame is made for each
// prisoner up to the number the dialog has room for, a scrollbar only if there are more, and
// the first prisoner is selected and shown with portrait, flag, name, class and level.
VA(0x008a68c0, 0x1337)
t_town_prison_window::t_town_prison_window(t_town* town, t_adventure_frame* frame, t_window* parent)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame), m_town(town)
{
	t_screen_rect  rect;
	t_screen_point origin(0, 0);

	m_prisoners = town->get_prisoner_list();
	if (m_prisoners.size() == 0)
	{
		ok_dialog(k_text_no_prisoners, false, "", true);
		close();
		return;
	}
	m_frame = frame;
	m_bitmaps = k_prison_bitmaps.get();
	m_banners = g_banners_38.get();

	t_bitmap_layer*        layer = m_bitmaps->find("background");
	t_bitmap_layer_window* background = new t_bitmap_layer_window(layer, origin, this);

	rect = m_bitmaps->find("hero_portrait")->get_rect();
	m_hero_portrait = new t_bitmap_layer_window(t_cached_ptr<t_bitmap_layer>(), rect.top_left(), this);
	rect = m_bitmaps->find("hero_flag")->get_rect();
	m_hero_flag = new t_bitmap_layer_window(t_cached_ptr<t_bitmap_layer>(), rect.top_left(), this);
	rect = m_banners->find(k_player_color_keyword[k_player_red])->get_rect();
	m_hero_banner = new t_bitmap_layer_window(t_cached_ptr<t_bitmap_layer>(), rect.top_left(), m_hero_flag);
	rect = m_bitmaps->find("hero_name")->get_rect();
	m_hero_name = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_hero_name->set_center_horizontal();
	rect = m_bitmaps->find("hero_class")->get_rect();
	m_hero_class = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_hero_class->set_center_horizontal();
	rect = m_bitmaps->find("hero_level")->get_rect();
	m_hero_level = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	m_hero_level->set_center_horizontal();
	rect = m_bitmaps->find("title")->get_rect();

	t_text_window* title =
		new t_text_window(get_font(rect.height()), rect, this, k_text_title, t_pixel_24(0, 0, 0));

	title->set_center_horizontal();

	int frame_count = m_prisoners.size();

	if (frame_count > k_frame_count)
		frame_count = k_frame_count;
	rect = m_bitmaps->find("imprisoned_heroes")->get_rect();
	create_frames(rect.top_left(), frame_count, this);

	int limit = 0;

	if (m_prisoners.size() > k_frame_count)
	{
		limit = m_prisoners.size() - k_frame_count;
		rect = m_bitmaps->find("scrollbar")->get_rect();
		m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
		m_scrollbar->set_position(0);
		m_scrollbar->set_handler(bound_handler(*this, &t_town_prison_window::scrollbar_move));
		m_scrollbar->set_limits(0, limit);
	}
	m_selected_prisoner = 0;
	update_frames(0);
	set_highlight(0);

	t_help_block const& help = get_help_block("shared");

	rect = m_bitmaps->find("Close_Button")->get_rect();

	t_button* button = new t_button(g_ok_button.get(), rect.top_left(), background, "");

	button->set_click_handler(bound_handler(*this, &t_town_prison_window::close_click));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x008a7df0, 0x77a)
void t_town_prison_window::create_frames(t_screen_point const& point, int count, t_window* parent)
{
	t_cached_ptr<t_bitmap_group> ring_bitmaps = g_creature_rings.get();
	t_screen_point               ring_origin;
	t_screen_point               button_corner;
	std::string                  name;
	t_bitmap_layer*              hero_rings[k_ring_count];
	t_bitmap_layer*              highlights[k_ring_count];
	int                          i;

	for (i = 0; i < k_ring_count; i++)
	{
		name = k_ring_names[i];
		hero_rings[i] = ring_bitmaps->find(name);
		name += "_highlight";
		highlights[i] = ring_bitmaps->find(name);
	}

	t_screen_rect          portrait_rect = ring_bitmaps->find("portrait")->get_rect();
	t_screen_point         ring_offset(0, 0); // Dead in retail (never used)
	t_screen_point         offset;
	t_button*              button;
	t_bitmap_layer_window* portrait;
	t_bitmap_layer_window* frame;
	t_window*              window;
	int                    ring;
	t_hero*                hero; // Dead in retail (never read)
	t_player_color         color;
	t_bitmap_layer*        layer;

	// Evidence: the frame of the debug build has ring, hero, color and layer among the locals of
	// the function, and ring_origin, hero_rings, ring_offset and button_corner behind them. These
	// four names are chosen for that place; the original ones are not known.
	ring_origin = point;
	for (i = 0; i < count; i++)
	{
		if (i == 0)
			ring = k_ring_top;
		else if (i == count - 1)
			ring = k_ring_bottom;
		else
			ring = k_ring_middle;

		t_bitmap_layer* ring_layer = hero_rings[ring];

		offset = -ring_layer->get_rect().top_left();
		button_corner = ring_origin + portrait_rect.top_left() + offset;

		button = new t_button(button_corner, this);
		portrait = new t_bitmap_layer_window(t_cached_ptr<t_bitmap_layer>(), t_screen_point(0, 0), button);
		button->set_released_image(portrait);
		button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_town_prison_window::portrait_clicked), i));
		button->enable(true);
		button->update_size();
		m_portraits.push_back(portrait);

		frame = new t_bitmap_layer_window(ring_layer, ring_origin + offset, this);
		m_rings.push_back(frame);

		t_bitmap_layer* highlight = highlights[ring];

		frame = new t_bitmap_layer_window(highlight, ring_origin + offset, this);
		m_highlights.push_back(frame);
		ring_origin.y += highlight->get_height();
	}

	t_adventure_map* map = m_frame->get_map();
	t_screen_rect    flag_rect = m_bitmaps->find("hero_1_flag")->get_rect();

	for (i = 0; i < m_prisoners.size(); i++)
	{
		hero = m_prisoners[i].hero.get();

		window = new t_window(flag_rect, k_invisible, this);

		int       player_number = m_prisoners[i].player_number;
		t_player& player = map->get_player(player_number);

		color = player.get_color();
		layer = m_banners->find(k_player_color_keyword[color]);

		t_bitmap_layer_window* flag = // Dead in retail (never read)
			new t_bitmap_layer_window(layer, t_screen_point(0, 0), window);

		m_flags.push_back(window);
	}
}

VA(0x008a8570, 0x21a)
void t_town_prison_window::update_frames(int first_prisoner)
{
	t_screen_point   position;
	t_adventure_map* map = m_frame->get_map(); // Dead in retail (never read)
	int              i;
	int              prisoner = first_prisoner;

	for (i = 0; i < m_flags.size(); i++)
		m_flags[i]->set_visible(false);
	m_first_prisoner = first_prisoner;
	for (i = 0; i < m_portraits.size(); i++)
	{
		t_hero* hero = m_prisoners[prisoner].hero;

		m_portraits[i]->set_bitmap(hero->get_portrait(k_small_portrait_size, false), false);
		m_portraits[i]->set_help_balloon_text(hero->get_name(false));

		std::string name = format_string("hero_%i_flag", i + 1);

		position = m_bitmaps->find(name)->get_rect().top_left();
		m_flags[prisoner]->move(position);
		m_flags[prisoner]->set_visible(true);
		prisoner++;
	}
}

VA(0x008a8790, 0x3b3)
void t_town_prison_window::set_highlight(int frame)
{
	if (m_prisoners.size() == 0)
		return;
	m_highlighted_frame = frame;
	for (int i = 0; i < m_portraits.size(); i++)
	{
		m_highlights[i]->set_visible(false);
		m_rings[i]->set_visible(true);
	}
	m_highlights[frame]->set_visible(true);
	m_rings[frame]->set_visible(false);

	t_hero* hero = m_prisoners[m_selected_prisoner].hero;

	m_hero_portrait->set_bitmap(hero->get_portrait(k_large_portrait_size, false), false);
	m_hero_name->set_text(hero->get_name(false));
	m_hero_class->set_text(hero->get_class_name());
	m_hero_class->set_right_click_text(hero->get_class_description());
	m_hero_level->set_text(replace_keywords(k_text_class_level, "%level", format_string("%i", hero->get_level())));

	t_adventure_map* map = m_frame->get_map();
	int              player_number = m_prisoners[m_selected_prisoner].player_number;
	t_player&        player = map->get_player(player_number);
	t_player_color   color = player.get_color();

	m_hero_flag->set_bitmap(m_banners->find(k_player_color_keyword[color]), false);
}

// Evidence: folded with t_scenario_info_window::close_dialog.
void t_town_prison_window::close_dialog()
{
	if (is_open())
		close_click(NULL);
}

VA(0x008a8b50, 0x1b)
void t_town_prison_window::portrait_clicked(t_button* button, int frame)
{
	m_selected_prisoner = m_first_prisoner + frame;
	set_highlight(frame);
}

VA(0x008a8b70, 0x2d)
void t_town_prison_window::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	update_frames(position);
	m_selected_prisoner = m_first_prisoner + m_highlighted_frame;
	set_highlight(m_highlighted_frame);
}

void t_town_prison_window::close_click(t_button* button)
{
	close();
}
