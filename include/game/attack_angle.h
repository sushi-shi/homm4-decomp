// A place from which a creature can attack, and the angle in which it looks then.
#ifndef ATTACK_ANGLE_H
#define ATTACK_ANGLE_H

#include <vector>

#include "fixed_ints.h"
#include "map_point_2d.h"

struct t_attack_angle
{
	i32            angle; // in degrees
	t_map_point_2d position;
	i32            distance;  // between the centers of the two footprints, in 16ths of a cell
	i32            path_cost; // of the way to the position, 0 if the creature stands there
};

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
