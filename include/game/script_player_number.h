// The number of a player.
#ifndef SCRIPT_PLAYER_NUMBER_H
#define SCRIPT_PLAYER_NUMBER_H

#include "fixed_ints.h"
#include "script_targeted_expression.h"

class t_script_player_number : public t_script_targeted_numeric_expression<t_script_player_target>
{
public:
#if HOMM4_FIX_BUGS
	virtual i32 evaluate(t_expression_context_hero const& context) const;
	virtual i32 evaluate(t_expression_context_town const& context) const;
	virtual i32 evaluate(t_expression_context_object const& context) const;
	virtual i32 evaluate(t_expression_context_army const& context) const;
#endif
	virtual i32 evaluate(t_expression_context_global const& context) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_player_number>
	: public t_script_numeric_expression_base<k_script_numeric_player_number, t_script_player_number>
{
};

#endif
