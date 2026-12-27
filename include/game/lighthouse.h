// The ships of its owner's whole team go farther, by the same distance for one lighthouse or more.
#ifndef LIGHTHOUSE_H
#define LIGHTHOUSE_H

#include <string>

#include "fixed_ints.h"
#include "owned_scriptable_adv_object.h"

class t_lighthouse : public t_owned_scriptable_adv_object
{
public:
	t_lighthouse(std::string const& model_name)
		: t_owned_scriptable_adv_object(model_name)
	{
	}

	virtual void  activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                t_adventure_frame* frame);
	virtual float ai_value(t_adventure_ai const& ai, t_creature_array const& army, i32 move_cost) const;
	virtual void  place(t_adventure_map& map, t_adv_map_point const& point);
	virtual bool  read_from_map(std::streambuf& stream, t_progress_handler* handler);
	virtual void  set_owner(i32 player_number);
};

#endif
