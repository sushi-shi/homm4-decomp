#include "precompiled.h"

#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "campaign_file_header.h"
#include "enum_operators.h"
#include "external_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_code.h"
#include "main_menu.h"
#include "map_header.h"
#include "minimum_maximum.h"
#include "music.h"
#include "new_map_dialog.h"
#include "new_map_options_dialog.h"
#include "options.h"
#include "owned_ptr.h"
#include "scenario_cut_scene_id.h"
#include "sound_cache.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"
#include "toggle_button.h"
// Chosen for the match, not proven: the place of the own header. The debug build completes the
// classes of it behind `t_sound`, so it was read behind sound.h; the end of the list is the
// plainest such place.
#include "dialog_campaign.h"

namespace
{

DATA_AT(0x00ab82e8)
int g_old_music_volume = k_loudest; // before the dialog has made the music quieter

DATA_AT(0x00a659fc)
char const* k_map_size_keywords[] = {"small_map", "medium_map", "large_map", "extra_large_map"};
DATA_AT(0x00a65a0c)
char const* k_map_size_icon_names[] = {"small", "medium", "large", "x_large"};

} // namespace

DATA_AT(0x00ab82d8)
static t_bitmap_group_cache g_campaign_bitmaps("dialog.campaign");
DATA_AT(0x00ab82d0)
static t_bitmap_group_cache k_epilogue_bitmaps("dialog.campaign_epilogue");
DATA_AT(0x00ab82c8)
static t_bitmap_group_cache g_difficulty_icons("icons.difficulty_60");
DATA_AT(0x00ab82c0)
static t_bitmap_group_cache g_map_size_icons("icons.map_size");
DATA_AT(0x00ab82a8)
extern t_external_string const k_text_guards_move("guards_move.shared");
DATA_AT(0x00ab8290)
extern t_external_string const k_text_guards_dont_move("guards_dont_move.shared");

static int const k_label_font_size = 16;
static int const k_voice_text_font_size = 28;

namespace
{

VA(0x00677f90, 0x1c3)
t_bitmap_group_cache& get_cache(t_scenario_cut_scene_image_id id)
{
	static t_owned_ptr<t_bitmap_group_cache> caches[k_scenario_cut_scene_image_count];

	if (caches[id].get() == NULL)
	{
		std::string name;

		name = "campaign_splashscreens.426x340.";
		name += get_resource_name(id);
		caches[id].reset(new t_bitmap_group_cache(name));
	}
	return *caches[id];
}

} // namespace

VA(0x00678180, 0x1bd)
t_scenario_dialog::t_scenario_dialog(t_window* parent, t_counted_ptr<t_campaign_file_header> header, int scenario,
                                     bool is_prologue, t_adventure_map* map)
	: t_window(k_invisible, parent), m_map(map), m_difficulty(k_difficulty_intermediate), m_file_header(header),
	  m_guards_can_move(true), m_scenario(scenario), m_parent_window(parent), m_is_pause_pressed(false),
	  m_is_paused(false), m_is_prologue(is_prologue)
{
	m_voice_text = NULL;
	m_voice_over = NULL;
	initialize();
}

VA(0x00678590, 0x184)
void t_scenario_dialog::set_difficulty(t_difficulty difficulty)
{
	m_player_difficulty_icon->set_frame(k_difficulty_icon_names[difficulty]);
	m_player_difficulty_icon->set_help_balloon_text(k_difficult_balloon_help[difficulty]);
	m_player_difficulty_icon->set_right_click_text(k_difficulty_help[difficulty]);
	m_difficulty_text->set_text(k_difficult_balloon_help[difficulty]);
	if (m_difficulty_left_button.get() != NULL)
	{
		if (m_difficulty == k_difficulty_novice)
			m_difficulty_left_button->enable(false);
		else
			m_difficulty_left_button->enable(true);
	}
	if (m_difficulty_right_button.get() != NULL)
	{
		if (m_difficulty == k_difficulty_champion)
			m_difficulty_right_button->enable(false);
		else
			m_difficulty_right_button->enable(true);
	}
}

