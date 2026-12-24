#include "precompiled.h"

#include "script_player_number.h"

#include "va.h"

// Dead in retail (never finished): the number of the player is always 0.
int t_script_player_number::evaluate(t_expression_context_global const& context) const
{
	return 0;
}
