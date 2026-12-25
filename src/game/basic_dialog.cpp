#include "precompiled.h"

#include "basic_dialog.h"

#include "artifact.h"
#include "artifact_icon.h"
#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "bitmap_layer_cache_window.h"
#include "button_cache.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_detail_display.h"
#include "creature_rings.h"
#include "creature_traits.h"
#include "dialog_box_cache.h"
#include "external_string.h"
#include "font.h"
#include "format_string.h"
#include "hero.h"
#include "interface_help.h"
#include "key_event.h"
#include "kingdom_overview_window.h"
#include "luck_icon_window.h"
#include "material_array.h"
#include "material_icons.h"
#include "material_keywords.h"
#include "material_names.h"
#include "morale_icon_window.h"
#include "portrait_size.h"
#include "skill_icon.h"
#include "skill_properties.h"
#include "spell_icon_window.h"
#include "spell_properties.h"
#include "standard_fonts.h"

#include "va.h"

#include <algorithm>
#include <vector>

DATA(0x00aa0d40)
static t_dialog_box_cache k_small_text_background("text_background.small");

DATA(0x00aa0d30)
static t_dialog_box_cache k_large_text_background("text_background.large");

DATA(0x00aa0d28)
extern t_bitmap_group_cache const k_frame_52("button.frame_52");

DATA(0x00aa0d20)
extern t_bitmap_group_cache const k_spell_frames("icons.spell_frames");

VA(0x00558050, 0x190)
t_basic_dialog::t_basic_dialog(t_window* parent)
	: t_dialog_box(parent), m_color(0, 0, 0)
{
	m_font = get_font(18);
	m_has_drop_shadow = true;
	m_drop_shadow_color = t_pixel_24(200, 200, 200);
	m_has_default_result = false;
}

VA(0x00558200, 0xca)
void t_basic_dialog::add_button(t_button* button)
{
	m_buttons.push_back(button);
}

// Dead in retail (never called).
void t_basic_dialog::close_click(t_button* button)
{
	close();
}

VA(0x005582d0, 0x11)
void t_basic_dialog::close_click_result(t_button* button, int result)
{
	m_modal_result = result;
	close();
}

// Escape stands for the button with the result 0, Enter for the one with 1.
VA(0x005582f0, 0x1b1)
void t_basic_dialog::add_close_button(t_button* button, int result)
{
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_basic_dialog::close_click_result), result));
	if (result == 0)
		button->add_hotkey(t_key_event(k_key_escape));
	else if (result == 1)
		button->add_hotkey(t_key_event(k_key_enter));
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

		t_text_window* text = new t_text_window(m_font, rect, this, caption, m_color);

		text->set_drop_shadow(m_has_drop_shadow, m_drop_shadow_color);
		m_captions.push_back(text);
	}
}

DATA(0x00aa0d18)
static t_bitmap_group_cache k_title_bitmaps("dialog.title");

VA(0x005587d0, 0x344)
void t_basic_dialog::create_title()
{
	t_screen_rect rect;

	m_title_bitmaps = k_title_bitmaps.get();

	t_bitmap_layer const* banner = m_title_bitmaps->find("banner");

	m_title_window = new t_bitmap_layer_window(banner, t_screen_point(0, 0), this);
	rect = m_title_bitmaps->find("text")->get_rect() - banner->get_rect().top_left();
	m_title = new t_text_window(get_font(rect.height() / 2), rect, m_title_window, "", t_pixel_24(0, 0, 0));
	m_title->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	m_title->set_justification(k_justify_center);
	m_title->set_center_vertical();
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

int get_size(t_window_list::iterator begin, t_window_list::iterator end)
{
	int result = 0;

	for (; begin != end; ++begin)
		++result;
	return result;
}

DATA(0x00aa0d10)
static t_screen_point const k_window_spacing(10, 10);

DATA(0x00aa0d08)
static t_screen_point const k_caption_spacing(10, 10);

DATA(0x00aa0d00)
static t_screen_point const k_button_spacing(10, 0);

int const k_text_spacing = 10;

static t_screen_point find_extent(t_window_list::const_iterator begin, t_window_list::const_iterator end);
static int            arrange(t_window_list::iterator begin, t_window_list::iterator end, t_screen_point size,
                              t_screen_point spacing, t_screen_rect& rect, t_vertical_alignment alignment);
static void           arrange_display_windows(t_window_list::iterator begin, t_window_list::iterator end,
                                              t_window_list::iterator captions_begin, t_window_list::iterator captions_end,
                                              t_screen_rect& rect, bool with_sizes, int max_width);

// Puts everything into its place, each part below the one before. With an empty size only the
// heights are right, since the width in which the parts are centered is not known yet.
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
		m_title_window->move(window_rect);

		int bottom = window_rect.bottom;

		if (bottom > rect.top)
			rect.top = bottom;
	}
	if (m_text != 0)
	{
		window_rect = m_text_background->get_client_rect();
		if (rect.right > 0)
			window_rect += t_screen_point((rect.width() - window_rect.width()) / 2 + rect.left, rect.top);
		m_text_background->move(window_rect);
		window_rect = m_text->get_client_rect() + t_screen_point(0, window_rect.top);
		window_rect += t_screen_point(0, m_text_background->get_top_border());
		if (rect.right > 0)
			window_rect += t_screen_point((rect.width() - window_rect.width()) / 2 + rect.left, 0);
		m_text->move(window_rect);
		rect.top += m_text_background->get_height() + k_text_spacing;
	}
	int max_width = limits.width() - get_left_border() - get_right_border();

	arrange_display_windows(m_display_windows.begin(), m_display_windows.end(), m_captions.begin(), m_captions.end(),
	                        rect, with_sizes, max_width);

	t_screen_point extent;
	t_screen_point position; // Dead in retail (never used)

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

