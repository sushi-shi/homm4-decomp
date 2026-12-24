#ifndef FONT_H
#define FONT_H

#include "screen_point.h"
#include "screen_rect.h"

#include <streambuf>

class t_string_vector;
template <class t_pixel> class t_abstract_bitmap;

class t_font
{
public:
	virtual ~t_font();

	// An opacity of 15 covers what is there.
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, char const* text, unsigned short color,
	             bool has_drop_shadow, unsigned short drop_shadow_color) const;
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, t_string_vector const& text,
	             unsigned short color, bool has_drop_shadow, unsigned short drop_shadow_color) const;
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, char const* text, unsigned short color,
	             bool has_drop_shadow, unsigned short drop_shadow_color) const;
	// The number of characters in front of the place x.
	int get_column(char const* text, int x) const;
	// The height of a line.
	int get_height() const
	{
		return m_height;
	}
	t_screen_rect get_rect(char const* text) const
	{
		return t_screen_rect(0, 0, get_width(text), get_height());
	}
	int  get_width(char const* text) const;
	int  get_wrapped_height(char const* text, int width) const;
	bool read(std::streambuf& stream);
	// Both return the width of the longest line.
	int wrap_text(t_string_vector& result, char const* text, int width) const;
	int wrap_text(t_string_vector& result, char const* text, int width, int max_lines) const;

protected:
	int m_unknown_4;
	int m_unknown_8;
	int m_height;
	// More members follow.
};

#endif
