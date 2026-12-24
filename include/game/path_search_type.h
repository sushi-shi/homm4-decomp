// What a search for a path over the adventure map is for. It decides which armies and objects stand in the way.
//
// Evidence: the values are those that t_army::blocks_army (0x00524850) and the calls of it use; no name of one is left.
#ifndef PATH_SEARCH_TYPE_H
#define PATH_SEARCH_TYPE_H

enum t_path_search_type
{
	k_path_search_0, // armies that the player can see block
	k_path_search_1, // every army blocks
	k_path_search_2, // no army blocks
	k_path_search_3, // no army blocks
	k_path_search_4, // every army blocks
	k_path_search_5, // every army blocks
	k_path_search_6,       // no enemy is marked
	k_path_search_7,       // the armies of the computer on the way to a town; they can buy a ship
	k_path_search_8,       // only the own army is marked
	k_path_search_9,       // no army blocks
	k_path_search_12 = 12, // every army blocks
	k_path_search_13,      // every army blocks
	k_path_search_14,      // no enemy is marked
	k_path_search_15       // no army blocks
};

#endif
