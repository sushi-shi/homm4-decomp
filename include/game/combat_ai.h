// The computer player in a combat.
//
// Evidence: partial, only what ai_combat_data_cache asks for.
#ifndef COMBAT_AI_H
#define COMBAT_AI_H

class t_combat_creature;

bool threatens_enemies(t_combat_creature const& creature);

#endif
