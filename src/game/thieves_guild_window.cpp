#include "precompiled.h"

#include "thieves_guild_window.h"

#include "adventure_map.h"
#include "adventure_frame.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_event.h"
#include "material.h"
#include "player.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"

namespace
{
	t_bitmap_group_cache k_thieves_guild_bitmaps("dialog.thieves_guild");
}

DATA_AT(0x00acf8d0)
static t_external_string const k_text_title("thieves_guild_title.misc");
DATA_AT(0x00acf8b8)
static t_external_string const k_text_introduction("thieves_guild_intro.misc");
DATA_AT(0x00acf8a0)
static t_external_string const k_text_towns("thieves_guild_towns.misc");
DATA_AT(0x00acf888)
static t_external_string const k_text_armies("thieves_guild_armies.misc");
DATA_AT(0x00acf870)
static t_external_string const k_text_income("thieves_guild_income.misc");

VA(0x00887b40, 0xe26)
t_thieves_guild_window::t_thieves_guild_window(t_adventure_frame* frame, t_adventure_map& map)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
	t_help_block const& help = get_help_block("thieves_guild");

	m_bitmaps = k_thieves_guild_bitmaps.get();

	t_screen_rect         rect;
	t_screen_point        origin(0, 0);
	t_bitmap_layer const* layer;
	t_button*             button;
	t_text_window*        text_window;
	t_window*             window;

	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, origin, this);

	t_screen_rect parent_rect;

	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_thieves_guild_window::ok_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_title);
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("text")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_introduction);
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("town_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_towns);
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("army_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_armies);
	text_window->set_center_horizontal();

	rect = m_bitmaps->find("income_text")->get_rect();
	text_window = new t_text_window(get_font(rect.height()), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_income);
	text_window->set_center_horizontal();

	show_town_bars(map);
	show_army_bars(map);
	show_income_bars(map);
}

// Shows the part of a bar that the value makes of the maximum. The border is what the part shows
// above the colored one. The image is not used.
static void set_bar_height(int value, int maximum, int bar_height, t_window* bar, t_window* image, int minimum, int border)
{
	int           limit = bar_height;
	int           height = value * limit / maximum;
	t_screen_rect rect = bar->get_screen_rect();

	if (height > limit)
		height = limit;
	if (height < minimum)
		height = minimum;
	height += border;
	rect.top = rect.bottom - height;
	bar->move_screen_rect(rect, false);
}

// A bar consists of four parts, one upon the other. Each has a window with the size of its picture,
// and in it one that hides what is above the height of the bar.
VA(0x00888b30, 0x1072)
void t_thieves_guild_window::draw_bar(t_window* parent, t_screen_point point, int value, int maximum, t_player_color color,
                                      t_window_list& bars)
{
	t_screen_rect         rect;
	t_bitmap_layer const* black_outline = m_bitmaps->find("black_outline");
	t_screen_point        black_offset;
	t_bitmap_layer const* gold_border = m_bitmaps->find("gold_border");
	t_screen_point        gold_offset;
	t_bitmap_layer const* inner_outline = m_bitmaps->find("inner_outline");
	t_screen_point        inner_offset;
	std::string           name;
	t_bitmap_layer const* bar;
	t_window*             window;
	t_window*             clip_window;
	int                   bar_height;

	name = format_string("%s_bar", k_player_color_keyword[color]);
	bar = m_bitmaps->find(name);
	bar_height = bar->get_rect().height();
	black_offset = black_outline->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	gold_offset = gold_border->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	inner_offset = inner_outline->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();

	// How far each part shows, from the lower edge of its picture:
	//
	//      +-----------------+   height + 8   black_outline
	//      | +-------------+ |   height + 6   gold_border
	//      | |  +-------+  | |   height + 2   inner_outline
	//      | |  | +---+ |  | |   height       the bar in the color of the player
	//      | |  | |   | |  | |
	//      | |  | |   | |  | |
	//      +-+--+-+---+-+--+-+
	//
	// The height is value / maximum of the whole bar, but at least 1.
	rect = black_outline->get_rect();
	window = new t_window(rect - rect.top_left() + point + black_offset, k_transparent, parent);
	bars.push_back(window);
	clip_window = new t_window(rect - rect.top_left(), k_invisible, window);
	bars.push_back(clip_window);
	window = new t_bitmap_layer_window(black_outline, t_screen_point(0, 0), clip_window, false);
	bars.push_back(window);
	set_bar_height(value, maximum, bar_height, clip_window, window, 1, 8);

	rect = gold_border->get_rect();
	window = new t_window(rect - rect.top_left() + point + gold_offset, k_transparent, parent);
	bars.push_back(window);
	clip_window = new t_window(rect - rect.top_left(), k_invisible, window);
	bars.push_back(clip_window);
	window = new t_bitmap_layer_window(gold_border, t_screen_point(0, 0), clip_window, false);
	bars.push_back(window);
	set_bar_height(value, maximum, bar_height, clip_window, window, 1, 6);

	rect = inner_outline->get_rect();
	window = new t_window(rect - rect.top_left() + point + inner_offset, k_transparent, parent);
	bars.push_back(window);
	clip_window = new t_window(rect - rect.top_left(), k_invisible, window);
	bars.push_back(clip_window);
	window = new t_bitmap_layer_window(inner_outline, t_screen_point(0, 0), clip_window, false);
	bars.push_back(window);
	set_bar_height(value, maximum, bar_height, clip_window, window, 1, 2);

	rect = bar->get_rect();
	window = new t_window(rect - rect.top_left() + point, k_transparent, parent);
	bars.push_back(window);
	clip_window = new t_window(rect - rect.top_left(), k_invisible, window);
	bars.push_back(clip_window);
	window = new t_bitmap_layer_window(bar, t_screen_point(0, 0), clip_window, false);
	bars.push_back(window);
	set_bar_height(value, maximum, bar_height, clip_window, window, 1, 0);
}

VA(0x00889bb0, 0x51c)
void t_thieves_guild_window::show_town_bars(t_adventure_map& map)
{
	std::vector<t_counted_ptr<t_player> > const& players = map.get_players();
	int                                          maximum = map.get_town_count();
	int                                          player_count = players.size();

	if (maximum == 0)
		return;

	t_screen_point spacing(0, 0);
	t_screen_point offset(0, 0);
	t_screen_point point(0, 0);
	std::string    name;
	int            bar_width = m_bitmaps->find("red_bar")->get_rect().width();
	t_screen_rect  rect;

	offset = m_bitmaps->find("town_graph")->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	spacing = m_bitmaps->find("green_bar")->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	rect = m_bitmaps->find("town_graph")->get_rect();
	point = rect.top_left();

	point.x += rect.width() / 2;
	point.x -= (spacing.x * (player_count - 1) + bar_width) / 2;
	point.y -= offset.y;
	for (int i = 0; i < player_count; i++)
	{
		t_town_list*   towns = players[i]->get_towns(); // Dead in retail (never used)
		int            town_count = players[i]->get_town_count();
		t_player_color color = players[i]->get_color();

		name = format_string("%s_bar", k_player_color_keyword[color]);

		t_bitmap_layer const* bar = m_bitmaps->find(name); // Dead in retail (never used): draw_bar() looks it up again
		draw_bar(this, point, town_count, maximum, color, m_town_bars);
		point.x += spacing.x;
	}
}

// Retail bug: a material is divided by its worth in gold instead of multiplied, so the bar shows
// hardly more than the gold.
static int get_player_total_gold_income(t_player* player, t_adventure_map& map)
{
	int                     result = 0;
	int                     day = map.get_day();
	t_material_array const& income = player->get_income(day);

	for (int i = 0; i < k_material_count; i++)
		result += income[i] / k_material_value[i];
	return result;
}

VA(0x0088a0d0, 0x4eb)
void t_thieves_guild_window::show_income_bars(t_adventure_map& map)
{
	std::vector<t_counted_ptr<t_player> > const& players = map.get_players();
	int                                          player_count = players.size();
	int                                          maximum = map.get_total_income();

	if (maximum == 0)
		return;

	t_screen_point spacing;
	t_screen_point offset(0, 0);
	t_screen_point point(0, 0);
	std::string    name;
	int            bar_width = m_bitmaps->find("red_bar")->get_rect().width();
	t_screen_rect  rect;

	offset = m_bitmaps->find("town_graph")->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	spacing = m_bitmaps->find("green_bar")->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	rect = m_bitmaps->find("income_graph")->get_rect();
	point = rect.top_left();

	point.x += rect.width() / 2;
	point.x -= (spacing.x * (player_count - 1) + bar_width) / 2;
	point.y -= offset.y;
	for (int i = 0; i < player_count; i++)
	{
		t_player_color color = players[i]->get_color();

		name = format_string("%s_bar", k_player_color_keyword[color]);

		t_bitmap_layer const* bar = m_bitmaps->find(name); // Dead in retail (never used): draw_bar() looks it up again

		int income = get_player_total_gold_income(players[i], map);

		draw_bar(this, point, income, maximum, color, m_income_bars);
		point.x += spacing.x;
	}
}

VA(0x0088a5c0, 0x4b6)
void t_thieves_guild_window::show_army_bars(t_adventure_map& map)
{
	std::vector<t_counted_ptr<t_player> > const& players = map.get_players();
	int                                          player_count = players.size();
	t_screen_point                               spacing;
	t_screen_point                               offset(0, 0);
	t_screen_point                               point(0, 0);
	std::string                                  name;
	int                                          bar_width = m_bitmaps->find("red_bar")->get_rect().width();
	t_screen_rect                                rect;

	offset = m_bitmaps->find("town_graph")->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	spacing = m_bitmaps->find("green_bar")->get_rect().top_left() - m_bitmaps->find("red_bar")->get_rect().top_left();
	rect = m_bitmaps->find("army_graph")->get_rect();
	point = rect.top_left();

	point.x += rect.width() / 2;
	point.x -= (spacing.x * (player_count - 1) + bar_width) / 2;
	point.y -= offset.y;

	int maximum = 6000;
	int i;

	for (i = 0; i < player_count; i++)
	{
		int experience = players[i]->get_total_army_experience();

		if (experience > maximum)
			maximum = experience;
	}
	for (i = 0; i < player_count; i++)
	{
		t_player_color color = players[i]->get_color();

		name = format_string("%s_bar", k_player_color_keyword[color]);

		t_bitmap_layer const* bar = m_bitmaps->find(name); // Dead in retail (never used): draw_bar() looks it up again

		int experience = players[i]->get_total_army_experience();

		draw_bar(this, point, experience, maximum, color, m_army_bars);
		point.x += spacing.x;
	}
}

void t_thieves_guild_window::ok_clicked(t_button* button)
{
	close();
}

// Evidence: folded with t_scenario_info_window::close_dialog. The Mac version has it
// at this place (0x4b0420).
void t_thieves_guild_window::close_dialog()
{
	if (is_open())
		ok_clicked(NULL);
}

static void close_bars(t_window_list& bars)
{
	t_window_list::iterator bar;

	for (bar = bars.begin(); bar != bars.end(); bar++)
		(*bar)->close();
	bars.clear();
}

VA(0x0088aa80, 0xf8)
void t_thieves_guild_window::on_armies_changed()
{
	if (!is_open() || m_frame == NULL)
		return;
	close_bars(m_army_bars);
	close_bars(m_income_bars);
	show_army_bars(*m_frame->get_map());
	show_income_bars(*m_frame->get_map());
}

VA(0x0088ab80, 0xf8)
void t_thieves_guild_window::on_towns_changed()
{
	if (!is_open() || m_frame == NULL)
		return;
	close_bars(m_town_bars);
	close_bars(m_income_bars);
	show_town_bars(*m_frame->get_map());
	show_income_bars(*m_frame->get_map());
}
