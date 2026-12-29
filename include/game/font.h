// The fonts of the game: a picture for each character of a row of characters.
//
// Evidence: m_base_line is measured in the 21 fonts of the game. In every one it is the number of
// rows down to the lower edge of the letters that do not hang below the line, or one less. So is
// m_max_character_width: in the three small fonts, which are bitmaps, it is the width of the widest
// character, and in the 18 others up to five more. Windows has such a number in tmMaxCharWidth; it
// counts all characters of a font, also those that the game's file leaves out.
#ifndef FONT_H
#define FONT_H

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
class t_font_bitmap : public t_abstract_bitmap<unsigned char>
{
public:
	void create(int width, int height, int leading_space, int trailing_space);
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, unsigned short color, bool has_drop_shadow,
	             unsigned short drop_shadow_color) const;
	// The empty columns in front of the picture, unless the character is the first of
	// its line, and behind it.
	int get_leading_space() const
	{
		return m_leading_space;
	}
	int get_trailing_space() const
	{
		return m_trailing_space;
	}
	bool read(std::streambuf& stream, int version);
	bool write(std::streambuf& stream) const;

protected:
	int                        m_leading_space;
	int                        m_trailing_space;
	std::vector<unsigned char> m_data;
}; // SIZE(t_font_bitmap, 0x2c)

class t_font
{
public:
	t_font();
	t_font(int first_character, int height, int max_character_width, int base_line, int character_count);
	virtual ~t_font();

	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, char const* text, unsigned short color,
	             bool has_drop_shadow, unsigned short drop_shadow_color) const;
	// Draws the lines that the rectangle has room for.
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
		return t_screen_rect(0, 0, get_width(text), m_height);
	}
	int  get_width(char const* text) const;
	int  get_wrapped_height(char const* text, int width) const;
	bool read(std::streambuf& stream);
	// Both return the width of the longest line. The second makes the lines longer, but not longer
	// than max_width, until the text is at least four times as wide as high.
	int  wrap_text(t_string_vector& result, char const* text, int width) const;
	int  wrap_text(t_string_vector& result, char const* text, int width, int max_width) const;
	int  longest_word_length(char const* text) const;
	bool write(std::streambuf& stream) const;

	// The first character stands for those that the font does not have.
	t_font_bitmap* get_character(unsigned char character) const
	{
		assert(m_characters);

		int index = character - m_first_character;
		if (index < 0 || index >= m_character_count)
		{
#ifdef _DEBUG
			// Dead in retail (debug build only): only the first unknown character
			// stops the program.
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
	int            m_base_line; // Dead in retail (never read): so many rows of a letter stand above the line
	int            m_first_character;
	int            m_height;
	int            m_max_character_width; // Dead in retail (never read)
	int            m_character_count;
	t_font_bitmap* m_characters;
}; // SIZE(t_font, 0x1c)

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
