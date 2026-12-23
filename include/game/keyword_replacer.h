// Puts names and numbers in the place of the keywords of a text, such as %creature.
#ifndef KEYWORD_REPLACER_H
#define KEYWORD_REPLACER_H

#include <string>

std::string replace_keywords(std::string const& text, std::string const& keyword, std::string const& replacement);

#endif
