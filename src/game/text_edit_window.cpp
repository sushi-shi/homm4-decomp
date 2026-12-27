#include "precompiled.h"

#include "text_edit_window.h"

#include <windows.h>

#include "abstract_bitmap.h"
#include "font.h"
#include "key_event.h"
#include "mouse_event.h"
#include "paint_surface.h"
#include "shared_ptr.h"

namespace
{
	// The caret blinks.
	class t_caret_window : public t_window, public t_idle_processor
	{
	public:
		t_caret_window(t_screen_rect const& rect, t_window* parent, t_pixel_24 const& color);

		virtual void on_idle();
		virtual void paint(t_paint_surface& surface);
		void         set_color(t_pixel_24 color);

	protected:
		int        m_is_shown;
		t_pixel_24 m_color;
	};
}

// Never called.
void t_caret_window::set_color(t_pixel_24 color)
{
	m_color = color;
}

t_caret_window::t_caret_window(t_screen_rect const& rect, t_window* parent, t_pixel_24 const& color)
	: t_window(rect, k_transparent, parent), t_idle_processor(0, 500), m_color(color)
{
	m_is_shown = 1;
}

void t_caret_window::on_idle()
{
	m_is_shown = !m_is_shown;
	invalidate();
}

// Retail bug: the color is not converted to one of 16 bits. The player sees it only where the text
// is not black, in the window for the cheats: there the caret has another color.
void t_caret_window::paint(t_paint_surface& surface)
{
	if (!m_is_shown)
		return;

	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_rect                                    rect = surface.get_screen_rect();

	rect = intersection(rect, get_screen_rect());
	if (rect.width() <= 0 || rect.height() <= 0)
		return;
	rect -= rect.top_left();
	fill(*bitmap, rect, m_color);
}

t_text_edit_window::t_text_edit_window(t_cached_ptr<t_font> const& font, t_screen_rect const& rect, t_window* parent,
                                       std::string const& text, t_pixel_24 const& color)
	: t_text_window(font, rect, parent, text, color)
{
	m_unknown_120 = 0;
	m_caret_row = 0;
	m_caret_position = 0;
	m_caret_window = 0;
	m_is_editing = false;
	m_is_enabled = true;
	m_max_rows = rect.height() / m_font->get_height();
	m_caret_color = color;
}

// Deletes the character after the caret.
void t_text_edit_window::delete_char()
{
	if (m_caret_position >= m_text.size())
		return;

	std::string text;

	if (m_caret_position > 0)
		text = m_text.substr(0, m_caret_position);
	if (m_caret_position + 1 < m_text.size())
		text += m_text.substr(m_caret_position + 1);
	set_text(text);
}

// Retail bug: the keys 4 and 6 of the number pad move the caret, and Windows sends their digit
// after that. So "14" typed there becomes "41".
bool t_text_edit_window::key_down(t_key_event event)
{
	if (!m_is_editing)
		return false;
	switch (event.code)
	{
		case VK_RETURN:
			m_is_editing = false;
			m_caret_window->set_visible(false);
			m_end_edit_handler(this);
			return true;
		case VK_BACK:
			if (m_caret_position > 0)
			{
				m_caret_position--;
				delete_char();
				m_change_handler(this);
			}
			return true;
		case VK_DELETE:
			delete_char();
			m_change_handler(this);
			return true;
		case VK_LEFT:
#if !HOMM4_FIX_BUGS
		// With the fix these two keys only type their digits. They have this code only while
		// Num Lock is on; without it the same keys come as the arrows.
		case VK_NUMPAD4:
#endif
			if (m_caret_position > 0)
			{
				m_caret_position--;
				position_caret();
			}
			return true;
		case VK_RIGHT:
#if !HOMM4_FIX_BUGS
		case VK_NUMPAD6:
#endif
			if (m_caret_position < m_text.size())
			{
				m_caret_position++;
				position_caret();
			}
			return true;
		default:
			return t_text_window::key_down(event);
	}
}

