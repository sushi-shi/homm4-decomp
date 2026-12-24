// Puts the name and the like of a hero in the place of the keywords of a text.
//
// Evidence: only the functions that the units matched so far use are declared.
#ifndef HERO_KEYWORD_REPLACER_H
#define HERO_KEYWORD_REPLACER_H

#include "keyword_replacer.h"
#include "spell.h"

#include <string>
#include <vector>

class t_abstract_creature;
class t_abstract_grail_data_source;
class t_artifact;
class t_hero;

// Evidence: partial, without most of what it adds.
class t_hero_keyword_replacer : public t_keyword_replacer
{
public:
	void add_hero(t_hero const* hero);
};

std::string replace_keywords(std::string const& text, t_hero const* hero);
std::string replace_keywords(std::string const& text, std::vector<t_hero*> const& heroes);
std::string replace_keywords(std::string const& text, t_abstract_creature const* caster, t_spell spell,
                             t_abstract_grail_data_source const& grail_data, t_artifact const* artifact);

#endif
