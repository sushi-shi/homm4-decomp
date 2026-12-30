#include "precompiled.h"

#include "new_map_options_dialog.h"

#include "banners.h"
#include "bitmap_group_cache.h"
#include "button_cache.h"
#include "dialog_campaign.h"
#include "enum_operators.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_code.h"
#include "map_header.h"
#include "network_setup.h"
#include "options.h"
#include "scenario_info_window.h"
#include "standard_fonts.h"
#include "town_properties.h"
#include "town_type.h"

#include <algorithm>

t_bitmap_group_cache g_banners_38("icons.flags.38");
static t_bitmap_group_cache const k_arrow_bitmaps("button.arrows");
extern t_external_string const k_text_back_button("back.shared");
static t_external_string const k_text_turn_length_1("new_map_turn_length_1.misc");
static t_external_string const k_text_turn_length_2("new_map_turn_length_2.misc");
static t_external_string const k_text_turn_length_3("new_map_turn_length_3.misc");
static t_external_string const k_text_turn_length_4("new_map_turn_length_4.misc");
static t_external_string const k_text_turn_length_5("new_map_turn_length_5.misc");
static t_external_string const k_text_turn_length_6("new_map_turn_length_6.misc");
static t_external_string const k_text_turn_length_7("new_map_turn_length_7.misc");
static t_external_string const k_text_turn_length_8("new_map_turn_length_8.misc");
static t_external_string const k_text_turn_length_9("new_map_turn_length_9.misc");
static t_external_string const k_text_turn_length_10("new_map_turn_length_10.misc");
static t_external_string const k_text_turn_length_11("new_map_turn_length_11.misc");

// Unused: its constructor shows it, as those of the next constants show them.
static t_external_string const k_text_turn_lengths[] = {
	k_text_turn_length_1, k_text_turn_length_2, k_text_turn_length_3,  k_text_turn_length_4,
	k_text_turn_length_5, k_text_turn_length_6, k_text_turn_length_7,  k_text_turn_length_8,
	k_text_turn_length_9, k_text_turn_length_10, k_text_turn_length_11,
};

static t_bitmap_group_cache const k_banners_16("icons.flags.16"); // Unused
static t_bitmap_group_cache const k_dialog_bitmaps("dialog.new_game_options");
extern t_external_string const k_text_player("Player.new_game");
extern t_external_string const k_text_begin("begin");

static i32 const k_turn_duration_unlimited = 10;
static i32 const k_no_team_number = -1; // of a team that no line has yet.

t_new_map_options_dialog::t_new_map_options_dialog(t_window* parent, t_map_header const& header)
	: t_window(k_invisible, parent)
	, m_header(&header)
{
	t_screen_rect parent_rect;
	t_screen_rect rect;

	t_help_block const& shared_help_block = get_help_block("shared"); // Never read

	t_help_block const& help_block = get_help_block("file_open");
	i32                 i;

	for (i = 0; i < k_max_players; i++)
		m_player_setup[i].is_human = false;
	m_names.push_back(k_text_player);
	parent_rect = parent->get_client_rect();
	m_bitmaps = k_dialog_bitmaps.get();
	m_difficulty = k_difficulty_intermediate;
	rect = m_bitmaps->get_rect();
	rect += t_screen_point((parent_rect.width() - rect.width()) / 2, (parent_rect.height() - rect.height()) / 2);
	rect.right += k_drop_shadow_distance;
	rect.bottom += k_drop_shadow_distance;
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this);
	m_background->set_drop_shadow(true);

	t_help_block const& scenario_help_block = get_help_block("scenario_information");
	t_button*           button;

	button = new t_button(g_large_button.get(), find_location("back_button"), m_background.get(), k_text_back_button);
	button->set_click_handler(bound_handler(*this, &t_new_map_options_dialog::cancel));
	set_help(button, scenario_help_block, "close");
	button->add_hotkey(t_key_event(k_key_escape));
	m_begin_button = new t_button(g_large_button.get(), find_location("begin_button"), m_background.get(), k_text_begin);
	m_begin_button->set_click_handler(bound_handler(*this, &t_new_map_options_dialog::begin));
	set_help(m_begin_button.get(), help_block, "begin");
	m_begin_button->add_hotkey(t_key_event(k_key_enter));
	create_controls();
	set_controls();
	init(rect);
}

