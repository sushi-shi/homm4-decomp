// Runs a combat from its start to its end.
#ifndef RUN_COMBAT_H
#define RUN_COMBAT_H

#include "army.h"
#include "combat_result.h"
#include "counted_ptr.h"

class t_combat_context;

void on_combat_end(t_combat_context& context, t_combat_result result, t_counted_ptr<t_army> new_army);
void run_combat(t_combat_context& context, bool unknown_1, bool unknown_2);

#endif