VA(0x00678720, 0x733)
t_toggle_button* t_scenario_dialog::add_tab(char const* name, std::string const& text, std::string const& help_name,
                                            bool pressed)
{
	t_screen_rect         rect;
	std::string           base_name = name;
	t_screen_point        origin;
	t_help_block const&   help = get_help_block("campaign");
	t_bitmap_layer const* layer = m_bitmaps->find((base_name + "_pressed").c_str());

	if (layer == NULL)
		return NULL;
	rect = layer->get_rect();
	origin = rect.top_left();
	rect -= origin;
	rect.top = 14;

	t_toggle_button*     button = new t_toggle_button(origin, this, true);
	t_cached_ptr<t_font> font = get_font(rect.height() - 10);
	t_window*            image = new t_bitmap_layer_window(layer, -origin, button);
	t_text_window*       text_window
		= new t_text_window(font, rect, image, text.c_str(), t_pixel_24(0, 0, 0));

	text_window->set_center_horizontal();
	text_window->set_center_vertical();
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	button->set_pressed_image(image);
	image = new t_bitmap_layer_window(m_bitmaps->find((base_name + "_released").c_str()), -origin, button);
	text_window = new t_text_window(font, rect, image, text.c_str(), t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	button->set_released_image(image);
	button->set_pressed(pressed);
	set_help(button, help, help_name.c_str());
	return button;
}

VA(0x00678e60, 0xca)
void t_scenario_dialog::add_tab(char const* name, std::string const& text, std::string const& help_name,
                                void (t_scenario_dialog::*handler)(t_button*), bool pressed)
{
	t_toggle_button* button = add_tab(name, text, help_name, pressed);

	if (button == NULL)
		return;
	button->set_click_handler(bound_handler(*this, handler));
	m_tabs.add(button);
}

// The size is that of the font, or the number of lines that have to fit into the layer.
VA(0x00678f30, 0x28e)
t_text_window* t_scenario_dialog::add_text(std::string const& text, std::string const& layer_name, int size,
                                           bool size_is_height, bool centered, t_window* const parent)
{
	t_screen_rect         rect;
	t_cached_ptr<t_font>  font;
	t_bitmap_layer const* layer = m_bitmaps->find(layer_name);

	if (layer == NULL)
		return NULL;
	rect = layer->get_rect();
	if (size_is_height)
		font = get_font(size);
	else
		font = get_font(rect.height() / size);

	t_window* text_parent;

	if (parent == NULL)
		text_parent = this;
	else
		text_parent = parent;

	t_text_window* window = new t_text_window(font, rect, text_parent, text, t_pixel_24(0, 0, 0));

	if (centered)
		window->set_justification(k_justify_center);
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x006791c0, 0x36)
void t_scenario_dialog::begin_clicked(t_button* button)
{
	set_music_volume(g_old_music_volume);
	if (m_voice_over)
		m_voice_over->fade_out(true);
	close();
	m_modal_result = k_result_begin;
}

VA(0x00679200, 0x2f)
void t_scenario_dialog::cancel_clicked(t_button* button)
{
	set_music_volume(g_old_music_volume);
	if (m_voice_over)
		m_voice_over->fade_out(true);
	close();
}

VA(0x00679230, 0xd4)
t_screen_point t_scenario_dialog::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return layer->get_rect().top_left();
}

DATA_AT(0x00ab8150)
static t_external_string const k_text_begin("begin");
DATA_AT(0x00ab8138)
static t_external_string const k_text_play_map("play_map"); // Dead in retail (never used)