// Puts the windows side by side, each into a cell of the same size, and returns
// the width of the line.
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
		(*window)->move(window_rect);
		point.x += size.x + spacing.x;
	}
	rect.top += line_size.y + spacing.y;
	return window_rect.right - left;
}

static int arrange_display_window_line(t_window_list::iterator begin, t_window_list::iterator end,
                                       t_window_list::iterator captions_begin, t_window_list::iterator captions_end,
                                       t_screen_rect& rect, bool with_sizes);

// Divides the windows into lines that are not wider than max_width. The whole width tells how many
// lines there must be, and each takes windows until it is as wide as its share of it. If the last
// window makes the line too wide, it goes into the next one, unless it is the only one.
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
					width = arrange_display_window_line(begin, line_end, captions_begin, caption, line_rect, with_sizes);
				}
			}
			break;
		}
		rect = line_rect;
		begin = line_end;
		captions_begin = caption;
	}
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
		(*window)->move(window_rect);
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

	// The first time tells how large the dialog is, the second one centers its parts in that.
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
		bitmaps = k_small_text_background.get();
	else
		bitmaps = k_large_text_background.get();

	t_window_background* result = new t_window_background(bitmaps, parent);

	result->open_around(rect);
	return result;
}

// Dead in retail (never called).
void t_basic_dialog::set_font(t_cached_ptr<t_font> font)
{
	m_font = font;
	if (m_text != 0)
		m_text->set_font(font);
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
		m_text = new t_text_window(m_font, rect, this, text.c_str(), m_color);
		m_text->set_drop_shadow(m_has_drop_shadow, m_drop_shadow_color);
		m_text->set_justification(justification);
		m_text->set_center_vertical();
	}
	else
		m_text->set_text(text.c_str());
}

// Dead in retail (never called).
void t_basic_dialog::set_color(t_pixel_24 color)
{
	m_color = color;
	if (m_text != 0)
		m_text->set_color(m_color);
}