t_screen_point t_new_map_options_dialog::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return layer->get_rect().top_left();
}

i32 t_new_map_options_dialog::get_turn_duration() const
{
	return get_turn_time_limit(m_turn_duration_index);
}

extern t_external_string const k_text_computer_player("Computer.new_game");

void t_new_map_options_dialog::set_human(i32 player, bool human)
{
	t_player_setup& setup = m_player_setup[player];

	if (setup.is_human == human)
		return;

	t_player_setup_controls& controls = m_controls[player];

	setup.is_human = human;
	controls.name_window->enable(human);
	controls.human_checkbox->set_pressed(human);
	controls.color_up_button->enable(human && m_header->human_player_count > 1);
	controls.color_down_button->enable(human && m_header->human_player_count > 1);
	if (setup.is_human)
	{
		if (m_names.empty())
		{
			i32 count = 0;

			for (i32 i = 0; i < m_header->player_count; i++)
			{
				if (m_player_setup[i].is_human)
					count++;
			}
			setup.name = k_text_player.get() + format_string(" %i", count);
		}
		else
		{
			setup.name = m_names.back();
			m_names.pop_back();
		}
	}
	else
	{
		m_names.push_back(controls.name_window->get_text());
		setup.name = k_text_computer_player;
	}
	controls.name_window->set_text(setup.name);
}

void t_new_map_options_dialog::human_checkbox_click(t_button* button, i32 player)
{
	t_player_setup& setup = m_player_setup[player];

	if (button->is_pressed() == setup.is_human)
		return;

	t_player_setup_controls& controls = m_controls[player]; // Never read

	set_human(player, button->is_pressed());

	i32 i;

	for (i = 0; i < m_header->player_count; i++)
	{
		if (m_player_setup[i].is_human)
			return;
	}
	// One human player has to be left.
	for (i = 0; i < m_header->player_count; i++)
	{
		player = (player + 1) % m_header->player_count;
		if (m_header->can_be_human[m_player_setup[player].color])
			break;
	}
	set_human(player, true);
}

void t_new_map_options_dialog::set_color(i32 player, t_player_color color)
{
	i32 team_number = m_team_numbers[m_header->team[color]];

	m_player_setup[player].color = color;
	char const* keyword = k_player_color_keyword[color];

	m_controls[player].color_banner->set_frame(keyword);
	m_controls[player].team_banner->set_frame(k_player_color_keyword[color]);
	m_controls[player].team_number->set_frame(format_string("team_%d", team_number + 1));

	t_player_setup_controls& controls = m_controls[player];
	std::string              name;
	t_color_button_images*   images;
	t_bitmap_layer const*    layer;

	name = k_player_color_keyword[color];
	images = &controls.color_up_images;
	layer = m_arrow_bitmaps->find(name + "_up_released");
	images->released->set_bitmap(layer, false);
	layer = m_arrow_bitmaps->find(name + "_up_pressed");
	images->pressed->set_bitmap(layer, false);
	layer = m_arrow_bitmaps->find(name + "_up_highlighted");
	images->highlighted->set_bitmap(layer, false);
	images = &controls.color_down_images;
	layer = m_arrow_bitmaps->find(name + "_down_released");
	images->released->set_bitmap(layer, false);
	layer = m_arrow_bitmaps->find(name + "_down_pressed");
	images->pressed->set_bitmap(layer, false);
	layer = m_arrow_bitmaps->find(name + "_down_highlighted");
	images->highlighted->set_bitmap(layer, false);
}

static t_external_string const k_text_random_alignment("new_map_random_alignment.misc");

void t_new_map_options_dialog::set_alignment(i32 player, t_town_type alignment)
{
	std::string            name;
	t_bitmap_group_window* banner = m_controls[player].alignment_banner;

	if (alignment == k_town_none)
	{
		banner->set_frame("random");
		name = k_text_random_alignment;
	}
	else
	{
		banner->set_frame(k_town_keyword[alignment]);
		name = get_alignment_name(alignment);
	}
	m_player_setup[player].alignment = alignment;
	banner->set_help_balloon_text(name);
	banner->set_right_click_text(name);
}