VA(0x00679530, 0x92d)
void t_scenario_dialog::create_buttons()
{
	t_screen_point      origin(0, 0);
	t_screen_rect       rect; // Dead in retail (never used)
	t_help_block const& shared_help = get_help_block("shared");
	t_help_block const& help = get_help_block("campaign");
	t_button*           button;
	t_toggle_button*    pause_button;

	if (m_is_prologue)
	{
		button = new t_button(g_large_button.get(), find_location("back"), this, k_text_cancel);
		button->set_click_handler(bound_handler(*this, &t_scenario_dialog::cancel_clicked));
		button->add_hotkey(t_key_event(k_key_escape));
		set_help(button, shared_help, "cancel");
		button = new t_button(g_large_button.get(), find_location("begin"), this, k_text_begin);
		button->set_click_handler(bound_handler(*this, &t_scenario_dialog::begin_clicked));
		button->add_hotkey(t_key_event(k_key_enter));
		set_help(button, help, "begin");
	}
	else
	{
		button = new t_button(g_large_button.get(), find_location("next"), this, k_text_next);
		button->set_click_handler(bound_handler(*this, &t_scenario_dialog::cancel_clicked));
		button->add_hotkey(t_key_event(k_key_enter));
		set_help(button, shared_help, "next");
	}
	button = create_button(m_bitmaps, "replay", this, origin);
	button->set_click_handler(bound_handler(*this, &t_scenario_dialog::replay_clicked));
	set_help(button, help, "replay_button");
	pause_button = new t_toggle_button(find_location("pause_released"), this, false);
	set_button_layers(pause_button, m_bitmaps, "pause");
	pause_button->set_click_handler(bound_handler(*this, &t_scenario_dialog::pause_clicked));
	pause_button->set_double_click_handler(bound_handler(*this, &t_scenario_dialog::pause_clicked));
	set_help(pause_button, help, "pause_button");
}

// Retail bug: from the second scenario on the button for the guards cannot be pressed, but it shows
// the preference for new games. The campaign goes on with what it began with, which can differ.
VA(0x00679e60, 0xcbd)
void t_scenario_dialog::create_icons()
{
	t_screen_point                point(0, 0);
	t_screen_rect                 rect;
	t_help_block const&           help = get_help_block("campaign");
	t_help_block const&           shared_help = get_help_block("shared");
	t_map_header const&           map_header = m_file_header->get_map_header(m_scenario);
	t_bitmap_layer const*         layer;
	t_window*                     window;
	t_screen_point                origin = -m_background->get_screen_rect().top_left(); // Dead in retail (never read)
	t_scenario_cut_scene_image_id image_id;

	if (m_is_prologue)
		image_id = map_header.prologue.get_image_id();
	else
		image_id = map_header.epilogue.get_image_id();
	if (image_id >= 0 && image_id < k_scenario_cut_scene_image_count && is_available(image_id))
	{
		m_picture_bitmaps = get_cache(image_id).get();
		rect = m_bitmaps->find("picture")->get_rect();
		layer = m_picture_bitmaps->find("frame 001");
		window = new t_bitmap_layer_window(layer, rect.top_left(), this);
	}
	layer = m_bitmaps->find("picture_frame");
	if (layer)
		window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("title_background");
	if (layer)
		window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("win_loss_box");
	if (layer)
		window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("carryover_box");
	if (layer)
		window = new t_bitmap_layer_window(layer, point, this);
	layer = m_bitmaps->find("player_difficulty_box");
	if (layer)
	{
		m_player_difficulty_box = new t_bitmap_layer_window(layer, point, m_background);
		point = m_bitmaps->find("player_difficulty")->get_rect().top_left() - layer->get_rect().top_left();
		m_player_difficulty_icon = new t_bitmap_group_window(m_difficulty_icons, point, 0, m_player_difficulty_box);
		set_help(m_player_difficulty_icon, help, "player_difficulty");
	}
	if (m_is_prologue)
	{
		t_handler_1<t_button*> handler;

		m_guards_can_move = get_guard_move_preference();

		t_toggle_button* button = new t_toggle_button(find_location("creature_guard_released"), this, false);

		set_button_layers(button, m_bitmaps, "creature_guard");
		button->set_pressed(m_guards_can_move);
		if (m_guards_can_move)
			set_help(button, shared_help, "guards_pressed");
		else
			set_help(button, shared_help, "guards_released");
		handler = bound_handler(*this, &t_scenario_dialog::guard_clicked);
		button->set_click_handler(handler);
		if (m_scenario != 0)
			button->enable(false);

		int size;

		if (map_header.size <= k_small_map_size)
			size = k_map_size_small;
		else if (map_header.size <= k_medium_map_size)
			size = k_map_size_medium;
		else if (map_header.size <= k_large_map_size)
			size = k_map_size_large;
		else
			size = k_map_size_extra_large;
		point = m_bitmaps->find("map_size")->get_rect().top_left();
		layer = m_map_size_icons->find(k_map_size_icon_names[size]);
		window = new t_bitmap_layer_window(layer, point, this);
		set_help(window, help, k_map_size_keywords[size]);
	}
}

