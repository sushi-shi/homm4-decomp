#include "precompiled.h"

#include "font.h"

#include <string>

#include "convert_16_bit.h"
#include "resource_traits.h"
#include "streambuf_operators.h"
#include "string_vector.h"

namespace
{
	// From here on the number is no version, but the first character and the height
	// of a font that has none.
	int const k_version_limit = 0x100;
}

DATA_AT(0x00988780)
char const t_resource_traits<t_font>::prefix[] = "font";
DATA_AT(0x00988788)
char const t_resource_traits<t_font>::extension[] = "fnt";

// Dead in retail (never called).
void t_font_bitmap::create(int width, int height, int leading_space, int trailing_space)
{
	m_leading_space = leading_space;
	m_trailing_space = trailing_space;
	m_data.resize(width * height);
	init(width, height, width, m_data.begin());
}

VA(0x0071b820, 0x280)
void t_font_bitmap::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, unsigned short color,
                            bool has_drop_shadow, unsigned short drop_shadow_color) const
{
	t_screen_rect rect = intersection(get_rect() + point, bitmap.get_rect());

	if (rect.height() <= 0 || rect.width() <= 0)
		return;

	t_screen_point       source_point = rect.top_left() - point;
	unsigned short*      dest = bitmap.advance_line(bitmap.get_data_ptr(), rect.top) + rect.left;
	unsigned char const* source = advance_line(get_data_ptr(), source_point.y) + source_point.x;
	int                  height = rect.height();
	int                  width = rect.width();
	int                  source_increment = get_pitch() - width;
	int                  dest_increment = bitmap.get_pitch() - width * sizeof(unsigned short);

	while (height--)
	{
		int count = width;

		while (count--)
		{
			unsigned short background;

			if (has_drop_shadow)
				background = alpha_blend16(*dest, drop_shadow_color, *source & 0xf);
			else
				background = *dest;
			*dest = alpha_blend16(background, color, *source >> 4);
			source++;
			dest++;
		}
		source = byte_increment(source, source_increment);
		dest = bitmap.byte_increment(dest, dest_increment);
	}
}

VA(0x0071baa0, 0x191)
bool t_font_bitmap::read(std::streambuf& stream, int version)
{
	int width;
	int height;

	stream >> width >> height >> m_leading_space >> m_trailing_space;

	int size = width * height;

	m_data.resize(size);
	init(width, height, width, m_data.begin());
	::read(stream, m_data.begin(), size);
	if (version == 0)
	{
		// The old fonts have only three colors.
		unsigned char* pixel = m_data.begin();

		while (pixel != m_data.end())
		{
			switch (*pixel)
			{
			case 1:
				*pixel = 0xf;
				break;
			case 2:
				*pixel = 0xf0;
				break;
			}
			pixel++;
		}
	}
	return true;
}

// Dead in retail (never called).
bool t_font_bitmap::write(std::streambuf& stream) const
{
	int width = get_width();
	int height = get_height();

	stream << width << height << m_leading_space << m_trailing_space;
	::write(stream, m_data.begin(), get_width() * get_height());
	return true;
}

VA(0x0071bc40, 0x11)
t_font::t_font()
{
	m_character_count = 0;
	m_characters = NULL;
}

// Dead in retail (never called).
t_font::t_font(int first_character, int height, int max_character_width, int base_line, int character_count)
{
	m_first_character = first_character;
	m_height = height;
	m_max_character_width = max_character_width;
	m_base_line = base_line;
	m_characters = new t_font_bitmap[character_count];
	m_character_count = character_count;
}

t_font::~t_font()
{
	if (m_characters != NULL)
		delete[] m_characters;
}

VA(0x0071bd50, 0x83)
void t_font::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, char const* text, unsigned short color,
                     bool has_drop_shadow, unsigned short drop_shadow_color) const
{
	bool is_first = true;

	while (*text != 0)
	{
		t_font_bitmap const* character = get_character(*text);

		if (!is_first)
			point.x += character->get_leading_space();
		is_first = false;
		character->draw_to(bitmap, point, color, has_drop_shadow, drop_shadow_color);
		point.x += character->get_width() + character->get_trailing_space();
		text++;
	}
}

