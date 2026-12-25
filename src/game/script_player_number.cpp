#include "precompiled.h"

#include "script_player_number.h"

#include "va.h"

// Retail bug: this is 0 for every player, although the campaign editor calls it "Player ID".
// "Medusa Hunter" in the Nature campaign is a quest for the player who killed the medusas:
// `player(current) == $who_killed_medusas`. The variable is -1 before and 0 after the fight, so the
// quest is done for everybody once somebody has killed them.
//
// Evidence: `xor eax, eax` in the table of virtual functions of 1.0 (0x007aaed0), 2.2 (0x0064b300)
// and Complete (0x00826190).
int t_script_player_number::evaluate(t_expression_context_global const& context) const
{
	return 0;
}
