// Puts the name and the like of a hero in the place of the keywords of a text.
//
// Evidence: only the functions that the units matched so far use are declared.
#ifndef HERO_KEYWORD_REPLACER_H
#define HERO_KEYWORD_REPLACER_H

#include <string>
#include <vector>

class t_hero;

std::string replace_keywords(std::string const& text, t_hero const* hero);
std::string replace_keywords(std::string const& text, std::vector<t_hero*> const& heroes);

#endif