VA(0x0071bde0, 0x57)
int t_font::get_width(char const* text) const
{
	int  width = 0;
	bool is_first = true;

	while (*text != 0)
	{
		t_font_bitmap const* character = get_character(*text);

		if (!is_first)
			width += character->get_leading_space();
		is_first = false;
		width += character->get_width();
		if (text[1] != 0)
			width += character->get_trailing_space();
		text++;
	}
	return width;
}

VA(0x0071be40, 0x92)
int t_font::get_column(char const* text, int x) const
{
	int  width = 0;
	int  column = 0;
	bool is_first = true;

	while (*text != 0)
	{
		t_font_bitmap const* character = get_character(*text);
		int                  character_width = 0;

		if (!is_first)
			character_width += character->get_leading_space();
		is_first = false;
		character_width += character->get_width();
		if (text[1] != 0)
			character_width += character->get_trailing_space();
		width += character_width;
		if (width >= x)
		{
			if (width - x < character_width / 2)
				return column + 1;
			return column;
		}
		column++;
		text++;
	}
	return column;
}

VA(0x0071bee0, 0x220)
bool t_font::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version >= k_version_limit)
	{
		m_first_character = version & 0xff;
		m_height = version >> 8;
		version = 0;
	}
	else
	{
		m_first_character = stream.sbumpc();
		m_height = stream.sbumpc();
	}
	m_max_character_width = stream.sbumpc();
	m_base_line = stream.sbumpc();
	m_character_count = stream.sbumpc();

	// Retail bug: this frees an array as if it were one object. The game reads each font once, so
	// that it never gets here.
	if (m_characters != NULL)
		delete m_characters;
	m_characters = new t_font_bitmap[m_character_count];
	if (m_characters == NULL)
		return false;

	for (int i = 0; i < m_character_count; i++)
	{
		if (!m_characters[i].read(stream, version))
			return false;
	}
	return true;
}

// Dead in retail (never called).
bool t_font::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, 1);
	stream.sputc(m_first_character);
	stream.sputc(m_height);
	stream.sputc(m_max_character_width);
	stream.sputc(m_base_line);
	stream.sputc(m_character_count);
	for (int i = 0; i < m_character_count; i++)
	{
		if (!m_characters[i].write(stream))
			return false;
	}
	return true;
}

VA(0x0071c100, 0x4dc)
int t_font::wrap_text(t_string_vector& result, char const* text, int width) const
{
	std::string          line;
	std::string          word;
	int                  line_width = 0;
	int                  widest = 0;
	int                  trailing_space = 0;
	t_font_bitmap const* space = get_character(' ');
	t_font_bitmap const* character;

	result.clear();
	assert(width >= 0); // the debug build has an assertion here; its condition is ours
	while (*text != 0)
	{
		word = "";

		int gap = trailing_space;
		int word_width = 0;

		trailing_space = 0;
		while (*text == ' ')
		{
			if (word_width > 0)
				word_width += space->get_leading_space();
			else if (line_width > 0)
				gap += space->get_leading_space();
			word_width += trailing_space;
			word_width += space->get_width();
			trailing_space = space->get_trailing_space();
			word += *text++;
		}

		if (*text == '\n')
		{
			if (line_width > widest)
				widest = line_width;
			text++;
			result.push_back(line);
			line = "";
			line_width = 0;
			trailing_space = 0;
			continue;
		}

		while (*text != 0 && *text != ' ' && *text != '\n')
		{
			character = get_character(*text);
			if (word_width > 0)
				word_width += character->get_leading_space();
			else if (line_width > 0)
				gap += character->get_leading_space();
			word_width += trailing_space;
			word_width += character->get_width();
			trailing_space = character->get_trailing_space();
			word += *text++;
		}

		gap += word_width;
		if (line_width + gap <= width)
		{
			line_width += gap;
			line += word;
			continue;
		}

		if (line_width > 0)
		{
			if (line_width > widest)
				widest = line_width;
			result.push_back(line);
			while (!word.empty() && word[0] == ' ')
			{
				word_width -= space->get_width();
				word.erase(0, 1);
				if (word.length() > 0)
				{
					word_width -= space->get_trailing_space();
					word_width -= get_character(word[0])->get_leading_space();
				}
			}
		}
		// A word that is too long for a line is broken anywhere.
		while (word_width > width && word.length() > 1)
		{
			text--;
			character = get_character(*text);
			word.erase(word.length() - 1, 1);
			word_width -= character->get_leading_space() + character->get_width();
			trailing_space = get_character(text[-1])->get_trailing_space();
			word_width -= trailing_space;
		}
		line = word;
		line_width = word_width;
	}

	if (line_width > widest)
		widest = line_width;
	if (line_width > 0)
		result.push_back(line);
	return widest;
}

