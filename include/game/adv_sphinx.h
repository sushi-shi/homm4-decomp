// A hero gets experience there, and more in each further one. The game calls it Dream Teacher.
#ifndef ADV_SPHINX_H
#define ADV_SPHINX_H

#include <string>
#include <vector>

#include "fixed_ints.h"
#include "single_use_object.h"

class t_adv_sphinx : public t_single_use_object
{
public:
	t_adv_sphinx(std::string const& model_name);

	virtual std::string add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const;
	virtual bool        are_all_heroes_ineligible(t_army* army) const;
	virtual void        visit(t_hero* hero);
};

#endif