VA(0x0067ab20, 0x8e2)
void t_scenario_dialog::create_text()
{
	t_screen_point origin(0, 0);
	t_screen_rect  rect;
	std::string    title;
	std::string    text;

	t_bitmap_layer const* layer;
	t_text_window*        text_window;

	t_map_header const& map_header = m_file_header->get_map_header(m_scenario);

	title = map_header.name;
	if (m_is_prologue)
		text = map_header.prologue.get_text();
	else
		text = map_header.epilogue.get_text();
	if (!title.empty())
	{
		layer = m_bitmaps->find("title");
		rect = layer->get_rect();
		text_window = new t_text_window(get_font(rect.height()), rect, this, title, t_pixel_24(0, 0, 0));
		text_window->set_center_horizontal();
		text_window->set_center_vertical();
		text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	}
	if (!text.empty())
	{
		int time;

		layer = m_bitmaps->find("voice_text");
		rect = layer->get_rect();
		if (m_has_voice_over)
			time = m_voice_over_time * 1000;
		else
			time = text.size() * 100; // a tenth of a second for each character
		m_voice_text = new t_scrolling_text_window(get_font(k_voice_text_font_size), rect, this, text,
		                                           t_pixel_24(0, 0, 0), time);
		m_voice_text->set_scroll_position(20);
	}
	if (m_is_prologue)
	{
		rect = m_bitmaps->find("creature_guard_text")->get_rect() + origin;
		m_guards_text = new t_text_window(get_font(rect.height() / 2), rect, m_background, "", t_pixel_24(0, 0, 0));
		m_guards_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		m_guards_text->set_center_horizontal();
		if (m_guards_can_move)
			m_guards_text->set_text(k_text_guards_move);
		else
			m_guards_text->set_text(k_text_guards_dont_move);
		rect = m_bitmaps->find("player_difficulty_text")->get_rect() + origin;
		m_difficulty_text = new t_text_window(get_font(rect.height() / 2), rect, m_background, "", t_pixel_24(0, 0, 0));
		m_difficulty_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		m_difficulty_text->set_center_horizontal();
		set_difficulty(m_difficulty);
	}
}

DATA_AT(0x00ab8120)
static t_external_string const k_text_campaign_info("campaign_info.campaign");
DATA_AT(0x00ab8108)
static t_external_string const k_text_scenario_info("scenario_info.campaign");
DATA_AT(0x00ab80f0)
static t_external_string const k_text_scenario_details("scenario_details.campaign");

