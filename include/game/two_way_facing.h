// The two directions that a building of the adventure map can look into.
#ifndef TWO_WAY_FACING_H
#define TWO_WAY_FACING_H

// Evidence: the kinds are called "left" and "right" in the game's table of types and in the files
// of the models, and the names of the second end in " R" (0x00a5b5d8). A town of the first kind has
// its gate in the lower left wall.
enum t_two_way_facing
{
	k_facing_left,
	k_facing_right,
	k_two_way_facing_count
};

#endif
