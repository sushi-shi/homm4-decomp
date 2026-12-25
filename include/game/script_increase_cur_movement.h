// The action that gives an army more movement for this day.
#ifndef SCRIPT_INCREASE_CUR_MOVEMENT_H
#define SCRIPT_INCREASE_CUR_MOVEMENT_H

#include "script_army_adjustment_action.h"

class t_script_increase_cur_movement : public t_script_army_adjustment_action<unsigned char>
{
protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;
	virtual void do_action(t_creature_array* army, t_counted_ptr<t_script_action_execution_context>& execution) const;
}; // SIZE(t_script_increase_cur_movement, 0x10)

template <>
class t_script_action<k_script_increase_cur_movement>
	: public t_script_action_base<k_script_increase_cur_movement, t_script_increase_cur_movement>
{
};

#endif