// Dead in retail (never called).
void t_basic_dialog::set_drop_shadow(bool enabled, t_pixel_24 color)
{
	m_has_drop_shadow = enabled;
	m_drop_shadow_color = color;
	if (m_text != 0)
		m_text->set_drop_shadow(enabled, color);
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

VA(0x0055a040, 0x39f)
void t_basic_dialog::add_material(t_material material, int count, bool show_sign, bool per_day)
{
	t_cached_ptr<t_bitmap_layer> icon = get_material_icon(material);
	std::string                  text;
	t_window*                    window = new t_bitmap_layer_cache_window(icon, t_screen_point(0, 0), this, true);

	set_help(window, get_help_block("material_display"), k_material_keyword[material]);
	if (show_sign)
		text = format_string("%+i %s", count, k_material_name[material].c_str());
	else
		text = format_string("%i %s", count, k_material_name[material].c_str());
	if (per_day)
		text = text + format_string("/%s", k_text_day.c_str()).c_str();
	add_display_window(window, text);
}

VA(0x0055a3e0, 0x32)
void t_basic_dialog::add_materials(t_material_array const& materials, bool show_sign)
{
	for (int i = 0; i < k_material_count; i++)
	{
		if (materials[i] != 0)
			add_material(t_material(i), materials[i], show_sign, false);
	}
}

DATA(0x00aa0ce8)
t_external_string k_text_experience("experience.dialog");

DATA(0x00aa0ce0)
t_bitmap_group_cache k_stat_icons_82("icons.stats.82");

VA(0x0055a640, 0xf7)
void t_basic_dialog::add_experience(int amount)
{
	add_statistic("experience", amount, k_text_experience, false);
}

DATA(0x00aa0cd8)
t_bitmap_group_cache k_stat_icons_44("icons.stats.44");

VA(0x0055a850, 0x667)
void t_basic_dialog::add_experience(int experience, t_hero* hero)
{
	std::string                  text;
	t_cached_ptr<t_bitmap_layer> portrait;
	t_counted_ptr<t_window>      portrait_window;
	t_cached_ptr<t_bitmap_group> rings;
	t_screen_point               portrait_origin;
	t_pixel_24                   color(0, 0, 0); // Dead in retail (never read)
	t_cached_ptr<t_font>         font = get_font(18);
	t_screen_rect                rect(0, 0, 0, 0);
	t_screen_point               icon_origin;
	t_window*                    window = new t_window(rect, k_invisible, this);

	portrait = hero->get_portrait(k_small_portrait_size, false);
	portrait_window = new t_bitmap_layer_cache_window(portrait, t_screen_point(0, 0), window, false);
	rings = g_creature_rings.get();

	t_bitmap_layer const* border = rings->find("drag_border");

	portrait_origin = rings->find("portrait")->get_rect().top_left();

	t_bitmap_group_window* border_window
		= new t_bitmap_group_window(rings, -portrait_origin, "drag_border", window);

	border_window->set_size_from_frame();

	t_cached_ptr<t_bitmap_group> icons;
	t_screen_rect                border_rect; // Dead in retail (never used)

	icons = k_stat_icons_44.get();
	rect = icons->find("experience")->get_rect();
	icon_origin = -rect.top_left();
	icon_origin.x += border_window->get_screen_rect().left;
	icon_origin.x += (border->get_width() - rect.width()) / 2;
	icon_origin.y += border->get_height() + 5;

	border_window = new t_bitmap_group_window(icons, icon_origin, "experience", window);

	border_window->set_size_from_frame();
	window->set_size_from_children();
	text = format_string("%+d", experience);
	add_display_window(window, text);
}

VA(0x0055aec0, 0x241)
void t_basic_dialog::add_experience_icon()
{
	t_cached_ptr<t_bitmap_group> icons;
	std::string                  text; // Dead in retail (never used)

	icons = k_stat_icons_82.get();

	t_bitmap_group_window* window = new t_bitmap_group_window(icons, t_screen_point(0, 0), "experience", this);

	window->set_size_from_frame();
	add_display_window(window, "");
}

DATA(0x00aa0cc0)
extern t_external_string const k_text_speed("speed.dialog");

VA(0x0055b220, 0xf7)
void t_basic_dialog::add_speed(int amount)
{
	add_statistic("speed", amount, k_text_speed, false);
}

VA(0x0055b320, 0xf7)
void t_basic_dialog::add_movement(int amount)
{
	add_statistic("movement", amount, k_text_movement, false);
}

DATA(0x00aa0ca8)
extern t_external_string const k_text_damage("damage.dialog");

VA(0x0055b530, 0x31f)
void t_basic_dialog::add_damage(int minimum, int maximum, bool is_percentage)
{
	t_cached_ptr<t_bitmap_group> icons;
	std::string                  text;

	icons = k_stat_icons_82.get();

	t_bitmap_group_window* window = new t_bitmap_group_window(icons, t_screen_point(0, 0), "damage", this);

	window->set_size_from_frame();
	if (is_percentage)
	{
		if (minimum == maximum)
			text = format_string("%+i%% %s", minimum, k_text_damage.c_str());
		else
			text = format_string("%+i%% : %+i%% %s", minimum, maximum, k_text_damage.c_str());
	}
	else
		text = format_string("%+i : %+i %s", minimum, maximum, k_text_damage.c_str());
	add_display_window(window, text);
}

VA(0x0055b850, 0x262)
void t_basic_dialog::add_statistic(std::string const& icon_name, int amount, std::string const& name, bool is_percentage)
{
	t_cached_ptr<t_bitmap_group> icons;
	std::string                  text;

	icons = k_stat_icons_82.get();

	t_bitmap_group_window* window = new t_bitmap_group_window(icons, t_screen_point(0, 0), icon_name, this);

	window->set_size_from_frame();
	if (is_percentage)
		text = format_string("%+i%%", amount);
	else
		text = format_string("%+i", amount);
	if (!name.empty())
	{
		text += ' ';
		text += name;
	}
	add_display_window(window, text);
}

DATA(0x00aa0c90)
static t_external_string const k_text_attack("attack.misc");

VA(0x0055bbd0, 0xf7)
void t_basic_dialog::add_attack(int amount)
{
	add_statistic("melee_attack", amount, k_text_attack, false);
}

DATA(0x00aa0c78)
static t_external_string const k_text_defense("defense.misc");

VA(0x0055bde0, 0xf7)
void t_basic_dialog::add_defense(int amount)
{
	add_statistic("melee_defense", amount, k_text_defense, false);
}

DATA(0x00aa0c60)
extern t_external_string const k_text_spell_points("spell_points.dialog");

VA(0x0055bff0, 0xf7)
void t_basic_dialog::add_spell_points(int amount)
{
	add_statistic("spell_points", amount, k_text_spell_points, false);
}

DATA(0x00aa0c48)
extern t_external_string const k_text_hit_points("hit_points.dialog");

VA(0x0055c200, 0xfb)
void t_basic_dialog::add_hit_points(int amount, bool is_percentage)
{
	add_statistic("hit_points", amount, k_text_hit_points, is_percentage);
}

// Dead in retail (never called): the same as add_spell_points.
//
// Evidence: size and calls are those of the debug build. The Mac version still has the texts of a
// function that its linker dropped. Those of this file stand there in the reverse order of the
// source, each where it is used last, and "spell_points" comes behind that of add_hit_points and
// before those of add_artifact. No text for a name is left over.
void t_basic_dialog::add_mana(int amount)
{
	add_statistic("spell_points", amount, k_text_spell_points, false);
}

VA(0x0055c300, 0x448)
void t_basic_dialog::add_artifact(t_artifact const& artifact, int count, bool show_frame)
{
	t_counted_ptr<t_artifact_icon> icon;
	std::string                    name;

	if (count == 1)
		name = artifact.get_name(false);
	else
		name = format_string("%s (%i)", artifact.get_name(false).c_str(), count);
	if (!show_frame)
	{
		icon = new t_artifact_icon(artifact, t_screen_point(0, 0), this);
		add_display_window(icon, name);
		return;
	}

	t_cached_ptr<t_bitmap_group> frames = k_frame_52.get();
	t_screen_rect                rect(0, 0, 52, 52);
	t_window*                    window = new t_window(rect, k_invisible, this);
	t_screen_rect                icon_rect = frames->find("icon")->get_rect();

	icon = new t_artifact_icon(artifact, icon_rect.top_left(), window);

	int                   width = icon->get_width();
	int                   height = icon->get_height();
	t_bitmap_layer const* released = frames->find("released");
	// the parent keeps it
	t_window*             frame = new t_bitmap_layer_window(released, t_screen_point(0, 0), window);

	window->set_size_from_children();

	t_screen_point origin = t_screen_point((icon_rect.width() - width) / 2, (icon_rect.height() - height) / 2);

	origin += icon_rect.top_left();
	icon->move(origin);
	add_display_window(window, name);
}

VA(0x0055c750, 0x340)
void t_basic_dialog::add_skill(t_skill const& skill, bool show_frame)
{
	t_screen_rect rect(0, 0, 52, 52);

	if (!show_frame)
	{
		t_window* window = new t_skill_icon(skill, rect, this);

		add_display_window(window, get_name(skill));
		return;
	}

	t_cached_ptr<t_bitmap_group> frames = k_frame_52.get();
	t_window*                    window = new t_window(rect, k_invisible, this);
	t_screen_point               origin = frames->find("icon")->get_rect().top_left();
	t_window*                    icon = new t_skill_icon(skill, rect + origin, window); // the parent keeps it
	t_bitmap_layer const*        released = frames->find("released");
	// the parent keeps it
	t_window*                    frame = new t_bitmap_layer_window(released, t_screen_point(0, 0), window);

	window->set_size_from_children();
	add_display_window(window, get_name(skill));
}

VA(0x0055ca90, 0xe5)
void t_basic_dialog::add_creature_icon(t_creature_type type, std::string const& text, std::string const& help_text)
{
	t_creature creature(type, 1);

	add_creature_icon(creature, text, help_text);
}

VA(0x0055cb80, 0x306)
void t_basic_dialog::add_creature_icon(t_creature_stack const& stack, std::string const& text,
                                       std::string const& help_text)
{
	t_cached_ptr<t_bitmap_group> rings = g_creature_rings.get();
	t_screen_point               origin;
	t_window*                    window = new t_window(t_screen_rect(0, 0, 0, 0), k_invisible, this);

	origin = rings->find("portrait")->get_rect().top_left();

	t_window* portrait_window
		= new t_bitmap_layer_cache_window(stack.get_portrait(k_small_portrait_size, false), origin, window, false);

	if (!help_text.empty())
		portrait_window->set_help_balloon_text(help_text);

	t_bitmap_group_window* border_window
		= new t_bitmap_group_window(rings, t_screen_point(0, 0), "drag_border", window);

	border_window->set_size_from_frame();
	window->set_size_from_children();
	add_display_window(window, text);
}

VA(0x0055ce90, 0x38d)
void t_basic_dialog::add_creature(t_creature_stack const& stack, bool show_approximate_number)
{
	std::string help_text;
	std::string text;

	help_text = stack.get_name(false);
	text = help_text;
	if (stack.get_creature() != 0)
	{
		if (show_approximate_number)
		{
			help_text = get_army_size_name(stack.get_number(), k_article_indefinite) + " " + stack.get_name(false, 2);
			text = get_army_size_name(stack.get_number(), k_article_none);
			help_text[0] = toupper(help_text[0]);
			text[0] = toupper(text[0]);
		}
		else
		{
			text = format_string("%i", stack.get_number());
			help_text = text + " " + help_text;
		}
	}
	add_creature_icon(stack, text, help_text);
}

VA(0x0055d220, 0xe3)
void t_basic_dialog::add_creature(t_creature_type type, int count, bool show_approximate_number)
{
	t_creature creature(type, count);

	add_creature(creature, show_approximate_number);
}

VA(0x0055d310, 0x3d)
void t_basic_dialog::add_creatures(t_creature_array const& creatures, bool show_approximate_number)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (creatures[i].get_number() > 0)
			add_creature(creatures[i], show_approximate_number);
	}
}

