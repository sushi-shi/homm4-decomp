// Lets an army through whose player was at the keymaster's tent of its color, and is
// gone then with its chains.
//
// Evidence: the debug map has the class.
#ifndef ADV_BORDER_GUARD_H
#define ADV_BORDER_GUARD_H

#include <streambuf>
#include <string>

#include "stationary_adventure_object.h"

class t_adv_border_guard : public t_stationary_adventure_object
{
public:
	t_adv_border_guard(std::string const& model_name, t_qualified_adv_object_type const& type);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
	                               t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const;
	virtual bool  read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool  write(std::streambuf& stream) const;

private:
	int m_color;
}; // SIZE(t_adv_border_guard, 0x5c)

void remove_chains(t_adventure_object& object); // that hang on the object, and on each other

#endif
