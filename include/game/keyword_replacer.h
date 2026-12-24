// Puts words in the place of the keywords of a text. A keyword begins with a percent sign.
#ifndef KEYWORD_REPLACER_H
#define KEYWORD_REPLACER_H

#include <map>
#include <string>

#include "string_insensitive_compare.h"

struct t_skill;
class t_material_array;

enum t_creature_type;
enum t_material;

class t_keyword_replacer
{
public:
	t_keyword_replacer()
	{
		m_list_size = 0;
		m_unknown_8 = 0;
	}
	virtual ~t_keyword_replacer();

	virtual void add_material(int amount, t_material material);

	void add(std::string const& keyword, std::string const& replacement)
	{
		m_replacements[keyword] = replacement;
	}
	void add_creature(int count, t_creature_type type, bool living);
	void add_hero_to_creature_list(std::string const& name);
	void add_materials(t_material_array const& materials);
	void add_to_list(std::string const& name, int count, std::string const& names);

	std::string operator()(std::string const& text) const;

protected:
	typedef std::map<std::string, std::string, t_string_insensitive_less> t_replacements;

	std::string replace_word(std::string const& word) const;

	int            m_list_size; // the two names are guesses
	int            m_unknown_8;
	t_replacements m_replacements;
};

std::string replace_keywords(std::string const& text, t_skill const& skill);
std::string replace_keywords(std::string const& text, std::string const& keyword, std::string const& replacement);

#endif
