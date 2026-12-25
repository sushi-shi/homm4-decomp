// Tells a player which creatures an enemy hero has won over before a combat, by
// charm or by diplomacy.
//
// Evidence: the name of the header is ours; the unit stands in the order of the names between
// dump_entire_map_image and enum_map.
#ifndef ENEMY_CHARM_RESULT_H
#define ENEMY_CHARM_RESULT_H

#include "counted_ptr.h"

class t_creature_array;
class t_hero;
class t_network_message;
class t_player;
class t_window;

void receive_enemy_charm_result(t_counted_ptr<t_network_message> message, t_window* window);
// The player may sit at another computer. The hero is the one that the creatures have joined.
void show_enemy_charm_result(t_player* player, bool is_charm, t_hero* hero, t_creature_array& creatures, t_window* window);
void show_enemy_charm_result(bool is_charm, t_hero* hero, t_creature_array const& creatures, t_window* window);

#endif
