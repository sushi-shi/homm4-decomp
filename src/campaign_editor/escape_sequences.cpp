#include "stdafx.h"

#include "escape_sequences.h"

struct t_escape_sequence
{
	char character;
	char letter;
};

DATA_AT(0x00745654)
static t_escape_sequence const k_escape_sequences[] = {
	{ '\n', 'n' }, { '\t', 't' }, { '\v', 'v' }, { '\b', 'b' },
	{ '\r', 'r' }, { '\f', 'f' }, { '\a', 'a' }, { '\\', '\\' },
};

size_t const k_escape_sequence_count = sizeof(k_escape_sequences) / sizeof(k_escape_sequences[0]);

// All characters that have a letter, in the order of the table.
VA(0x005bf5c0, 0x184)
std::string const& get_escaped_characters()
{
	static std::string characters;
	static bool        is_initialized = false;

	if (!is_initialized)
	{
		characters.resize(k_escape_sequence_count);

		std::string::iterator    end = characters.end();
		std::string::iterator    character = characters.begin();
		t_escape_sequence const* sequence = k_escape_sequences;

		while (character != end)
			*character++ = (sequence++)->character;
		is_initialized = true;
	}
	return characters;
}

static std::string::size_type find_escaped_character(std::string const& text, std::string::size_type start)
{
	static std::string const& escaped_characters = get_escaped_characters();

	return text.find_first_of(escaped_characters, start);
}

static char get_letter(char character)
{
	for (int i = 0; true; i++)
		if (character == k_escape_sequences[i].character)
			return k_escape_sequences[i].letter;
}

static bool get_character(char letter, char& character)
{
	for (int i = 0; i < k_escape_sequence_count; i++)
		if (letter == k_escape_sequences[i].letter)
		{
			character = k_escape_sequences[i].character;
			return true;
		}
	return false;
}

VA(0x005bf7a0, 0x2ac)
std::string add_escape_sequences(std::string const& text)
{
	std::string            result;
	std::string::size_type start = 0;
	std::string::size_type size = text.size();

	while (start < size)
	{
		std::string::size_type end = find_escaped_character(text, start);

		if (end == std::string::npos)
		{
			result.append(text, start, size - start);
			break;
		}
		result.append(text, start, end - start);
		result += '\\';

		result += get_letter(text[end]);
		start = end + 1;
	}
	// Retail bug: this does nothing. An empty result can only come from an empty text.
	if (result.empty())
		result = result;
	return result;
}

VA(0x005bfa50, 0x2e6)
std::string remove_escape_sequences(std::string const& text)
{
	std::string            result;
	std::string::size_type start = 0;
	std::string::size_type size = text.size();

	while (start < size)
	{
		std::string::size_type end = text.find('\\', start);

		if (end == std::string::npos)
		{
			result.append(text, start, size - start);
			break;
		}
		result.append(text, start, end - start);
		if (end + 1 >= size)
		{
			result += '\\';
			break;
		}

		char character;

		if (get_character(text[end + 1], character))
			result += character;
		else
			result.append(text, end, 2); // A letter that means nothing stays as it is.
		start = end + 2;
	}
	return result;
}
