// Training grounds raise the attack of every hero who comes for the first time.
#ifndef ADV_TRAINING_GROUNDS_H
#define ADV_TRAINING_GROUNDS_H

#include "single_use_object.h"

class t_adv_training_grounds : public t_single_use_object
{
public:
	t_adv_training_grounds(std::string const& model_name);

	virtual std::string add_icons(t_basic_dialog* dialog, std::string const& text, std::vector<t_hero*> const& heroes);
	virtual float       ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual void        visit(t_hero* hero);
}; // SIZE(t_adv_training_grounds, 0x5c)

#endif