extern t_external_string const k_difficult_balloon_help[k_difficulty_count] = {
	t_external_string("new_map_difficulty_balloon_help_easy.misc"),
	t_external_string("new_map_difficulty_balloon_help_normal.misc"),
	t_external_string("new_map_difficulty_balloon_help_hard.misc"),
	t_external_string("new_map_difficulty_balloon_help_expert.misc"),
	t_external_string("new_map_difficulty_balloon_help_impossible.misc"),
};
extern t_external_string const k_difficulty_help[k_difficulty_count] = {
	t_external_string("new_map_difficulty_help_easy.misc"),
	t_external_string("new_map_difficulty_help_normal.misc"),
	t_external_string("new_map_difficulty_help_hard.misc"),
	t_external_string("new_map_difficulty_help_expert.misc"),
	t_external_string("new_map_difficulty_help_impossible.misc"),
};

void t_new_map_options_dialog::set_difficulty(t_difficulty difficulty)
{
	m_difficulty = difficulty;
	m_difficulty_icon->set_frame(k_difficulty_icon_names[m_difficulty]);
	m_difficulty_icon->set_help_balloon_text(k_difficult_balloon_help[difficulty]);
	m_difficulty_icon->set_right_click_text(k_difficulty_help[difficulty]);
	m_difficulty_text->set_text(k_difficult_balloon_help[difficulty]);
	if (m_difficulty == k_difficulty_novice)
		m_difficulty_left_button->enable(false);
	else
		m_difficulty_left_button->enable(true);
	if (m_difficulty == k_difficulty_champion)
		m_difficulty_right_button->enable(false);
	else
		m_difficulty_right_button->enable(true);
}

void t_new_map_options_dialog::options_increase_difficulty(t_button* button)
{
	enum_incr(m_difficulty);
	if (m_difficulty >= k_difficulty_count)
		m_difficulty = k_difficulty_champion;
	set_difficulty(m_difficulty);
}

void t_new_map_options_dialog::options_decrease_difficulty(t_button* button)
{
	enum_decr(m_difficulty);
	if (m_difficulty < k_difficulty_novice)
		m_difficulty = k_difficulty_novice;
	set_difficulty(m_difficulty);
}

void t_new_map_options_dialog::change_alignment(t_button* button, i32 player, i32 change)
{
	t_player_setup& setup = m_player_setup[player];
	t_player_color  color = setup.color;
	t_town_type     alignment = setup.alignment;

	do
	{
		alignment = static_cast<t_town_type>(alignment + change);
		if (alignment >= k_town_type_count)
			alignment = k_town_none;
		if (alignment < k_town_none)
			alignment = k_town_might;
	} while (alignment != k_town_none && alignment != setup.alignment && !m_header->alignments[color][alignment]);
	set_alignment(player, alignment);
}

// The two players exchange their colors, and with them the alignments.
//
// Retail bug: the arrows for the alignment do not go along. set_controls() makes them gray
// in the line of a color that has only one alignment, and there they stay gray, also when
// the player now has a color with a choice. The line that gets the color with one
// alignment keeps arrows that work.
void t_new_map_options_dialog::change_color(t_button* button, i32 player, i32 change)
{
	t_player_setup& setup = m_player_setup[player];
	i32             color = setup.color;
	i32             i;

	for (i = 0; i < k_max_players; i++)
	{
		color = (color + change + k_max_players) % k_max_players;
		if (m_header->can_be_human[color])
			break;
	}
	for (i = 0; i < m_header->player_count; i++)
	{
		if (m_player_setup[i].color == color)
			break;
	}

	t_town_type alignment = m_player_setup[i].alignment;

	set_color(i, setup.color);
	set_alignment(i, setup.alignment);
	set_color(player, static_cast<t_player_color>(color));
	set_alignment(player, alignment);
#if HOMM4_FIX_BUGS
	// The arrows of the alignment go with the color, as set_controls() set them.
	bool has_choice = m_header->alignments[m_player_setup[i].color].count() != 1;

	m_controls[i].alignment_down_button->enable(has_choice);
	m_controls[i].alignment_up_button->enable(has_choice);
	has_choice = m_header->alignments[color].count() != 1;
	m_controls[player].alignment_down_button->enable(has_choice);
	m_controls[player].alignment_up_button->enable(has_choice);
#endif
}

// Retail bug: these loops look at the gray of no player too, and so behind the arrays.
static bool has_human_members(t_map_header const& header, i32 team)
{
#if HOMM4_FIX_BUGS
	for (t_player_color color = k_player_red; color < k_player_gray; enum_incr(color))
#else
	for (t_player_color color = k_player_red; color < k_player_color_count; enum_incr(color))
#endif
	{
		if (header.is_present[color] && header.can_be_human[color] && header.team[color] == team)
			return true;
	}
	return false;
}