int t_font::longest_word_length(char const* text) const
{
	int longest = 0;

	while (*text != 0)
	{
		while (*text == ' ' || *text == '\n')
			text++;

		int width = 0;

		while (*text != 0 && *text != ' ' && *text != '\n')
		{
			t_font_bitmap const* character = get_character(*text);

			if (width > 0)
				width += character->get_leading_space();
			width += character->get_width() + character->get_trailing_space();
			text++;
		}
		if (width > longest)
			longest = width;
	}
	return longest;
}

VA(0x0071c5e0, 0xf2)
int t_font::wrap_text(t_string_vector& result, char const* text, int width, int max_width) const
{
	int longest = longest_word_length(text);

	assert(width >= 0); // the debug build has an assertion here; its condition is ours

	if (max_width < 0)
		max_width = 0;
	if (longest > max_width)
		longest = max_width;
	if (width < longest)
		width = longest;

	while (true)
	{
		int result_width = wrap_text(result, text, width);

		// A text of nothing but line breaks has no width, and 0 would stay 0 below.
		if (result.size() == 1 || result_width == 0)
			return result_width;

		int line_count = result.size();

		if (width >= max_width || line_count * m_height * 4 <= width)
			return result_width;
		width = width * 3 / 2;
		if (width > max_width)
			width = max_width;
	}
}

VA(0x0071c6e0, 0x107)
void t_font::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, t_string_vector const& text,
                     unsigned short color, bool has_drop_shadow, unsigned short drop_shadow_color) const
{
	t_screen_point point = rect.top_left();

	if (rect.width() <= 0 || rect.height() <= 0)
		return;

	for (t_string_vector::const_iterator line = text.begin(); line != text.end(); line++)
	{
		if (point.y + m_height > rect.bottom)
			return;

		bool        is_first = true;
		char const* ptr = line->c_str();

		while (*ptr != 0)
		{
			t_font_bitmap const* character = get_character(*ptr);

			if (!is_first)
				point.x += character->get_leading_space();
			is_first = false;
			if (point.x + character->get_width() > rect.right)
				break;
			character->draw_to(bitmap, point, color, has_drop_shadow, drop_shadow_color);
			point.x += character->get_width() + character->get_trailing_space();
			ptr++;
		}
		point.x = rect.left;
		point.y += m_height;
	}
}

VA(0x0071c7f0, 0x107)
void t_font::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, char const* text, unsigned short color,
                     bool has_drop_shadow, unsigned short drop_shadow_color) const
{
	t_string_vector lines;

	wrap_text(lines, text, rect.width());
	draw_to(bitmap, rect, lines, color, has_drop_shadow, drop_shadow_color);
}

VA(0x0071c900, 0xfc)
int t_font::get_wrapped_height(char const* text, int width) const
{
	t_string_vector lines;

	wrap_text(lines, text, width);
	return lines.size() * m_height;
}
