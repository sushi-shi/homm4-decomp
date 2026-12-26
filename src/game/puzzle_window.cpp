#include "precompiled.h"

#include "puzzle_window.h"

// FLAGGED FOR CLEANUP (accepted for 100%): nothing here needs this header. With it the type
// information and the adjustors of this file stand in the original's order.
#include "adventure_event_functions.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_treasure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "blacksmith_window.h"
#include "blended_bitmap_window.h"
#include "button_cache.h"
#include "enum_operators.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "idle_processor.h"
#include "interface_help.h"
#include "player.h"
#include "replace_keywords.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"

namespace
{
	DATA_AT(0x00ac1608)
	t_bitmap_group_cache k_puzzle_background_bitmaps("dialog.puzzle");
	DATA_AT(0x00ac15f0)
	t_external_string const k_text_puzzle_visit("puzzle_visit.misc");
	DATA_AT(0x00ac15d8)
	t_external_string const k_text_intro("puzzle_intro.misc");
	DATA_AT(0x00ac15c0)
	t_external_string const k_text_title("puzzle_title.misc");
	DATA_AT(0x00ac15a8)
	t_external_string const k_text_puzzle_obelisk("puzzle_obelisk.misc");
}

static int const k_piece_count = 30;

namespace
{
	class t_fader : public t_idle_processor
	{
	public:
		t_fader(t_puzzle_window* window);

		virtual void on_idle();

	protected:
		t_puzzle_window* m_window;
	}; // SIZE(t_fader, 0x20)

	t_fader::t_fader(t_puzzle_window* window)
		: t_idle_processor(0, 20)
	{
		m_window = window;
	}

	VA(0x007e90b0, 0x5c)
	void t_fader::on_idle()
	{
		m_window->on_idle();
	}
}

DATA_AT(0x00ac14e8)
static std::string const k_obelisk_color_keywords[k_obelisk_color_count] = {
	"gold", "red", "blue", "white", "black", "green", "purple", "orange", "yellow", "brown", "silver", "bronze"};

// There is a button for each color that the map has obelisks of. A window that opens without a
// color (-1, from the menu) shows no piece at first, only the introduction.
VA(0x007e9300, 0xe08)
t_puzzle_window::t_puzzle_window(t_window* parent, t_adventure_frame* frame, t_player* player, int color)
	: t_window(k_invisible, parent), t_adventure_frame_listener(frame)
{
	t_screen_rect         rect;
	t_bitmap_layer const* layer;
	t_window*             window;
	t_text_window*        text_window;
	t_button*             button;
	int                   i;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                   index;
	t_help_block const&   help = get_help_block("puzzle_map");

	m_player = player;
	m_map = frame->get_map();
	m_color = color;
	m_treasure_map = 0;
	m_alpha = 0;
	m_fader = new t_fader(this);

	t_screen_rect parent_rect;

	m_bitmaps = k_puzzle_background_bitmaps.get();
	parent_rect = get_parent()->get_client_rect();
	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);

	t_screen_point point(0, 0);

	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, point, this);

	rect = m_bitmaps->find("title")->get_rect();
	text_window = new t_text_window(get_font(18), rect, this, "", t_pixel_24(0, 0, 0));
	text_window->set_text(k_text_title);
	text_window->set_center_horizontal();

	t_help_block const& shared_help = get_help_block("shared");

	rect = m_bitmaps->find("close_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_puzzle_window::close_click));
	set_help(button, shared_help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	bool has_obelisks = false;

	for (t_obelisk_color button_color = k_obelisk_gold; button_color < k_obelisk_color_count; enum_incr(button_color))
	{
		if (m_map->get_required_obelisks(button_color) > 0)
		{
			button = create_blacksmith_button(k_obelisk_color_keywords[button_color], m_bitmaps, this);
			button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_puzzle_window::obelisk_clicked), button_color));
			button->set_help_balloon_text(k_text_puzzle_obelisk);
			set_help(button, help, k_obelisk_color_keywords[button_color]);
			has_obelisks = true;
		}
	}

	std::string text;

	if (has_obelisks)
		text = k_text_intro;
	else
		text = help.get_help("empty");
	rect = m_bitmaps->find("text")->get_rect();
	m_text_window = new t_text_window(get_font(18), rect, this, " ", t_pixel_24(0, 0, 0));
	m_text_window->set_text(text);

	std::string name;

	m_piece_bitmaps = k_puzzle_background_bitmaps.get();
	for (i = 0; i < k_piece_count; i++)
	{
		name = format_string("piece_%d", i + 1);
		layer = m_piece_bitmaps->find(name);
		window = new t_bitmap_layer_window(layer, point, this);
		window->set_visible(false);
		m_pieces.push_back(window);
	}
	obelisk_clicked(0, static_cast<t_obelisk_color>(color));
}

