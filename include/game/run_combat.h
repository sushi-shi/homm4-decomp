// Runs a combat from its start to its end.
#ifndef RUN_COMBAT_H
#define RUN_COMBAT_H

#include "army.h"
#include "combat_result.h"
#include "counted_ptr.h"

class t_combat_context;
class t_creature_array;
class t_network_message;

// The army that a combat has created can be 0.
void on_combat_end(t_combat_context& context, t_combat_result result, t_counted_ptr<t_army> new_army);
// A defender who gives up loses everything without a fight. A quick combat is not shown.
void run_combat(t_combat_context& context, bool defender_gives_up, bool is_quick_combat);
void run_result_scripts(t_combat_context& context, t_creature_array const* losses, t_combat_result result);
// Tells another player who attacks this one whether the combat may be a quick one.
void send_quick_combat_response(t_network_message* question);

#endif
