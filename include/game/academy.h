// An academy gives experience to every hero who comes for the first time.
#ifndef ACADEMY_H
#define ACADEMY_H

#include "single_use_object.h"

class t_academy : public t_single_use_object
{
public:
	t_academy(std::string const& model_name);

protected:
	virtual std::string add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool        are_all_heroes_ineligible(t_army* army) const;
	virtual void        visit(t_hero* hero);
}; // SIZE(t_academy, 0x5c)

#endif
