// The spells that a map makes more or less important for the computer players.
#ifndef SPELL_AI_IMPORTANCE_MAP_H
#define SPELL_AI_IMPORTANCE_MAP_H

#include <map>
#include <streambuf>

#include "ai_importance.h"
#include "spell.h"

// It has no spells of normal importance.
class t_spell_ai_importance_map : public std::map<t_spell, t_ai_importance>
{
public:
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
}; // SIZE(t_spell_ai_importance_map, 0x10)

#endif
