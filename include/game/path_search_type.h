// What a search for a path over the adventure map is for. It decides which armies and
// objects stand in the way.
//
// The names are ours and say who searches. Where no armies are named, only those
// of the own team block.
//
// Evidence: the values are those that t_army::blocks_army (0x00524850) and the calls of it use, the
// names come from the places that set them. 10 is set only in build_distance_points of the computer
// player, which nothing calls, and that is a guess: the path finder keeps it near an army that
// patrols, like 7 and 12. 14 is set only for a path finder that searches nothing (0x0047cbd0).
#ifndef PATH_SEARCH_TYPE_H
#define PATH_SEARCH_TYPE_H

enum t_path_search_type
{
	k_path_search_visible,          // as the player sees the map; visible armies, garrisons of enemies and unexplored cells block
	k_path_search_enemy_attack,     // of an enemy army that attacks; every army blocks
	k_path_search_caravan,          // no army blocks, but garrisons of enemies and unexplored cells
	k_path_search_nearby_space,     // for a free place beside an object; no army blocks
	k_path_search_move,             // no search: whether the next cell is blocked for an army that moves; every army blocks
	k_path_search_open,             // no search: whether a cell is open; every army and every quest gate blocks
	k_path_search_shown_danger,     // the cells that the game marks as in reach of an enemy
	k_path_search_destinations = 7, // where an army of the computer can go; counts the danger, calls and builds ships
	k_path_search_guard_danger,     // the cells in reach of an army that guards, for the computer
	k_path_search_danger,           // the same of all other armies; no army blocks
	k_path_search_10,
	k_path_search_wandering = 12,   // of an army without an owner that wanders; every army blocks
	k_path_search_guarding,         // of an army without an owner that guards; every army blocks
	k_path_search_14,
	k_path_search_value             // the cells from which an object can be reached, for the computer; no army blocks
};

#endif
