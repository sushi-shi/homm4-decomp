#include "precompiled.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "button.h"
#include "button_cache.h"
#include "campaign_file_header.h"
#include "carryover_data.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "dialog_campaign_score.h"
#include "dialog_high_score.h"
#include "external_string.h"
#include "format_string.h"
#include "high_scores.h"
#include "interface_help.h"
#include "key_event.h"
#include "main_menu.h"
#include "score_computer.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_window.h"

static int const k_score_multiplier = 5;

DATA_AT(0x00ab8340)
static t_bitmap_group_cache const k_bitmaps("dialog.campaign_score");
DATA_AT(0x00ab8328)
static t_external_string const k_text_title("title.campaign_score");
DATA_AT(0x00ab8310)
static t_external_string const k_text_high_score_save_problem("high_score_save_problem.misc");
DATA_AT(0x00ab82f8)
static t_external_string const k_text_average("average.campaign_score");

VA(0x0067de50, 0x3c2)
t_dialog_campaign_score::t_dialog_campaign_score(t_adventure_map* map, std::string const& player_name, t_window* parent)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), parent)
{
	t_screen_rect rect;

	m_player_name = player_name;
	gather_data(map);
	m_bitmaps = k_bitmaps.get();

	t_bitmap_layer const* layer = m_bitmaps->find("background");

	set_bitmap(layer, false);
	rect = layer->get_rect();
	rect += t_screen_point((get_parent()->get_width() - rect.width()) / 2,
	                       (get_parent()->get_height() - rect.height()) / 2);
	move(rect);
	set_drop_shadow(true);
	create_title();
	create_buttons();

	int hidden_lines = m_lines.size() - m_displays.size();

	if (hidden_lines > 0)
	{
		rect = m_bitmaps->find("scrollbar")->get_rect();
		m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, hidden_lines, true);
		m_scrollbar->set_handler(bound_handler(*this, &t_dialog_campaign_score::scroll));
	}
	else
		m_scrollbar = NULL;
	scroll(NULL, 0);
}

VA(0x0067e3c0, 0x29c)
void t_dialog_campaign_score::gather_data(t_adventure_map const* map)
{
	assert(map->is_multi_scenario());

	t_campaign_file_ref const&                           file = map->get_file_ref();
	t_counted_ptr<t_multi_scenario_campaign_file_header> header = create_multi_scenario_campaign_file_header(file, NULL);

	if (header.get() == NULL)
	{
		file_open_failure(file);
		return;
	}
	m_campaign_name = header->get_name();

	t_carryover_data const* data = const_cast<t_adventure_map*>(map)->build_carry_out_data().get();

	assert(data != NULL);
	assert(data->get_scenario_score_count() == header->get_map_count());

	m_days = 0;
	m_score = 0;
	for (int i = 0; i < header->get_map_count(); i++)
	{
		t_line_data         line;
		t_map_header const& map_header = header->get_map_header(i);

		line.name = map_header.name;

		t_scenario_score score = data->get_scenario_score(i);

		line.score = format_string("%0d", score.score);
		m_days += score.days;
		m_score += score.score;
		m_lines.push_back(line);
	}
	m_average = m_score / i;
	m_score = m_average * k_score_multiplier;
	m_creature = get_rank_creature(m_score, k_max_campaign_score);
}

VA(0x0067e6d0, 0x1df)
void t_dialog_campaign_score::create_title()
{
	t_screen_rect  rect = m_bitmaps->find("title")->get_rect();
	t_text_window* window;

	window = new t_text_window(get_font(rect.height()), rect, this, k_text_title, t_pixel_24(0, 0, 0));
	window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
}

