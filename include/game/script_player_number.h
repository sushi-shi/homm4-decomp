// The number of a player.
#ifndef SCRIPT_PLAYER_NUMBER_H
#define SCRIPT_PLAYER_NUMBER_H

#include "script_targeted_expression.h"

class t_script_player_number : public t_script_targeted_numeric_expression<t_script_player_target>
{
public:
	virtual int evaluate(t_expression_context_global const& context) const;
}; // SIZE(t_script_player_number, 0xc)

template <>
class t_script_numeric_expression<k_script_numeric_player_number>
	: public t_script_numeric_expression_base<k_script_numeric_player_number, t_script_player_number>
{
};

#endif