// Retail bug: set_music_volume writes the quieter music into the configuration too. If the game
// ends while this window is open, the music stays quieter at the next start.
VA(0x0067b740, 0x48f)
void t_scenario_dialog::initialize()
{
	t_map_header const& map_header = m_file_header->get_map_header(m_scenario); // Dead in retail (never read)

	if (m_scenario > 0 && m_map != NULL)
		m_difficulty = m_map->get_player_difficulty();
	g_old_music_volume = get_music_volume();

	// The voice has to be heard: the music plays seven decibels below the sounds.
	int volume = get_sound_volume() - 700;

	if (volume < k_silent)
		volume = k_silent;
	set_music_volume(minimum(volume, g_old_music_volume));
	play_music(k_main_menu_music);
	init_voice_over();
	assert(m_file_header != NULL);
	if (m_is_prologue)
		m_bitmaps = g_campaign_bitmaps.get();
	else
		m_bitmaps = k_epilogue_bitmaps.get();
	if (m_is_prologue)
	{
		m_difficulty_icons = g_difficulty_icons.get();
		m_map_size_icons = g_map_size_icons.get();
	}
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this);
	m_background->set_drop_shadow(true);

	t_screen_rect rect = m_bitmaps->get_rect();

	rect += t_screen_point((get_parent()->get_width() - rect.width()) / 2, (get_parent()->get_height() - rect.height()) / 2);
	init(rect);
	if (m_is_prologue)
	{
		add_tab("tab_2", k_text_scenario_info, "scenario_info_tab", &t_scenario_dialog::scenario_info_clicked, false);
		add_tab("tab_3", k_text_scenario_details, "scenario_details_tab", &t_scenario_dialog::scenario_details_clicked,
		        true);
	}
	create_icons();
	create_text();
	create_buttons();
	if (m_is_prologue)
	{
		create_scenario_info_controls();
		create_scenario_details_controls();
		m_scenario_info_window->set_visible(true);
		m_scenario_details_window->set_visible(false);
	}
}

DATA_AT(0x00ab80d8)
static t_external_string const k_text_win_condition("win_condition.campaign");
DATA_AT(0x00ab80c0)
static t_external_string const k_text_loss_condition("loss_condition.campaign");
DATA_AT(0x00ab80a8)
static t_external_string const k_text_map_difficulty("map_difficulty.campaign");
DATA_AT(0x00ab8090)
static t_external_string const k_text_carryover("carryover.campaign");

VA(0x0067c010, 0x447)
void t_scenario_dialog::create_scenario_details_controls()
{
	t_screen_point      origin(0, 0); // Dead in retail (never used)
	t_help_block const& help = get_help_block("campaign");
	t_map_header const& map_header = m_file_header->get_map_header(m_scenario);

	m_scenario_details_window = new t_window(get_client_rect(), k_invisible, this);

	std::string text;

	text = k_text_win_condition;

	text += ":   ";
	text += map_header.victory_condition;
	text += "\n";
	text += k_text_loss_condition;
	text += ":   ";
	text += map_header.loss_condition;
	text += "\n";
	text += k_text_map_difficulty;
	text += ":   ";
	text += k_difficult_balloon_help[map_header.difficulty].c_str();
	text += "\n";
	text += k_text_carryover;
	text += ":   ";
	text += map_header.carryover_description.c_str();
	add_text(text, "map_description", k_label_font_size, true, false, m_scenario_details_window);
}

VA(0x0067c460, 0x21d)
void t_scenario_dialog::create_scenario_info_controls()
{
	t_map_header const& map_header = m_file_header->get_map_header(m_scenario);

	m_scenario_info_window = new t_window(get_client_rect(), k_invisible, this);
	add_text(map_header.description.c_str(), "map_description", k_label_font_size, true, false,
	         m_scenario_info_window);
}

VA(0x0067c680, 0x2f)
void t_scenario_dialog::scenario_info_clicked(t_button* button)
{
	if (!button->is_pressed())
		return;
	m_scenario_info_window->set_visible(true);
	m_scenario_details_window->set_visible(false);
}

VA(0x0067c6b0, 0x2f)
void t_scenario_dialog::scenario_details_clicked(t_button* button)
{
	if (!button->is_pressed())
		return;
	m_scenario_info_window->set_visible(false);
	m_scenario_details_window->set_visible(true);
}

// Evidence: the debug build has this function and calls it in initialize(). In Complete it is
// written out there, which shows what it calls.
void t_scenario_dialog::init_voice_over()
{
	play_voice_over_sound();
}

