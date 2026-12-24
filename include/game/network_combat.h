// Combats between the players of a network game.
//
// Evidence: partial. The name of the function is that of homm4-symbols.
#ifndef NETWORK_COMBAT_H
#define NETWORK_COMBAT_H

class t_combat_context;
class t_saved_combat;
struct t_combat_escape_data;

// False if the other computer does not answer.
bool send_combat_start(unsigned long player_id, t_combat_context const& context, t_combat_escape_data const& escape_data, int seed,
                       t_saved_combat const* saved_combat);

#endif