VA(0x007ea130, 0x188)
t_puzzle_window::~t_puzzle_window()
{
	delete m_fader;
}

void t_puzzle_window::reveal_picture(int count, int* order)
{
	for (int i = 0; i < m_pieces.size(); i++)
	{
		if (i < count)
			m_pieces[i]->set_visible(true);
		else
			m_pieces[i]->set_visible(false);
	}
}

// Shows the land around the artifact below the pieces, which then fade away in 15 steps (on_idle).
VA(0x007ea2c0, 0x2ef)
void t_puzzle_window::display_artifact_location()
{
	int i;

	if (m_color < 0 || m_color > k_obelisk_color_count)
		return;

	t_level_map_point_2d position = m_map->get_obelisk_artifact_position(static_cast<t_obelisk_color>(m_color));

	if (position.row == -1 && position.column == -1)
		return;

	t_bitmap_layer const* area = m_bitmaps->find("puzzle_area");
	t_screen_rect         rect = area->get_rect();

	m_treasure_map = new t_adventure_treasure_map(rect, m_frame, this, position);
	m_treasure_map->set_visible(true);
	m_treasure_map->center_view(position);
	m_treasure_map->enable_animation(false);

	std::string name;

	m_fading_pieces.clear();
	for (i = 0; i < k_piece_count; i++)
	{
		name = format_string("piece_%d", i + 1);

		t_bitmap_layer const*    layer = m_piece_bitmaps->find(name);
		t_blended_bitmap_window* window =
			new t_blended_bitmap_window(layer, -rect.top_left(), m_treasure_map, true, k_opaque_alpha);

		window->set_visible(true);
		window->set_alpha(k_opaque_alpha);
		m_fading_pieces.push_back(window);
	}
	m_alpha = k_opaque_alpha;
}

void t_puzzle_window::on_idle()
{
	int i;

	if (m_alpha > 0)
	{
		if (m_alpha == k_opaque_alpha)
			m_treasure_map->draw_grayscale();
		m_alpha--;
		for (i = 0; i < m_fading_pieces.size(); i++)
			m_fading_pieces[i]->set_alpha(m_alpha);
	}
}

// Uncovers as many of the 30 pieces as the player has seen of the obelisks that the color needs:
// 3 of 8 obelisks give 3 * 30 / 8 = 11 pieces.
//
// Retail bug: a map can ask for 0 obelisks of a color (t_obelisk_data). The first who visits one of
// them gets here, and the game ends with a division by 0.
//
// Retail bug: the test lets k_obelisk_color_count pass, one too many, and so does
// display_artifact_location. No caller gives it.
VA(0x007ea5b0, 0x389)
void t_puzzle_window::obelisk_clicked(t_button* button, t_obelisk_color color)
{
	if (color < 0 || color > k_obelisk_color_count)
		return;
	if (button != 0 && color == m_color)
		return;

	t_help_block const& help = get_help_block("puzzle_map"); // Dead in retail (never read)

	if (m_treasure_map != 0)
		m_treasure_map->close();
	m_alpha = 0;
	m_color = color;

	int         required = m_map->get_required_obelisks(color);
	int         visited = m_player->get_obelisk_count(color);
	int         visible = visited * k_piece_count / required;
	std::string text = replace_keywords(k_text_puzzle_visit, "%visited", format_string("%d", visited), "%required",
	                                    format_string("%d", required));

	m_text_window->set_text(text);
	if (visited >= m_map->get_required_obelisks(color))
		display_artifact_location();
	else
		reveal_picture(visible, 0);
}

VA(0x007ea940, 0x2b)
void t_puzzle_window::close_click(t_button* button)
{
	if (m_treasure_map != 0)
		m_treasure_map->close();
	m_alpha = 0;
	close();
}

VA(0x007ea970, 0x31)
void t_puzzle_window::close_dialog()
{
	if (is_open())
		close_click(0);
}
