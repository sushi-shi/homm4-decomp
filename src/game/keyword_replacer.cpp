#include "precompiled.h"

#include "keyword_replacer.h"

#include <assert.h>
#include <ctype.h>
#include <string.h>

#include "creature_traits.h"
#include "external_string.h"
#include "format_string.h"
#include "material_array.h"
#include "material_names.h"
#include "replace_keywords.h"
#include "skill.h"
#include "skill_properties.h"

DATA_AT(0x00abdd28)
t_external_string const k_text_and("and.dialog");
DATA_AT(0x00abdd10)
static t_external_string const k_text_the("the.dialog");

VA(0x0074e590, 0xfa)
t_keyword_replacer::~t_keyword_replacer()
{
}

VA(0x0074e690, 0x441)
void t_keyword_replacer::add_material(int amount, t_material material)
{
	std::string amount_text;

	format_string("%i", amount).swap(amount_text);

	std::string name = k_material_name[material];
	std::string text = amount_text;

	text += ' ';
	text += name;
	m_material_count++;
	add_to_list("%material_name_list", m_material_count, name);
	add_to_list("%material_list", m_material_count, text);
	m_replacements["%material"].swap(text);
	m_replacements["%material_amount"].swap(amount_text);
	m_replacements["%material_name"].swap(name);
}

VA(0x0074eae0, 0x2e)
void t_keyword_replacer::add_materials(t_material_array const& materials)
{
	for (int i = k_material_count - 1; i >= 0; i--)
	{
		if (materials[i] > 0)
			add_material(materials[i], static_cast<t_material>(i));
	}
}

VA(0x0074eb10, 0x552)
void t_keyword_replacer::add_creature(int count, t_creature_type type, bool approximate)
{
	std::string name;
	std::string text;
	std::string the_text;

	if (approximate)
	{
		get_creature_name(type, 2, false, false).swap(name);
		get_army_size_name(count, k_article_indefinite).swap(text);
		text += ' ';
		text += name;
		get_army_size_name(count, k_article_definite).swap(the_text);
		the_text += ' ';
		the_text += name;
	}
	else
	{
		get_creature_name(type, count, false, false).swap(name);
		format_string("%i ", count).swap(text);
		text += name;
		if (count == 1)
			get_creature_name(type, 1, true, false).swap(the_text);
		else
		{
			the_text = k_text_the;
			the_text += format_string(" %i ", count);
			the_text += name;
		}
	}
	m_creature_count++;
	m_replacements["%creature_name"] = get_creature_name(type, 2, false, false);
	add_to_list("%creatures", m_creature_count, text);
	add_to_list("%the_creatures", m_creature_count, the_text);
}

VA(0x0074f070, 0x25c)
void t_keyword_replacer::add_hero_to_creature_list(std::string const& name)
{
	m_creature_count++;
	m_replacements["%creature_name"] = name;
	add_to_list("%creatures", m_creature_count, name);
	add_to_list("%the_creatures", m_creature_count, name);
}

// The new name goes in front, so a list is built from its end: "ore", "wood and
// ore", "gold, wood and ore".
VA(0x0074f2d0, 0x241)
void t_keyword_replacer::add_to_list(std::string const& keyword, int count, std::string const& name)
{
	if (count == 1)
	{
		m_replacements[keyword] = name;
		return;
	}

	t_replacements::iterator list = m_replacements.find(keyword);

	assert(list != m_replacements.end());

	std::string text = name;

	if (count == 2)
	{
		text += ' ';
		text += k_text_and;
		text += ' ';
	}
	else
		text += ", ";
	text += list->second;
	list->second.swap(text);
}

// "%capitalize_creatures" is "%creatures" with a capital at each word.
DATA_AT(0x00abdd00)
static std::string const k_capitalize_prefix = "%capitalize_";

VA(0x0074f600, 0x1c5)
std::string capitalize_words(std::string const& text)
{
	bool        at_start = true;
	std::string result;

	result.resize(text.size());
	for (int i = 0; i < text.size(); i++)
	{
		if (at_start)
			result[i] = toupper(text[i]);
		else
			result[i] = text[i];
		at_start = isspace(text[i]) != 0;
	}
	return result;
}

