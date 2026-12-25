// A whirlpool takes a ship to another whirlpool, which costs a part of the army.
//
// Evidence: the debug map has the class.
#ifndef ADV_WHIRLPOOL_H
#define ADV_WHIRLPOOL_H

#include <string>

#include "gateway_base.h"

class t_adv_whirlpool : public t_gateway_base
{
public:
	t_adv_whirlpool(std::string const& model_name);

	virtual void activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                              t_adventure_frame* frame);
	virtual void destroy();
	virtual void place(t_adventure_map& map, t_adv_map_point const& point);

private:
	void cause_damage_to_army(t_army* army);
}; // SIZE(t_adv_whirlpool, 0x68)

#endif
