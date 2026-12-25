// Functions that put words in the place of the keywords of a text, for texts with few of them.
//
// Evidence: the numbers of the initializers in the debug build. The map of t_keyword_replacer is
// counted in units that use the class, and with few exceptions not in those that only call these
// functions. The name is ours, after the functions.
#ifndef REPLACE_KEYWORDS_H
#define REPLACE_KEYWORDS_H

#include <string>
#include <vector>

struct t_skill;
class t_abstract_creature;
class t_abstract_grail_data_source;
class t_artifact;
class t_external_string;
class t_hero;
class t_material_array;

enum t_creature_type;
enum t_material;
enum t_skill_mastery;
enum t_skill_type;
enum t_spell;

extern t_external_string const k_text_and;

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
std::string replace_keywords(std::string const& text, t_artifact const& artifact);
std::string replace_keywords(std::string const& text, t_hero const* hero);
std::string replace_keywords(std::string const& text, std::vector<t_hero*> const& heroes);
std::string replace_keywords(std::string const& text, t_abstract_creature const* caster, t_spell spell,
                             t_abstract_grail_data_source const& grail_data, t_artifact const* artifact);

#endif
