#include "precompiled.h"

#include "basic_dialog.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_cache_window.h"
#include "button_cache.h"
#include "dialog_box_cache.h"
#include "external_string.h"
#include "format_string.h"
#include "interface_help.h"
#include "key_event.h"
#include "material_icons.h"
#include "standard_fonts.h"

#include "va.h"

#include <algorithm>
#include <vector>

DATA(0x00aa0d40)
static t_dialog_box_cache small_text_background("text_background.small");

DATA(0x00aa0d30)
static t_dialog_box_cache large_text_background("text_background.large");

DATA(0x00aa0d28)
extern t_bitmap_group_cache const k_frame_52("button.frame_52");

DATA(0x00aa0d20)
extern t_bitmap_group_cache const k_spell_frames("icons.spell_frames");

VA(0x00558050, 0x190)
t_basic_dialog::t_basic_dialog(t_window* parent)
	: t_dialog_box(parent), m_color(0, 0, 0)
{
	m_font = get_font(18);
	m_drop_shadow_color = t_pixel_24(200, 200, 200);
	m_has_drop_shadow = true;
	m_has_default_result = false;
}

VA(0x00558200, 0xca)
void t_basic_dialog::add_button(t_button* button)
{
	m_buttons.push_back(button);
}

VA(0x005582d0, 0x11)
void t_basic_dialog::close_click_result(t_button* button, int result)
{
	m_modal_result = result;
	close(true);
}

VA(0x005582f0, 0x1b1)
void t_basic_dialog::add_close_button(t_button* button, int result)
{
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_basic_dialog::close_click_result), result));
	if (result == 0)
		button->add_hotkey(t_key_event(k_key_escape, 0));
	else if (result == 1)
		button->add_hotkey(t_key_event(k_key_enter, 0));
	m_buttons.push_back(button);
}

VA(0x005584b0, 0x202)
void t_basic_dialog::add_display_window(t_window* window, std::string const& caption)
{
	m_display_windows.push_back(window);
	if (!caption.empty())
	{
		t_string_vector rows;
		t_screen_rect   rect;

		rect.left = 0;
		rect.top = 0;
		rect.right = m_font->wrap_text(rows, caption.c_str(), 40, 160);
		rect.bottom = rows.size() * m_font->get_height();

		t_text_window* text = new t_text_window(m_font, rect, this, caption, m_color, false, false);

		text->set_drop_shadow(m_has_drop_shadow, m_drop_shadow_color);
		m_captions.push_back(text);
	}
}

DATA(0x00aa0d18)
static t_bitmap_group_cache title_bitmaps("dialog.title");

VA(0x005587d0, 0x344)
void t_basic_dialog::create_title()
{
	t_screen_rect rect;

	m_title_bitmaps = title_bitmaps.get();

	t_bitmap_layer const* banner = m_title_bitmaps->find("banner");

	m_title_window = new t_bitmap_layer_window(banner, t_screen_point(0, 0), this, true);
	rect = m_title_bitmaps->find("text")->get_rect() - banner->get_rect().top_left();
	m_title = new t_text_window(get_font(rect.height() / 2), rect, m_title_window, "", t_pixel_24(0, 0, 0), false, false);
	m_title->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_title->set_justification(k_justify_center);
	m_title->set_center_vertical(true);
}

VA(0x00558b20, 0x2f)
void t_basic_dialog::set_title(std::string const& title)
{
	if (m_title == 0)
	{
		if (title.empty())
			return;
		create_title();
	}
	m_title->set_text(title);
}

DATA(0x00aa0d10)
static t_screen_point const k_window_spacing(10, 10);

DATA(0x00aa0d08)
static t_screen_point const k_caption_spacing(10, 10);

DATA(0x00aa0d00)
static t_screen_point const k_button_spacing(10, 0);

const int k_text_spacing = 10;

static t_screen_point find_extent(t_window_list::const_iterator begin, t_window_list::const_iterator end);
static int arrange(t_window_list::iterator begin, t_window_list::iterator end, t_screen_point size,
                   t_screen_point spacing, t_screen_rect& rect, t_vertical_alignment alignment);
