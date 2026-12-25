#include "precompiled.h"

#include "script_player_number.h"

// Retail bug: this is 0 for every player, although the campaign editor calls it "Player ID".
// "Medusa Hunter" in the Nature campaign is a quest for the player who killed the medusas:
// `player(current) == $who_killed_medusas`. The variable is -1 before and 0 after the fight, so the
// quest is done for everybody once somebody has killed them.
int t_script_player_number::evaluate(t_expression_context_global const& context) const
{
	return 0;
}
