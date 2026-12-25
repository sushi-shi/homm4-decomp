#include "precompiled.h"

#include "script_player_number.h"

#include "va.h"

// Always 0, whoever the player is.
int t_script_player_number::evaluate(t_expression_context_global const& context) const
{
	return 0;
}