static t_player_color get_first_color(t_map_header const& header, i32 team)
{
	t_player_color color;

#if HOMM4_FIX_BUGS
	for (color = k_player_red; color < k_player_gray; enum_incr(color))
#else
	for (color = k_player_red; color < k_player_color_count; enum_incr(color))
#endif
	{
		if (header.is_present[color] && header.team[color] == team)
			return color;
	}
	return color;
}

namespace
{

// Teams that a human can play in stand in front, and in a team the colors of the humans.
class t_compare_setups
{
public:
	t_compare_setups(t_map_header const& header)
		: m_header(header)
	{
	}

	bool operator()(t_player_setup const& left, t_player_setup const& right) const;

private:
	t_map_header const& m_header;
};

bool t_compare_setups::operator()(t_player_setup const& left, t_player_setup const& right) const
{
	t_player_color left_color = left.color;
	t_player_color right_color = right.color;
	i32            left_team = m_header.team[left_color];
	i32            right_team = m_header.team[right_color];

	if (left_team != right_team)
	{
		if (!has_human_members(m_header, left_team))
		{
			if (has_human_members(m_header, right_team))
				return false;
		}
		else if (!has_human_members(m_header, right_team))
			return true;
		return get_first_color(m_header, left_team) < get_first_color(m_header, right_team);
	}
	if (m_header.can_be_human[left_color] && !m_header.can_be_human[right_color])
		return true;
	if (!m_header.can_be_human[left_color] && m_header.can_be_human[right_color])
		return false;
	return left_color < right_color;
}

} // namespace

static t_external_string const k_text_win_condition("new_map_win_condition.misc");
static t_external_string const k_text_loss_condition("new_map_loss_condition.misc");

// Gives each color of the map a line, in the order of t_compare_setups, and numbers the teams in
// that order. Only one name is there at first, so the first color that a human can play gets the
// human, and the computer plays the others.
void t_new_map_options_dialog::set_controls()
{
	std::string text;

	m_description_text->set_text(m_header->description);
	text = k_text_loss_condition;
	text += m_header->loss_condition;
	text += "\n\n";
	text += k_text_win_condition;
	text += m_header->victory_condition;
	m_condition_text->set_text(text);

	i32            count = 0;
	i32            i;
	t_player_color color;

	for (color = k_player_red; color < k_max_players; enum_incr(color))
	{
		if (!m_header->is_present[color])
			continue;
		m_player_setup[count++].color = color;
	}
	std::sort(m_player_setup, m_player_setup + count, t_compare_setups(*m_header));

	i32 team_count = 0;

	for (i = 0; i < k_max_players; i++)
		m_team_numbers[i] = k_no_team_number;
	for (i = 0; i < count; i++)
	{
		color = m_player_setup[i].color;

		i32 team = m_header->team[color];

		if (m_team_numbers[team] < 0)
			m_team_numbers[team] = team_count++;
	}
	for (i = 0; i < count; i++)
	{
		t_player_setup&          setup = m_player_setup[i];
		t_player_setup_controls& controls = m_controls[i];

		color = setup.color;
		set_color(i, color);
		setup.alignment = k_town_none;
		if (m_header->can_be_human[color] && !m_names.empty())
		{
			setup.is_human = true;
			if (!m_names.empty())
			{
				setup.name = m_names.back();
				m_names.pop_back();
			}
			else // Unreachable: the condition above asks for a name too
				setup.name = k_text_player.get() + format_string(" %i", i);
		}
		else
		{
			setup.is_human = false;
			setup.name = k_text_computer_player;
		}

		if (m_header->alignments[color].count() == 1)
		{
			for (setup.alignment = k_town_life; setup.alignment < k_town_type_count; enum_incr(setup.alignment))
			{
				if (m_header->alignments[color][setup.alignment])
					break;
			}
			controls.alignment_down_button->enable(false);
			controls.alignment_up_button->enable(false);
		}
		controls.name_window->set_text(setup.name);
		controls.name_window->enable(setup.is_human);
		controls.color_down_button->enable(setup.is_human && m_header->human_player_count > 1);
		controls.color_up_button->enable(setup.is_human && m_header->human_player_count > 1);
		controls.human_checkbox->set_pressed(setup.is_human);
		controls.human_checkbox->enable(m_header->can_be_human[color]);
		controls.human_checkbox->set_visible(m_header->can_be_human[color]);
		controls.window->set_visible(true);
		set_alignment(i, setup.alignment);
	}
	while (i < k_max_players)
	{
		m_player_setup[i].is_human = false;
		m_controls[i].window->set_visible(false);
		i++;
	}
}

