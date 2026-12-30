// The levels of an adventure map. A map has the surface alone or both.
//
// Evidence: t_adv_subterranean_gate::calculate_pairs() pairs the gates of level 0 with those of
// level 1. The names are ours, after the bitmaps and the help of the buttons of the game, "surface"
// and "underground".
#ifndef MAP_LEVEL_H
#define MAP_LEVEL_H

enum t_map_level
{
	k_map_level_surface,
	k_map_level_underground
};

#endif
