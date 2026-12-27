// The fonts of the game: a picture for each character of a row of characters.
#ifndef FONT_H
#define FONT_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "resource_traits.h"
#include "screen_point.h"
#include "screen_rect.h"

#include <assert.h>

#include <streambuf>
#include <vector>

class t_string_vector;

// The picture of a character. The upper four bits of a pixel are the opacity of the character, the
// lower four that of its drop shadow.
class t_font_bitmap : public t_abstract_bitmap<u8>
{
public:
	void create(i32 width, i32 height, i32 leading_space, i32 trailing_space);
	void draw_to(t_abstract_bitmap<u16>& bitmap, t_screen_point point, u16 color, bool has_drop_shadow,
              u16 drop_shadow_color) const;
	// The empty columns in front of the picture, unless the character is the first of
	// its line, and behind it.
	i32 get_leading_space() const
	{
		return m_leading_space;
	}
	i32 get_trailing_space() const
	{
		return m_trailing_space;
	}
	bool read(std::streambuf& stream, i32 version);
	bool write(std::streambuf& stream) const;

protected:
	i32                        m_leading_space;
	i32                        m_trailing_space;
	std::vector<u8> m_data;
};

class t_font
{
public:
	t_font();
	t_font(i32 first_character, i32 height, i32 unknown_10, i32 base_line, i32 character_count);
	virtual ~t_font();

	void draw_to(t_abstract_bitmap<u16>& bitmap, t_screen_point point, char const* text, u16 color,
              bool has_drop_shadow, u16 drop_shadow_color) const;
	// Draws the lines that the rectangle has room for.
	void draw_to(t_abstract_bitmap<u16>& bitmap, t_screen_rect const& rect, t_string_vector const& text,
              u16 color, bool has_drop_shadow, u16 drop_shadow_color) const;
	void draw_to(t_abstract_bitmap<u16>& bitmap, t_screen_rect const& rect, char const* text, u16 color,
              bool has_drop_shadow, u16 drop_shadow_color) const;
	// The number of characters in front of the place x.
	i32 get_column(char const* text, i32 x) const;
	// The height of a line.
	i32 get_height() const
	{
		return m_height;
	}
	t_screen_rect get_rect(char const* text) const
	{
		return t_screen_rect(0, 0, get_width(text), m_height);
	}
	i32  get_width(char const* text) const;
	i32  get_wrapped_height(char const* text, i32 width) const;
	bool read(std::streambuf& stream);
	// Both return the width of the longest line. The second makes the lines longer, but not longer
	// than max_width, until the text is at least four times as wide as high.
	i32  wrap_text(t_string_vector& result, char const* text, i32 width) const;
	i32  wrap_text(t_string_vector& result, char const* text, i32 width, i32 max_width) const;
	i32  longest_word_length(char const* text) const;
	bool write(std::streambuf& stream) const;

	// The first character stands for those that the font does not have.
	t_font_bitmap* get_character(u8 character) const
	{
		assert(m_characters);

		i32 index = character - m_first_character;
		if (index < 0 || index >= m_character_count)
		{
#ifdef _DEBUG
			// Debug only: only the first unknown character stops the program.
			static bool have_fired = false;

			if (!have_fired)
			{
				assert(false);
				have_fired = true;
			}
#endif
			index = 0;
		}
		return m_characters + index;
	}

protected:
	i32            m_base_line; // Never read: so many rows of a letter stand above the line
	i32            m_first_character;
	i32            m_height;
	i32            m_unknown_10; // Never read: grows with the height, 11 for 10 and 40 for 36
	i32            m_character_count;
	t_font_bitmap* m_characters;
};

template <>
class t_resource_traits<t_font>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_font& font)
{
	return font.read(stream);
}

#endif
