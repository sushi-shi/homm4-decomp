// The two directions that a building of the adventure map can look into.
#ifndef TWO_WAY_FACING_H
#define TWO_WAY_FACING_H

// Evidence: the names of the models of the second kind end in " R" (0x00a5b5d8). That these look to the right and the
// others to the left is a guess.
enum t_two_way_facing
{
	k_facing_left,
	k_facing_right,
	k_two_way_facing_count
};

#endif
