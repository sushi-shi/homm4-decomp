// Tells a player that creatures of theirs have joined an enemy.
#ifndef SHOW_ENEMY_CHARM_RESULT_H
#define SHOW_ENEMY_CHARM_RESULT_H

class t_creature_array;
class t_hero;
class t_player;
class t_window;

// The player may sit at another computer. The hero is the one that the creatures have joined.
void show_enemy_charm_result(t_player* player, bool is_charm, t_hero* hero, t_creature_array& creatures, t_window* window);
void show_enemy_charm_result(bool is_charm, t_hero* hero, t_creature_array const& creatures, t_window* window);

#endif