static int arrange_display_window_line(t_window_list::iterator begin, t_window_list::iterator end,
                                       t_window_list::iterator captions_begin, t_window_list::iterator captions_end,
                                       t_screen_rect& rect, bool with_sizes);

// Divides the windows into lines that are not wider than the width.
static void arrange_display_windows(t_window_list::iterator begin, t_window_list::iterator end,
                                    t_window_list::iterator captions_begin, t_window_list::iterator captions_end,
                                    t_screen_rect& rect, bool with_sizes, int max_width)
{
	t_screen_rect line_rect;

	while (true)
	{
		int width;

		line_rect = rect;
		width = arrange_display_window_line(begin, end, captions_begin, captions_end, line_rect, with_sizes);
		if (width <= max_width)
		{
			rect = line_rect;
			return;
		}

		int                     lines = (width + max_width - 1) / max_width;
		int                     line_width = width / lines;
		t_window_list::iterator line_end;
		t_window_list::iterator caption;

		line_end = begin;
		caption = captions_begin;
		while (line_end != end)
		{
			++line_end;
			if (caption != captions_end)
				++caption;
			line_rect = rect;
			width = arrange_display_window_line(begin, line_end, captions_begin, caption, line_rect, with_sizes);
			if (width < line_width)
				continue;
			if (width > max_width)
			{
				--line_end;
				if (line_end == begin)
					++line_end;
				else
				{
					if (caption != captions_begin)
						--caption;
					line_rect = rect;
					arrange_display_window_line(begin, line_end, captions_begin, caption, line_rect, with_sizes);
				}
			}
			break;
		}
		rect = line_rect;
		begin = line_end;
		captions_begin = caption;
	}
}

VA(0x00558b90, 0x4af)
void t_basic_dialog::arrange_all(t_screen_rect const& size, bool with_sizes, t_screen_rect const& limits)
{
	t_screen_rect window_rect;
	t_screen_rect rect(get_left_border(), get_top_border(), 0, 0);

	if (size.right > 0)
	{
		rect.right = size.right - get_right_border();
		rect.bottom = size.bottom - get_bottom_border();
	}
	if (m_title_window != 0)
	{
		window_rect = m_title_window->get_client_rect();
		if (size.right > 0)
			window_rect += t_screen_point((size.width() - window_rect.width()) / 2, 0);
		m_title_window->move(window_rect, true);
		if (window_rect.bottom > rect.top)
			rect.top = window_rect.bottom;
	}
	if (m_text != 0)
	{
		window_rect = m_text_background->get_client_rect();
		if (rect.right > 0)
			window_rect += t_screen_point((rect.width() - window_rect.width()) / 2 + rect.left, rect.top);
		m_text_background->move(window_rect, true);
		window_rect = m_text->get_client_rect() + t_screen_point(0, window_rect.top);
		window_rect += t_screen_point(0, m_text_background->get_top_border());
		if (rect.right > 0)
			window_rect += t_screen_point((rect.width() - window_rect.width()) / 2 + rect.left, 0);
		m_text->move(window_rect, true);
		rect.top += m_text_background->get_height() + k_text_spacing;
	}
	arrange_display_windows(m_display_windows.begin(), m_display_windows.end(), m_captions.begin(), m_captions.end(),
	                        rect, with_sizes, limits.width() - get_left_border() - get_right_border());

	t_screen_point extent;

	extent = find_extent(m_buttons.begin(), m_buttons.end());
	arrange(m_buttons.begin(), m_buttons.end(), extent, k_button_spacing, rect, k_align_bottom);
}

// The width of the widest window and the height of the highest one.
VA(0x00559040, 0x51)
static t_screen_point find_extent(t_window_list::const_iterator begin, t_window_list::const_iterator end)
{
	t_window_list::const_iterator window;
	t_screen_point                result(0, 0);

	for (window = begin; window != end; window++)
	{
		int width = (*window)->get_width();
		int height = (*window)->get_height();

		if (width > result.x)
			result.x = width;
		if (height > result.y)
			result.y = height;
	}
	return result;
}

int get_size(t_window_list::iterator begin, t_window_list::iterator end)
{
	int result = 0;

	for (; begin != end; ++begin)
		++result;
	return result;
}

