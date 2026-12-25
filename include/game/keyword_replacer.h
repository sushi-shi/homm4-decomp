// Puts words in the place of the keywords of a text. A keyword begins with a percent sign.
#ifndef KEYWORD_REPLACER_H
#define KEYWORD_REPLACER_H

#include <map>
#include <string>

#include "string_insensitive_compare.h"

struct t_skill;
class t_external_string;
class t_material_array;

enum t_creature_type;
enum t_material;
enum t_skill_mastery;
enum t_skill_type;

extern t_external_string const k_text_and;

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
	virtual void add_material(int amount, t_material material);

	void add_keyword(std::string const& keyword, std::string const& replacement)
	{
		m_replacements[keyword] = replacement;
	}
	void add_creature(int count, t_creature_type type, bool approximate); // "several" for the number
	void add_hero_to_creature_list(std::string const& name);
	void add_materials(t_material_array const& materials);
	void add_to_list(std::string const& keyword, int count, std::string const& name); // `count` with this one

	std::string operator()(std::string const& text) const;

protected:
	typedef std::map<std::string, std::string, t_string_insensitive_less> t_replacements;

	std::string replace_word(std::string const& word) const;

	int            m_material_count; // in the lists of the names so far
	int            m_creature_count;
	t_replacements m_replacements;
};

std::string capitalize_words(std::string const& text); // a capital at each word
std::string replace_keywords(std::string const& text, std::string const& keyword, std::string const& replacement);
std::string replace_keywords(std::string const& text, std::string const& keyword_1, std::string const& replacement_1,
                             std::string const& keyword_2, std::string const& replacement_2);
std::string replace_keywords(std::string const& text, std::string const& keyword_1, std::string const& replacement_1,
                             std::string const& keyword_2, std::string const& replacement_2,
                             std::string const& keyword_3, std::string const& replacement_3);
std::string replace_keywords(std::string const& text, int amount, t_material material);
std::string replace_keywords(std::string const& text, t_material_array const& materials);
std::string replace_keywords(std::string const& text, int count, t_creature_type type, bool approximate);
std::string replace_keywords(std::string const& text, t_skill_type type, t_skill_mastery mastery);
std::string replace_keywords(std::string const& text, t_skill const& skill);

#endif
