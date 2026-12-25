// Each hero gets one point of speed there.
//
// Evidence: the debug map has the class.
#ifndef ADV_MERCENARY_CAMP_H
#define ADV_MERCENARY_CAMP_H

#include <string>
#include <vector>

#include "single_use_object.h"

class t_adv_mercenary_camp : public t_single_use_object
{
public:
	t_adv_mercenary_camp(std::string const& model_name);

	virtual std::string add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void        visit(t_hero* hero);
}; // SIZE(t_adv_mercenary_camp, 0x5c)

#endif