// Puts the windows side by side, each into a cell of the same size, and returns the width of the line.
VA(0x005590a0, 0x16f)
static int arrange(t_window_list::iterator begin, t_window_list::iterator end, t_screen_point size,
                   t_screen_point spacing, t_screen_rect& rect, t_vertical_alignment alignment)
{
	if (begin == end)
		return 0;

	t_screen_point          line_size = size;
	int                     count = get_size(begin, end);
	t_window_list::iterator window;
	t_screen_point          point = rect.top_left();
	t_screen_rect           window_rect;

	line_size.x = count * size.x + (count - 1) * spacing.x;
	if (rect.right > 0)
		point.x += (rect.width() - line_size.x) / 2;
	if (alignment == k_align_bottom)
		point.y += line_size.y;

	int left = point.x;

	for (window = begin; window != end; window++)
	{
		window_rect = (*window)->get_client_rect();
		window_rect += point;
		switch (alignment)
		{
			case k_align_center:
				window_rect += t_screen_point(0, (size.y - window_rect.height()) / 2);
				break;
			case k_align_bottom:
				window_rect += t_screen_point(0, -window_rect.height());
				break;
		}
		window_rect += t_screen_point((size.x - window_rect.width()) / 2, 0);
		(*window)->move(window_rect, true);
		point.x += size.x + spacing.x;
	}
	rect.top += line_size.y + spacing.y;
	return window_rect.right - left;
}

static int arrange_with_size(t_window_list::iterator begin, t_window_list::iterator end, t_screen_point size,
                             std::vector<int> const& widths, t_screen_point spacing, t_screen_rect& rect,
                             t_vertical_alignment alignment);

// Puts the windows side by side and their captions below them.
VA(0x00559210, 0x1fe)
static int arrange_display_window_line(t_window_list::iterator begin, t_window_list::iterator end,
                                       t_window_list::iterator captions_begin, t_window_list::iterator captions_end,
                                       t_screen_rect& rect, bool with_sizes)
{
	t_screen_point extent;
	t_screen_point caption_extent;
	int            result = 0;
	int            width;

	extent = find_extent(begin, end);
	caption_extent = find_extent(captions_begin, captions_end);
	if (extent.x < caption_extent.x)
		extent.x = caption_extent.x;
	caption_extent.x = extent.x;
	if (with_sizes && captions_begin != captions_end)
	{
		std::vector<int>        widths;
		t_window_list::iterator window;
		t_window_list::iterator caption;

		caption = captions_begin;
		for (window = begin; window != end; window++)
		{
			int size = (*window)->get_width();

			if (caption != captions_end)
			{
				if (size < (*caption)->get_width())
					size = (*caption)->get_width();
				caption++;
			}
			widths.push_back(size);
		}
		result = arrange_with_size(begin, end, extent, widths, k_window_spacing, rect, k_align_bottom);
		width = arrange_with_size(captions_begin, captions_end, caption_extent, widths, k_caption_spacing, rect,
		                          k_align_top);
	}
	else
	{
		result = arrange(begin, end, extent, k_window_spacing, rect, k_align_bottom);
		width = arrange(captions_begin, captions_end, caption_extent, k_caption_spacing, rect, k_align_top);
	}
	if (result < width)
		result = width;
	return result;
}

// As above, but each cell has a width of its own.
VA(0x00559410, 0x1b6)
static int arrange_with_size(t_window_list::iterator begin, t_window_list::iterator end, t_screen_point size,
                             std::vector<int> const& widths, t_screen_point spacing, t_screen_rect& rect,
                             t_vertical_alignment alignment)
{
	if (begin == end)
		return 0;

	t_screen_point          line_size = size;
	int                     count = get_size(begin, end);
	t_window_list::iterator window;
	t_screen_point          point = rect.top_left();
	t_screen_rect           window_rect;
	int                     i;

	line_size.x = 0;
	for (i = 0; i < count; i++)
		line_size.x += widths[i];
	line_size.x += (count - 1) * spacing.x;
	if (rect.right > 0)
		point.x += (rect.width() - line_size.x) / 2;
	if (alignment == k_align_bottom)
		point.y += line_size.y;

	int left = point.x;

	i = 0;
	for (window = begin; window != end; window++)
	{
		window_rect = (*window)->get_client_rect();
		window_rect += point;
		switch (alignment)
		{
			case k_align_center:
				window_rect += t_screen_point(0, (size.y - window_rect.height()) / 2);
				break;
			case k_align_bottom:
				window_rect += t_screen_point(0, -window_rect.height());
				break;
		}
		window_rect += t_screen_point((widths[i] - window_rect.width()) / 2, 0);
		(*window)->move(window_rect, true);
		point.x += widths[i] + spacing.x;
		i++;
	}
	rect.top += line_size.y + spacing.y;
	return window_rect.right - left;
}

