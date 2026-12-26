#include "precompiled.h"

// Chosen for the match, not proven: the class is named here, in front of the header that uses it.
class t_scrolling_text_window;

#include "adventure_map.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "dialog_cinematic.h"
#include "font.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_size.h"

static int const k_line_height = 28;

DATA_AT(0x00ab8d90)
static t_bitmap_group_cache k_prologue_800("dialog.win_lose.prologue_800");
DATA_AT(0x00ab8d88)
static t_bitmap_group_cache k_prologue_1024("dialog.win_lose.prologue_1024");
DATA_AT(0x00ab8d80)
static t_bitmap_group_cache k_prologue_1280("dialog.win_lose.prologue_1280");
DATA_AT(0x00ab8d78)
static t_bitmap_group_cache k_gathering_storm_prologue_800("dialog.win_lose.gs_prologue_x800");
DATA_AT(0x00ab8d70)
static t_bitmap_group_cache k_gathering_storm_prologue_1024("dialog.win_lose.gs_prologue_x1024");
DATA_AT(0x00ab8d68)
static t_bitmap_group_cache k_gathering_storm_prologue_1280("dialog.win_lose.gs_prologue_x1280");
DATA_AT(0x00ab8d60)
static t_bitmap_group_cache k_logo_800("dialog.win_lose.logo_800");
DATA_AT(0x00ab8d58)
static t_bitmap_group_cache k_logo_1024("dialog.win_lose.logo_1024");
DATA_AT(0x00ab8d50)
static t_bitmap_group_cache k_logo_1280("dialog.win_lose.logo_1280");

VA(0x0069f8b0, 0x173)
t_cinematic_window::t_cinematic_window(t_window* parent)
	: t_window(parent->get_client_rect(), k_invisible, parent)
{
	m_bink_window = 0;
	m_input.reset(new t_override_input);

	t_handler handler = bound_handler(*this, &t_cinematic_window::cancel);

	m_input->set_input_handler(handler);
}

VA(0x0069fad0, 0x3b)
void t_cinematic_window::cancel()
{
	m_input.reset();
	close();
	m_modal_result = 0;
}

VA(0x0069fb10, 0x3d)
void t_cinematic_window::end(t_window* window)
{
	cancel();
	m_modal_result = 1;
}

VA(0x0069fb50, 0x8d6)
void t_cinematic_window::init_bink(t_window* parent, std::string name, std::string loop_name, std::string text,
                                   t_cinematic_frame frame, bool selects_sound_track, int sound_track)
{
	t_cached_ptr<t_bitmap_group> bitmaps;
	t_screen_rect                rect;
	t_screen_point               size; // Dead in retail (never used)
	t_screen_point               position(0, 0);
	t_bitmap_layer const*        layer;
	t_window*                    window; // the parent keeps each of them

	switch (parent->get_width())
	{
	case 800:
		switch (frame)
		{
		case k_cinematic_frame_prologue:
			bitmaps = k_prologue_800.get();
			break;
		case k_cinematic_frame_logo:
			bitmaps = k_logo_800.get();
			break;
		case k_cinematic_frame_gathering_storm:
			bitmaps = k_gathering_storm_prologue_800.get();
			break;
		}
		break;
	case 1024:
		switch (frame)
		{
		case k_cinematic_frame_prologue:
			bitmaps = k_prologue_1024.get();
			break;
		case k_cinematic_frame_logo:
			bitmaps = k_logo_1024.get();
			break;
		case k_cinematic_frame_gathering_storm:
			bitmaps = k_gathering_storm_prologue_1024.get();
			break;
		}
		break;
	case 1280:
		switch (frame)
		{
		case k_cinematic_frame_prologue:
			bitmaps = k_prologue_1280.get();
			break;
		case k_cinematic_frame_logo:
			bitmaps = k_logo_1280.get();
			break;
		case k_cinematic_frame_gathering_storm:
			bitmaps = k_gathering_storm_prologue_1280.get();
			break;
		}
		break;
	default:
		return;
	}
	layer = bitmaps->find("animation");
	m_bink_origin = layer->get_rect().top_left();
	m_bink_window
		= new t_bink_window(m_bink_origin, name, loop_name, parent, 100, !loop_name.empty(), selects_sound_track, sound_track);

	t_handler_1<t_window*> handler = bound_handler(*this, &t_cinematic_window::end);

	m_bink_window->set_end_handler(handler);
	layer = bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, position, this);
	layer = bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, position, this);
	if (!text.empty())
	{
		layer = bitmaps->find("voice_over");
		rect = layer->get_rect();

		int line_count = rect.height() / k_line_height;

		m_text_window = new t_scrolling_text_window(get_font(rect.height() / line_count), rect, this, text,
		                                            t_pixel_24(0, 0, 0), m_bink_window->get_bink_wrapper()->get_total_time());
	}
}

VA(0x006a0430, 0x1b4)
void t_cinematic_window::init_text_only(std::string const& text, t_screen_rect const& rect, int time,
                                        t_pixel_24 const& color, bool has_drop_shadow, t_pixel_24 const& drop_shadow_color)
{
	if (!text.empty())
	{
		int line_count = rect.height() / k_line_height;

		m_text_window = new t_scrolling_text_window(get_font(rect.height() / line_count), rect, this, text, color, time);
		if (has_drop_shadow)
			m_text_window->set_drop_shadow(true, drop_shadow_color);
		m_text_window->set_start_at_bottom(true);

		t_handler_1<t_window*> handler = bound_handler(*this, &t_cinematic_window::end);

		m_text_window->set_end_handler(handler);
	}
}

VA(0x006a0670, 0x134)
bool cinematic_exists(std::string name)
{
	return bink_exists(name);
}
