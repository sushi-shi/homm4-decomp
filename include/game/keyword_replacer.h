// Puts words in the place of the keywords of a text. A keyword begins with a percent sign.
#ifndef KEYWORD_REPLACER_H
#define KEYWORD_REPLACER_H

#include <map>
#include <string>

#include "fixed_ints.h"
#include "string_insensitive_compare.h"

class t_material_array;

enum t_creature_type : i32;
enum t_material : i32;

class t_keyword_replacer
{
public:
	t_keyword_replacer()
	{
		m_material_count = 0;
		m_creature_count = 0;
	}
	virtual ~t_keyword_replacer();

	// Puts the material in front of the lists: "10 gold, 5 wood and 3 ore".
	virtual void add_material(i32 amount, t_material material);

	void add_keyword(std::string const& keyword, std::string const& replacement)
	{
		m_replacements[keyword] = replacement;
	}
	void add_creature(i32 count, t_creature_type type, bool approximate); // "several" for the number
	void add_hero_to_creature_list(std::string const& name);
	void add_materials(t_material_array const& materials);
	void add_to_list(std::string const& keyword, i32 count, std::string const& name); // `count` with this one

	std::string operator()(std::string const& text) const;

protected:
	typedef std::map<std::string, std::string, t_string_insensitive_less> t_replacements;

	std::string replace_word(std::string const& word) const;

	i32            m_material_count; // in the lists of the names so far
	i32            m_creature_count;
	t_replacements m_replacements;
};

#endif