// Retail bug: a scenario without a text has no window for it, so this button and the one that
// replays end the game there.
VA(0x0067c6e0, 0xb4)
void t_scenario_dialog::pause_clicked(t_button* button)
{
	m_is_pause_pressed = button->is_pressed();
	if (m_is_pause_pressed)
	{
		if (!m_is_paused)
		{
			if (m_voice_over)
				m_voice_over->stop(false);
			if (m_voice_text->is_active())
				m_voice_text->suspend_idle_processing();
			m_is_paused = true;
		}
		else
			button->set_pressed(true);
	}
	else
	{
		if (m_is_paused)
		{
			if (m_voice_over && !m_voice_over->is_playing())
				m_voice_over->play(k_loudest, false, false);
			if (!m_voice_text->is_active())
				m_voice_text->resume_idle_processing();
			m_is_paused = false;
		}
		else
			button->set_pressed(false);
	}
}

VA(0x0067c7a0, 0x61)
void t_scenario_dialog::replay_clicked(t_button* button)
{
	if (m_is_pause_pressed)
		return;
	m_voice_text->set_scroll_position(20);
	m_voice_text->set_elapsed_time(0);
	if (!m_voice_text->is_active())
		m_voice_text->resume_idle_processing();
	if (m_voice_over)
		m_voice_over->stop(true);
	play_voice_over_sound();
}

VA(0x0067c810, 0x26d)
void t_scenario_dialog::play_voice_over_sound()
{
	t_map_header const& map_header = m_file_header->get_map_header(m_scenario);

	if (m_voice_over)
		m_voice_over->stop(true);

	std::string                        name = "voice_over.";
	t_scenario_cut_scene_voice_over_id id;

	if (m_is_prologue)
		id = map_header.prologue.get_voice_over_id();
	else
		id = map_header.epilogue.get_voice_over_id();
	if (id >= 0 && id < k_scenario_cut_scene_voice_over_count && is_available(id))
	{
		name += get_resource_name(id);

		t_sound_cache cache;

		cache = t_sound_cache(name);

		t_cached_ptr<t_sound> sound = cache.get();

		if (sound->m_sound.get() != NULL)
			m_voice_over = sound->play(k_loudest);

		t_abstract_sound* abstract_sound = sound->m_sound.get();

		m_voice_over_time = static_cast<double>(abstract_sound->get_size())
			/ (abstract_sound->get_bits_per_sample() * abstract_sound->get_channels() * abstract_sound->get_samples_per_second() / 8);
		m_has_voice_over = true;
	}
	else
		m_has_voice_over = false;
}

VA(0x0067ca80, 0x214)
void t_scenario_dialog::guard_clicked(t_button* button)
{
	t_help_block const& shared_help = get_help_block("shared");

	m_guards_can_move = button->is_pressed();
	set_guard_move_preference(m_guards_can_move);
	if (m_guards_can_move)
	{
		m_guards_text->set_text(k_text_guards_move);
		set_help(button, shared_help, "guards_pressed");
	}
	else
	{
		m_guards_text->set_text(k_text_guards_dont_move);
		set_help(button, shared_help, "guards_released");
	}
}

VA(0x0067cca0, 0xb7)
t_multi_scenario_dialog::t_multi_scenario_dialog(t_window*                                            parent,
                                                 t_counted_ptr<t_multi_scenario_campaign_file_header> header,
                                                 int scenario, bool is_prologue, t_adventure_map* map)
	: t_scenario_dialog(parent, header, scenario, is_prologue, map), m_multi_header(header)
{
	initialize();
}

void t_multi_scenario_dialog::add_tab(char const* name, std::string const& text, std::string const& help_name,
                                      void (t_multi_scenario_dialog::*handler)(t_button*), bool pressed)
{
	t_toggle_button* button = t_scenario_dialog::add_tab(name, text, help_name, pressed);

	button->set_click_handler(bound_handler(*this, handler));
	m_tabs.add(button);
}