// Also makes the lines: the average, the multiplier, the campaign, and one for each layer whose
// name begins with "line_"; scroll() fills these with the maps.
VA(0x0067e8b0, 0x1060)
void t_dialog_campaign_score::create_buttons()
{
	t_help_block const& help = get_help_block("shared");
	t_screen_point      close_position = m_bitmaps->find("close_button")->get_rect().top_left();

	m_close_button = new t_button(g_ok_button.get(), close_position, this, "");
	m_close_button->set_click_handler(bound_handler(*this, &t_dialog_campaign_score::close_click));
	m_close_button->add_hotkey(t_key_event(k_key_enter));
	set_help(m_close_button, help, "ok");

	t_bitmap_layer*        background = m_bitmaps->find("map_background");
	t_screen_rect          background_rect = background->get_rect();
	t_screen_point         origin = background_rect.top_left();
	t_screen_rect          name_rect = m_bitmaps->find("map_name")->get_rect() - origin;
	t_screen_rect          score_rect = m_bitmaps->find("map_score")->get_rect() - origin;
	t_pixel_24             color(0, 0, 0);
	t_pixel_24             shadow_color(200, 200, 200); // Dead in retail (never used)
	t_bitmap_layer_window* window = NULL;
	t_text_window*         text_window = NULL;
	t_screen_point         position = m_bitmaps->find("map_average")->get_rect().top_left();

	window = new t_bitmap_layer_window(background, position - origin, this);
	text_window = new t_text_window(get_font(name_rect.height()), name_rect, window, k_text_average, color);
	text_window = new t_text_window(get_font(score_rect.height()), score_rect, window, format_string("%i", m_average),
	                                color);
	text_window->set_right_justified(true);
	position = m_bitmaps->find("multiplier")->get_rect().top_left();
	window = new t_bitmap_layer_window(background, position - origin, this);
	text_window = new t_text_window(get_font(score_rect.height()), score_rect, window, "x5", color);
	text_window->set_right_justified(true);

	t_screen_point campaign_position = m_bitmaps->find("Campaign")->get_rect().top_left();

	window = new t_bitmap_layer_window(background, campaign_position - origin, this);
	text_window = new t_text_window(get_font(name_rect.height()), name_rect, window, m_campaign_name, color);

	std::string text(format_string("%0d", m_score));

	text_window = new t_text_window(get_font(score_rect.height()), score_rect, window, text, color);
	text_window->set_right_justified(true);
	for (int i = 0; i < m_bitmaps->size(); i++)
	{
		t_bitmap_layer const& layer = (*m_bitmaps)[i];

		if (strnicmp(layer.get_name().c_str(), "line_", 5) != 0)
			continue;

		t_line_display display;
		t_screen_point line_position = layer.get_rect().top_left();

		display.window = new t_bitmap_layer_window(background, line_position - origin, this);
		display.name = new t_text_window(get_font(name_rect.height()), name_rect, display.window, "", color);
		display.score = new t_text_window(get_font(score_rect.height()), score_rect, display.window, "", color);
		display.score->set_right_justified(true);
		m_displays.push_back(display);
	}
}

VA(0x0067f910, 0xfc)
void t_dialog_campaign_score::scroll(t_scrollbar* scrollbar, int position)
{
	int i;
	int line;

	m_position = position;
	for (i = 0, line = position; line < m_lines.size() && i < m_displays.size(); i++, line++)
	{
		m_displays[i].name->set_text(m_lines[line].name);
		m_displays[i].score->set_text(m_lines[line].score);
		m_displays[i].window->set_visible(true);
	}
	while (i < m_displays.size())
	{
		m_displays[i].window->set_visible(false);
		i++;
	}
}

VA(0x0067fa10, 0x219)
void t_dialog_campaign_score::close_click(t_button* button)
{
	bool                         is_high_score = false;
	t_counted_ptr<t_high_scores> scores = read_high_scores_file();

	if (scores->check_high_scores(m_campaign_name, m_days, m_score, m_player_name, false, m_creature))
		is_high_score = true;

	t_counted_ptr<t_window> parent = get_parent();

	close();
	if (is_high_score)
	{
		if (!write_high_scores_file(scores))
			ok_dialog(k_text_high_score_save_problem);

		t_counted_ptr<t_high_score_dialog> dialog;

		dialog = new t_high_score_dialog(parent, *scores, false);
		dialog->run_modal();
	}
}