void t_new_map_options_dialog::begin(t_button* button)
{
	for (i32 i = 0; i < k_max_players; i++)
		m_player_setup[i].name = m_controls[i].name_window->get_text();
	set_guard_move_preference(m_guards_move);
	m_modal_result = k_result_begin;
	close();
}

void t_new_map_options_dialog::cancel(t_button* button)
{
	m_modal_result = k_result_cancel;
	close();
}

void t_new_map_options_dialog::guard_clicked(t_button* button)
{
	t_help_block const& help_block = get_help_block("shared");

	m_guards_move = button->is_pressed();
	if (m_guards_move)
	{
		m_guard_text->set_text(k_text_guards_move);
		set_help(button, help_block, "guards_pressed");
	}
	else
	{
		m_guard_text->set_text(k_text_guards_dont_move);
		set_help(button, help_block, "guards_released");
	}
}

static t_external_string const k_text_name("Name.new_game");
static t_external_string const k_text_human("Human.new_game"); // Unused
static t_external_string const k_text_color("Color.new_game");
static t_external_string const k_text_team("new_map_team.misc");
static t_external_string const k_text_difficulty("new_map_difficulty.misc");
static t_external_string const k_text_alignment("Alignment.new_game");

static t_button* create_color_button(t_screen_point origin, t_window* parent, std::string name,
                                     t_cached_ptr<t_bitmap_group> bitmaps, t_color_button_images* images)
{
	t_screen_point        point;
	t_screen_point        image_origin;
	t_screen_point        offset; // Unused
	t_bitmap_layer const* released = bitmaps->find(name + "_released");
	t_bitmap_layer const* pressed = bitmaps->find(name + "_pressed");
	t_bitmap_layer const* highlighted = bitmaps->find(name + "_highlighted");
	t_bitmap_layer const* disabled = bitmaps->find(name + "_disabled");

	image_origin = released->get_rect().top_left();
	point = image_origin + origin;

	t_button* button = new t_button(point, parent);

	images->released = new t_bitmap_layer_window(released, -image_origin, button);
	images->pressed = new t_bitmap_layer_window(pressed, -image_origin, button);
	images->highlighted = new t_bitmap_layer_window(highlighted, -image_origin, button);
	images->disabled = new t_bitmap_layer_window(disabled, -image_origin, button);
	button->set_released_image(images->released);
	button->set_pressed_image(images->pressed);
	button->set_highlighted_image(images->highlighted);
	button->set_disabled_image(images->disabled);
	return button;
}