VA(0x0067cf80, 0x3c)
void t_multi_scenario_dialog::campaign_info_clicked(t_button* button)
{
	if (!button->is_pressed())
		return;
	m_campaign_info_window->set_visible(true);
	m_scenario_info_window->set_visible(false);
	m_scenario_details_window->set_visible(false);
}

VA(0x0067cfc0, 0x39c)
void t_multi_scenario_dialog::create_buttons()
{
	t_screen_point      origin(0, 0);
	t_screen_rect       rect; // Dead in retail (never used)
	t_help_block const& shared_help = get_help_block("shared"); // Dead in retail (never used)
	t_help_block const& help = get_help_block("campaign");

	if (m_is_prologue && m_scenario == 0)
	{
		m_difficulty_left_button = create_button(m_bitmaps, "left", this, origin);
		m_difficulty_left_button->set_click_handler(
			bound_handler(*this, &t_multi_scenario_dialog::player_difficulty_left_clicked));
		set_help(m_difficulty_left_button.get(), help, "player_difficulty_left");
		m_difficulty_right_button = create_button(m_bitmaps, "right", this, origin);
		m_difficulty_right_button->set_click_handler(
			bound_handler(*this, &t_multi_scenario_dialog::player_difficulty_right_clicked));
		set_help(m_difficulty_right_button.get(), help, "player_difficulty_right");
		set_difficulty(m_difficulty);
	}
}

VA(0x0067d360, 0x247)
void t_multi_scenario_dialog::create_campaign_info_controls()
{
	t_screen_point      origin(0, 0); // Dead in retail (never used)
	t_help_block const& help = get_help_block("campaign"); // Dead in retail (never used)
	t_map_header const& map_header = m_multi_header->get_map_header(m_scenario);

	m_campaign_info_window = new t_window(get_client_rect(), k_invisible, this);

	std::string text;

	text = m_multi_header->get_description();

	add_text(text, "map_description", k_label_font_size, true, false, m_campaign_info_window);
}

void t_multi_scenario_dialog::create_icons()
{
}

void t_multi_scenario_dialog::create_text()
{
}

VA(0x0067d5b0, 0x15f)
void t_multi_scenario_dialog::initialize()
{
	if (m_is_prologue)
		add_tab("tab_1", k_text_campaign_info, "campaign_info_tab", &t_multi_scenario_dialog::campaign_info_clicked,
		        false);
	create_icons();
	create_text();
	create_buttons();
	if (m_is_prologue)
	{
		create_campaign_info_controls();
		m_campaign_info_window->set_visible(false);
		m_scenario_info_window->set_visible(false);
		m_scenario_details_window->set_visible(true);
	}
}

VA(0x0067d710, 0x62)
void t_multi_scenario_dialog::player_difficulty_left_clicked(t_button* button)
{
	enum_decr(m_difficulty);
	if (m_difficulty < k_difficulty_novice)
		m_difficulty = k_difficulty_novice;
	set_difficulty(m_difficulty);
	if (m_map != NULL)
		m_map->set_player_difficulty(m_difficulty);
}

VA(0x0067d780, 0x63)
void t_multi_scenario_dialog::player_difficulty_right_clicked(t_button* button)
{
	enum_incr(m_difficulty);
	if (m_difficulty >= k_difficulty_count)
		m_difficulty = k_difficulty_champion;
	set_difficulty(m_difficulty);
	if (m_map != NULL)
		m_map->set_player_difficulty(m_difficulty);
}

VA(0x0067d7f0, 0x3c)
void t_multi_scenario_dialog::scenario_info_clicked(t_button* button)
{
	if (!button->is_pressed())
		return;
	m_campaign_info_window->set_visible(false);
	m_scenario_info_window->set_visible(true);
	m_scenario_details_window->set_visible(false);
}

VA(0x0067d830, 0x3c)
void t_multi_scenario_dialog::scenario_details_clicked(t_button* button)
{
	if (!button->is_pressed())
		return;
	m_campaign_info_window->set_visible(false);
	m_scenario_info_window->set_visible(false);
	m_scenario_details_window->set_visible(true);
}
