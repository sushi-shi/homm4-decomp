// Combats between the players of a network game.
//
// Evidence: the names of the functions are those of homm4-symbols.
#ifndef NETWORK_COMBAT_H
#define NETWORK_COMBAT_H

#include <streambuf>

class t_adventure_frame;
class t_artifact_list;
class t_combat_context;
class t_creature_array;
class t_saved_combat;
struct t_combat_escape_data;

enum t_combat_result;

// False if the other computer does not answer.
bool send_combat_start(unsigned long player_id, t_combat_context const& context, t_combat_escape_data const& escape_data, long seed,
                       t_saved_combat const* saved_combat);
bool receive_combat_start(t_adventure_frame* frame, std::streambuf& stream); // and fights the combat

// For the computer that has the adventure map. The armies and their losses are those of the
// attacker and the defender.
bool send_combat_results(unsigned long player_id, t_creature_array** armies, t_creature_array const* losses, t_combat_result result,
                         t_artifact_list const& artifacts);
bool receive_combat_results(t_combat_context& context, std::streambuf& stream, t_combat_result& result, t_artifact_list& artifacts);

#endif
