// Gives the player the key for the border gates and border guards of its color.
#ifndef ADV_KEYMASTER_TENT_H
#define ADV_KEYMASTER_TENT_H

#include <string>

#include "fixed_ints.h"
#include "single_use_object.h"

class t_adv_keymaster_tent : public t_single_use_object
{
public:
	t_adv_keymaster_tent(std::string const& model_name, t_qualified_adv_object_type const& type);

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const;

	i32 get_guard_color() const
	{
		return m_guard_color;
	}

protected:
	virtual std::string get_balloon_help() const;
	virtual void        visit(t_hero* hero);

private:
	i32 m_guard_color;
};

#endif
