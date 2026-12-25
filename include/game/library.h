// A library is a war institute for the skills of magic.
#ifndef LIBRARY_H
#define LIBRARY_H

#include "war_institute.h"

class t_library : public t_war_institute
{
public:
	t_library(std::string const& model_name);

	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual float ai_value_to_hero(t_hero const* hero, t_creature_array const* army) const;
}; // SIZE(t_library, 0x6c)

#endif
