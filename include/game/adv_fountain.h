// A fountain gives the heroes of an army a spell that lasts until the next combat is over.
#ifndef ADV_FOUNTAIN_H
#define ADV_FOUNTAIN_H

#include "owned_adv_object.h"

class t_adv_fountain : public t_stationary_adventure_object
{
public:
	t_adv_fountain(std::string const& model_name);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
}; // SIZE(t_adv_fountain, 0x58)

#endif
