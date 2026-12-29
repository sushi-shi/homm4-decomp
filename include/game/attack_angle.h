// A place from which a creature can attack, and the angle in which it looks then.
//
// Evidence: generate_attack_angles (0x0050c4e0) fills the members: get_angle, the cell, the
// distance of the centers and a number of the path finder. get_melee_exchange_effect (0x005f75d0)
// turns the angle by 180 of 360. operator< (0x0050cc90) compares the first three numbers,
// get_closest (0x0055e1b0) the last. The names of the members are guesses.
#ifndef ATTACK_ANGLE_H
#define ATTACK_ANGLE_H

#include <vector>

#include "map_point_2d.h"

struct t_attack_angle
{
	int            angle; // in degrees
	t_map_point_2d position;
	int            distance;  // between the centers of the two footprints, in 16ths of a cell
	int            path_cost; // of the way to the position, 0 if the creature stands there
}; // SIZE(t_attack_angle, 0x14)

inline bool operator<(t_attack_angle const& left, t_attack_angle const& right)
{
	if (left.angle < right.angle)
		return true;
	if (left.angle > right.angle)
		return false;
	if (left.position.row < right.position.row)
		return true;
	if (left.position.row > right.position.row)
		return false;
	return left.position.column < right.position.column;
}

class t_attack_angle_list : public std::vector<t_attack_angle>
{
public:
	t_attack_angle const* get_closest() const; // NULL if the list is empty
	t_attack_angle const* get_farthest() const;
};

#endif