// Retail bug: a char has a sign, so the letters above 127, those with accents and umlauts, are less
// than a space and cannot be typed.
bool t_text_edit_window::key_press(char character)
{
	if (!m_is_editing)
		return false;
	if (character == VK_ESCAPE)
	{
		m_is_editing = false;
		m_caret_window->set_visible(false);
		release_keyboard_focus();
		return false;
	}
#if HOMM4_FIX_BUGS
	if (static_cast<unsigned char>(character) < ' ')
		return true;
#else
	if (character < ' ')
		return true;
#endif

	std::string text;

	if (m_caret_position > 0)
		text = m_text.substr(0, m_caret_position);
	text += character;
	if (m_caret_position < m_text.size())
		text += m_text.substr(m_caret_position);
	m_caret_position++;
	set_text(text);
	if (m_wrapped_text.size() > m_max_rows)
	{
		m_caret_position--;
		delete_char();
		return true;
	}
	m_change_handler(this);
	return t_text_window::key_press(character);
}

void t_text_edit_window::on_keyboard_focus_lost()
{
	if (m_is_editing)
	{
		m_is_editing = false;
		m_caret_window->set_visible(false);
	}
}

void t_text_edit_window::begin_edit()
{
	if (!m_is_enabled)
		return;
	m_caret_position = 0;
	if (m_caret_window == 0)
		build_caret_window();
	position_caret();
	m_caret_window->set_visible(true);
	m_is_editing = true;
	set_keyboard_focus();
}

void t_text_edit_window::left_button_down(t_mouse_event const& event)
{
}

void t_text_edit_window::left_button_up(t_mouse_event const& event)
{
	t_screen_point point;

	if (!m_is_enabled)
		return;

	int row = event.point.y / m_font->get_height();

	if (row >= m_max_rows)
		row = m_max_rows - 1;

	point = get_row_start(row);

	int x = event.point.x - point.x;

	if (row < m_wrapped_text.size())
		m_caret_position = m_font->get_column(m_wrapped_text[row].c_str(), x);
	else
	{
		row = m_wrapped_text.size();
		m_caret_position = 0;
	}
	for (int i = 0; i < row; i++)
		m_caret_position += m_wrapped_text[i].size();
	if (m_caret_window == 0)
		build_caret_window();
	position_caret();
	m_caret_window->set_visible(true);
	m_is_editing = true;
	set_keyboard_focus();
}

void t_text_edit_window::on_size_change(t_screen_rect const& rect)
{
	t_text_window::on_size_change(rect);
	m_max_rows = rect.height() / m_font->get_height();
}

void t_text_edit_window::build_caret_window()
{
	if (m_caret_window != 0)
	{
		m_caret_window->close();
		m_caret_window = 0;
	}

	t_screen_rect rect(0, 0, 2, m_font->get_height());

	m_caret_window = new t_caret_window(rect, this, m_caret_color);
}

// Retail bug: the caret keeps its place in the text. If the program sets a shorter text while the
// player types, as the tavern does for another hero, the caret stands behind the end, and the
// backspace key does nothing until it has come back to the text.
void t_text_edit_window::on_text_change()
{
	m_max_rows = get_client_rect().height() / m_font->get_height();
#if HOMM4_FIX_BUGS
	if (m_caret_position > m_text.size())
		m_caret_position = m_text.size();
#endif
	if (m_is_editing)
		position_caret();
}

void t_text_edit_window::position_caret()
{
	t_screen_point point;
	int            position = m_caret_position;

	m_caret_row = 0;
	while (m_caret_row + 1 < m_wrapped_text.size() && position > m_wrapped_text[m_caret_row].size())
	{
		position -= m_wrapped_text[m_caret_row].size();
		m_caret_row++;
	}
	point = get_row_start(m_caret_row);
	if (m_wrapped_text.size() > 0)
		point.x += m_font->get_width(m_wrapped_text[m_caret_row].substr(0, position).c_str());
	m_caret_window->move(point);
}