// The line of a player has a box to tick for a human, the name, a flag in the color of
// the player with the sign of the alignment on it, arrows to change both, and the flag of
// the team with its number.
//
// Ours, not proven: the two texts with set_justification, for any of the four titles would do,
// and that player_box and background are both t_window (one of them would do).
void t_new_map_options_dialog::create_controls()
{
	t_screen_point          origin = -m_background->get_screen_rect().top_left();
	t_help_block const&     shared_help_block = get_help_block("shared");
	t_help_block const&     file_help_block = get_help_block("file_open");
	t_counted_ptr<t_window> player_window; // Unused: the game constructs it
	t_screen_rect           rect;
	t_screen_point          point; // stays at 0, 0
	t_text_window*          text_window;
	t_bitmap_layer const*   layer;
	t_window*               window; // the parent keeps it
	t_toggle_button*        guard_toggle;

	rect = m_bitmaps->find("name_title")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_name, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal();
	rect = m_bitmaps->find("team_title")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_team, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal();
	rect = m_bitmaps->find("alignment_title")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_alignment,
                                 t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal();
	rect = m_bitmaps->find("color_title")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_color, t_pixel_24(0, 0, 0));
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	text_window->set_center_horizontal();
	rect = m_bitmaps->find("difficulty_text")->get_rect() + origin;
	m_difficulty_text = new t_text_window(get_font(rect.height() / 2), rect, m_background.get(), k_text_difficulty,
                                       t_pixel_24(0, 0, 0));
	m_difficulty_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_difficulty_text->set_justification(k_justify_center);
	m_difficulty_text->set_center_vertical();
	rect = m_bitmaps->find("map_description")->get_rect() + origin;
	m_description_text = new t_text_window(get_font(18), rect, m_background.get(), "", t_pixel_24(0, 0, 0));
	m_description_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	rect = m_bitmaps->find("victory_loss_condition")->get_rect() + origin;
	m_condition_text = new t_text_window(get_font(18), rect, m_background.get(), "", t_pixel_24(0, 0, 0));
	m_condition_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));

	std::string name;
	std::string text; // Unused: the game constructs it

	m_turn_duration_index = k_turn_duration_unlimited;

	t_screen_point player_box_point;

	layer = m_bitmaps->find("player_box_top");
	window = new t_bitmap_layer_window(layer, origin, m_background.get());
	layer = m_bitmaps->find("player_difficulty_box");
	m_difficulty_box = new t_bitmap_layer_window(layer, origin, m_background.get());
	player_box_point = m_bitmaps->find("player_difficulty")->get_rect().top_left() - layer->get_rect().top_left();

	t_cached_ptr<t_bitmap_group> difficulty_icons = g_difficulty_60_icons.get();

	m_difficulty_icon = new t_bitmap_group_window(difficulty_icons, player_box_point, 0, m_difficulty_box.get());
	set_help(m_difficulty_icon, file_help_block, "player_difficulty");

	t_handler_1<t_button*> handler;

	m_guards_move = get_guard_move_preference();

	guard_toggle = new t_toggle_button(find_location("creature_guard_released"), m_background.get(), false);
	set_button_layers(guard_toggle, m_bitmaps, "creature_guard");
	guard_toggle->set_pressed(m_guards_move);
	if (m_guards_move)
		set_help(guard_toggle, shared_help_block, "guards_pressed");
	else
		set_help(guard_toggle, shared_help_block, "guards_released");
	handler = bound_handler(*this, &t_new_map_options_dialog::guard_clicked);
	guard_toggle->set_click_handler(handler);
	rect = m_bitmaps->find("creature_guard_text")->get_rect() + origin;
	m_guard_text = new t_text_window(get_font(rect.height() / 2), rect, m_background.get(), "", t_pixel_24(0, 0, 0));
	m_guard_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_guard_text->set_justification(k_justify_center);
	if (m_guards_move)
		m_guard_text->set_text(k_text_guards_move);
	else
		m_guard_text->set_text(k_text_guards_dont_move);

	t_help_block const& campaign_help_block = get_help_block("campaign");

	m_difficulty_left_button = create_button(m_bitmaps, "left", m_background.get(), -point);
	m_difficulty_left_button->set_click_handler(
		bound_handler(*this, &t_new_map_options_dialog::options_decrease_difficulty));
	set_help(m_difficulty_left_button.get(), campaign_help_block, "player_difficulty_left");
	m_difficulty_right_button = create_button(m_bitmaps, "right", m_background.get(), -point);
	m_difficulty_right_button->set_click_handler(
		bound_handler(*this, &t_new_map_options_dialog::options_increase_difficulty));
	set_help(m_difficulty_right_button.get(), campaign_help_block, "player_difficulty_right");

	t_screen_rect                name_rect;
	t_screen_rect                name_text_rect;        // Unused
	t_screen_rect                color_arrow_rect;
	t_screen_rect                checkbox_rect;
	t_screen_point               background_point;
	t_screen_rect                banner_rect;
	t_screen_rect                alignment_rect;
	t_screen_rect                alignment_banner_rect; // Unused
	t_screen_rect                team_rect;
	t_screen_rect                team_number_rect;      // Unused
	t_screen_rect                window_rect;
	t_screen_point               checkbox_point;        // Unused
	t_screen_point               player_point;
	t_screen_point               flag_point;            // Unused
	t_cached_ptr<t_bitmap_group> small_banner_bitmaps;
	t_cached_ptr<t_bitmap_group> large_banner_bitmaps;

	player_point = m_bitmaps->find("player_1")->get_rect().top_left() + origin;
	name_rect = m_bitmaps->find("player_name")->get_rect() - player_point + origin;
	checkbox_rect = m_bitmaps->find("human_checkbox")->get_rect() - player_point + origin;
	background_point = -player_point + origin;

	t_bitmap_layer const* player_background_layer = m_bitmaps->find("player_background");

	banner_rect = m_bitmaps->find("player_flag")->get_rect() - player_point + origin;
	color_arrow_rect = m_bitmaps->find("color_arrows")->get_rect() - player_point + origin;
	alignment_rect = m_bitmaps->find("alignment_arrows")->get_rect() - player_point + origin;
	team_rect = m_bitmaps->find("team_flag")->get_rect() - player_point + origin;
	small_banner_bitmaps = g_banners_38.get();
	large_banner_bitmaps = g_banners_55.get();
	m_arrow_bitmaps = k_arrow_bitmaps.get();
	for (i32 i = 0; i < k_max_players; i++)
	{
		t_player_setup_controls& controls = m_controls[i];

		name = format_string("player_%d", i + 1);
		rect = m_bitmaps->find(name)->get_rect(); // Never read
		window_rect = m_bitmaps->find(name)->get_rect() + origin;
		controls.window = new t_window(window_rect, k_invisible, m_background.get());
		controls.window->set_visible(false);
		controls.alignment_up_button
			= create_button(m_arrow_bitmaps, "alignment_up", controls.window, -alignment_rect.top_left());
		handler = add_2nd_argument(
			add_2nd_argument(bound_handler(*this, &t_new_map_options_dialog::change_alignment), i), -1);
		controls.alignment_up_button->set_click_handler(handler);
		set_help(controls.alignment_up_button, file_help_block, "alignment");
		controls.alignment_down_button
			= create_button(m_arrow_bitmaps, "alignment_down", controls.window, -alignment_rect.top_left());
		handler
			= add_2nd_argument(add_2nd_argument(bound_handler(*this, &t_new_map_options_dialog::change_alignment), i), 1);
		controls.alignment_down_button->set_click_handler(handler);
		set_help(controls.alignment_down_button, file_help_block, "alignment");
		controls.color_banner
			= new t_bitmap_group_window(small_banner_bitmaps, banner_rect.top_left(), 0, controls.window);
		set_help(controls.color_banner, file_help_block, "player_color_banner");
		controls.alignment_banner
			= new t_bitmap_group_window(small_banner_bitmaps, t_screen_point(0, 0), 0, controls.color_banner);
		set_help(controls.alignment_banner, file_help_block, "alignment_banner");
		handler
			= add_2nd_argument(add_2nd_argument(bound_handler(*this, &t_new_map_options_dialog::change_color), i), -1);
		controls.color_up_button = create_color_button(color_arrow_rect.top_left(), controls.window, "purple_up",
                                                 m_arrow_bitmaps, &controls.color_up_images);
		controls.color_up_button->set_click_handler(handler);
		set_help(controls.color_up_button, file_help_block, "player_color");
		handler = add_2nd_argument(add_2nd_argument(bound_handler(*this, &t_new_map_options_dialog::change_color), i), 1);
		controls.color_down_button = create_color_button(color_arrow_rect.top_left(), controls.window, "purple_down",
                                                   m_arrow_bitmaps, &controls.color_down_images);
		controls.color_down_button->set_click_handler(handler);
		set_help(controls.color_down_button, file_help_block, "player_color");
		controls.team_banner = new t_bitmap_group_window(small_banner_bitmaps, team_rect.top_left(), 0, controls.window);
		controls.team_number
			= new t_bitmap_group_window(small_banner_bitmaps, t_screen_point(0, 0), 0, controls.team_banner);
		set_help(controls.team_banner, file_help_block, "team_id");
		controls.background = new t_bitmap_layer_window(player_background_layer, background_point, controls.window);
		controls.name_window = new t_text_edit_window(get_font(name_rect.height()), name_rect, controls.window, "",
                                                t_pixel_24(0, 0, 0));
		controls.name_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		set_help(controls.name_window, file_help_block, "player_name");
		controls.human_checkbox
			= new t_toggle_button(g_checkbox.get(), checkbox_rect.top_left(), controls.window, false, "");
		handler = add_2nd_argument(bound_handler(*this, &t_new_map_options_dialog::human_checkbox_click), i);
		controls.human_checkbox->set_click_handler(handler);
		player_box_point.y += window_rect.height(); // Never read
	}
	set_difficulty(m_difficulty);
}