VA(0x005595d0, 0x11f)
void t_basic_dialog::open(t_screen_point point, t_screen_rect const& limits, bool center_horizontal,
                          t_vertical_alignment vertical_alignment, bool with_sizes)
{
	t_screen_rect rect(0, 0, 0, 0);

	arrange_all(rect, with_sizes, limits);
	set_size_from_children();
	rect = get_client_rect();
	rect.right += get_left_border() + get_right_border();
	rect.bottom += get_top_border() + get_bottom_border();
	arrange_all(rect, with_sizes, limits);
	if (center_horizontal)
		point -= t_screen_point(rect.width() / 2, 0);
	switch (vertical_alignment)
	{
		case k_align_center:
			point -= t_screen_point(0, rect.height() / 2);
			break;
		case k_align_bottom:
			point -= t_screen_point(0, rect.height());
			break;
	}
	rect += point;
	init(rect);
	fit_to_parent_rect();
}

VA(0x005596f0, 0x61)
void t_basic_dialog::open(bool with_sizes)
{
	t_screen_rect  rect = get_parent()->get_client_rect();
	t_screen_point center(rect.width() / 2, rect.height() / 2);

	open(center, rect, true, k_align_center, with_sizes);
}

static t_window_background* create_text_background(t_screen_rect const& rect, t_window* parent)
{
	t_cached_ptr<t_dialog_box_bitmaps> bitmaps;

	if (rect.height() < 60)
		bitmaps = small_text_background.get();
	else
		bitmaps = large_text_background.get();

	t_window_background* result = new t_window_background(bitmaps, parent);

	result->open_around(rect);
	return result;
}

VA(0x00559760, 0x393)
void t_basic_dialog::set_text(std::string const& text, t_justification justification)
{
	if (m_text == 0)
	{
		t_string_vector rows;
		t_screen_rect   rect;
		int             max_width = get_main_window()->get_width() - 150;
		int             max_height = get_main_window()->get_height() - 200;

		rect.left = 0;
		rect.top = 0;
		rect.right = m_font->wrap_text(rows, text.c_str(), 0, max_width);
		rect.bottom = rows.size() * m_font->get_height();
		if (rect.bottom > max_height)
			rect.bottom = max_height;
		m_text_background = create_text_background(rect, this);
		m_text = new t_text_window(m_font, rect, this, text.c_str(), m_color, false, false);
		m_text->set_drop_shadow(m_has_drop_shadow, m_drop_shadow_color);
		m_text->set_justification(justification);
		m_text->set_center_vertical(true);
	}
	else
		m_text->set_text(text.c_str());
}

VA(0x00559b00, 0x299)
void t_basic_dialog::add_ok_button()
{
	t_help_block const& help = get_help_block("shared");
	t_button*           button = new t_button(g_ok_button.get(), t_screen_point(0, 0), this, "");

	set_help(button, help, "ok");
	add_close_button(button, 1);
}

VA(0x00559da0, 0x298)
void t_basic_dialog::add_cancel_button()
{
	t_help_block const& help = get_help_block("shared");
	t_button*           button = new t_button(g_cancel_button.get(), t_screen_point(0, 0), this, "");

	set_help(button, help, "cancel");
	add_close_button(button, 0);
}

VA(0x0055d860, 0x22)
void t_basic_dialog::close_with_default_result()
{
	if (is_open() && m_has_default_result)
	{
		m_modal_result = m_default_result;
		close(true);
	}
}

VA(0x0055d890, 0x14)
void t_basic_dialog::set_default_result(int result)
{
	m_has_default_result = true;
	m_default_result = result;
}

VA(0x0055d8b0, 0x8)
void t_basic_dialog::clear_default_result()
{
	m_has_default_result = false;
}