VA(0x0055d350, 0x329)
void t_basic_dialog::add_spell(t_spell spell, bool show_frame)
{
	if (!show_frame)
	{
		t_window* window = new t_spell_icon_window(spell, t_screen_rect(0, 0, 52, 52), this);

		add_display_window(window, get_spell_name(spell));
		return;
	}

	t_cached_ptr<t_bitmap_group> frames = k_frame_52.get();
	t_screen_rect                rect(0, 0, 52, 52);
	t_window*                    window = new t_window(rect, k_invisible, this);
	t_screen_point               origin = frames->find("icon")->get_rect().top_left();
	t_window*                    icon = new t_spell_icon_window(spell, rect + origin, window); // the parent keeps it
	t_bitmap_layer const*        released = frames->find("released");
	// the parent keeps it
	t_window*                    frame = new t_bitmap_layer_window(released, t_screen_point(0, 0), window);

	window->set_size_from_children();
	add_display_window(window, get_spell_name(spell));
}

VA(0x0055d680, 0xe3)
void t_basic_dialog::add_luck(int amount)
{
	t_screen_rect rect(0, 0, 52, 52);
	t_window*     window = new t_luck_icon_display(rect, this, amount);

	add_display_window(window, format_string("%+i", amount));
}

VA(0x0055d770, 0xe3)
void t_basic_dialog::add_morale(int amount)
{
	t_screen_rect rect(0, 0, 52, 52);
	t_window*     window = new t_morale_icon_display(rect, this, amount);

	add_display_window(window, format_string("%+i", amount));
}

VA(0x0055d860, 0x22)
void t_basic_dialog::close_with_default_result()
{
	if (is_open() && m_has_default_result)
	{
		m_modal_result = m_default_result;
		close();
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