// A capital after the percent sign, "%Creatures", gives a capital to the first word only.
VA(0x0074f7d0, 0x35e)
std::string t_keyword_replacer::replace_word(std::string const& word) const
{
	if (word[0] != '%')
		return word;
	if (strcmp(word.c_str(), "%%") == 0)
		return "%";

	std::string keyword = word;
	bool        capitalize;

	if (string_insensitive_compare(k_capitalize_prefix, keyword.substr(0, k_capitalize_prefix.size())) == 0)
	{
		keyword.erase(1, k_capitalize_prefix.size() - 1);
		capitalize = true;
	}
	else
		capitalize = false;

	t_replacements::const_iterator replacement = m_replacements.find(keyword);

	if (replacement == m_replacements.end())
		return word;

	std::string result = replacement->second;

	if (isupper(keyword[1]) && !result.empty())
		result[0] = toupper(result[0]);
	if (capitalize)
		result = capitalize_words(result);
	return result;
}

static bool is_character_part_of_word(char character)
{
	return isalnum(character) || character == '_' || character == '%';
}

VA(0x0074fb30, 0x23d)
std::string t_keyword_replacer::operator()(std::string const& text) const
{
	for (int i = 0; i < k_capitalize_prefix.size(); i++)
		assert(is_character_part_of_word(k_capitalize_prefix[i]));

	std::string                 result;
	std::string::const_iterator character = text.begin();
	std::string::const_iterator end = text.end();

	result.reserve(text.size());
	while (character != end)
	{
		while (character != end && !is_character_part_of_word(*character))
			result += *character++;
		if (character == end)
			break;

		std::string word;

		while (character != end && is_character_part_of_word(*character))
			word += *character++;
		result += replace_word(word);
	}
	return result;
}

VA(0x0074fd70, 0x20a)
std::string replace_keywords(std::string const& text, std::string const& keyword, std::string const& replacement)
{
	t_keyword_replacer replacer;

	replacer.add_keyword(keyword, replacement);
	return replacer(text);
}

VA(0x0074ff80, 0x1f9)
std::string replace_keywords(std::string const& text, std::string const& keyword_1, std::string const& replacement_1,
                             std::string const& keyword_2, std::string const& replacement_2)
{
	t_keyword_replacer replacer;

	replacer.add_keyword(keyword_1, replacement_1);
	replacer.add_keyword(keyword_2, replacement_2);
	return replacer(text);
}

VA(0x00750180, 0x260)
std::string replace_keywords(std::string const& text, std::string const& keyword_1, std::string const& replacement_1,
                             std::string const& keyword_2, std::string const& replacement_2,
                             std::string const& keyword_3, std::string const& replacement_3)
{
	t_keyword_replacer replacer;

	replacer.add_keyword(keyword_1, replacement_1);
	replacer.add_keyword(keyword_2, replacement_2);
	replacer.add_keyword(keyword_3, replacement_3);
	return replacer(text);
}

VA(0x007503e0, 0x204)
std::string replace_keywords(std::string const& text, int amount, t_material material)
{
	t_keyword_replacer replacer;

	replacer.add_material(amount, material);
	return replacer(text);
}

VA(0x007505f0, 0x20c)
std::string replace_keywords(std::string const& text, t_material_array const& materials)
{
	t_keyword_replacer replacer;

	replacer.add_materials(materials);
	return replacer(text);
}

VA(0x00750800, 0x209)
std::string replace_keywords(std::string const& text, int count, t_creature_type type, bool approximate)
{
	t_keyword_replacer replacer;

	replacer.add_creature(count, type, approximate);
	return replacer(text);
}

VA(0x00750a10, 0x3a)
std::string replace_keywords(std::string const& text, t_skill_type type, t_skill_mastery mastery)
{
	return replace_keywords(text, t_skill(type, mastery));
}

VA(0x00750a50, 0x115)
std::string replace_keywords(std::string const& text, t_skill const& skill)
{
	return replace_keywords(text, "%skill_name", get_name(skill));
}
