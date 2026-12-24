// Tells a player whose creatures or hero an enemy wanted to charm in a combat what came of it.
//
// Evidence: the name of the header is ours; the unit stands in the order of the names between dump_entire_map_image and
// enum_map.
#ifndef ENEMY_CHARM_RESULT_H
#define ENEMY_CHARM_RESULT_H

#include "counted_ptr.h"

class t_network_message;
class t_window;

void receive_enemy_charm_result(t_counted_ptr<t_network_message> message, t_window* window);

#endif
