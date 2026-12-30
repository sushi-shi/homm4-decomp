#include "precompiled.h"
#include "combat_start_position.h"

DATA_AT(0x00aae8b8)
t_map_point_2d const k_combat_start_position[][k_combat_side_count][7] =
{
	{ // k_formation_loose
		{
			t_map_point_2d(76, 51), t_map_point_2d(85, 55), t_map_point_2d(76, 60), t_map_point_2d(85, 64),
			t_map_point_2d(76, 69), t_map_point_2d(85, 73), t_map_point_2d(76, 78)
		},
		{
			t_map_point_2d(33, 32), t_map_point_2d(24, 37), t_map_point_2d(33, 41), t_map_point_2d(24, 46),
			t_map_point_2d(33, 50), t_map_point_2d(24, 55), t_map_point_2d(33, 59)
		},
	},
	{ // k_formation_tight
		{
			t_map_point_2d(77, 54), t_map_point_2d(84, 57), t_map_point_2d(77, 61), t_map_point_2d(84, 64),
			t_map_point_2d(77, 68), t_map_point_2d(84, 71), t_map_point_2d(77, 75)
		},
		{
			t_map_point_2d(32, 35), t_map_point_2d(25, 39), t_map_point_2d(32, 42), t_map_point_2d(25, 46),
			t_map_point_2d(32, 49), t_map_point_2d(25, 53), t_map_point_2d(32, 56)
		},
	},
	{ // k_formation_square
		{
			t_map_point_2d(77, 57), t_map_point_2d(84, 57), t_map_point_2d(77, 64), t_map_point_2d(84, 64),
			t_map_point_2d(77, 71), t_map_point_2d(84, 71), t_map_point_2d(91, 64)
		},
		{
			t_map_point_2d(32, 39), t_map_point_2d(25, 39), t_map_point_2d(32, 46), t_map_point_2d(25, 46),
			t_map_point_2d(32, 53), t_map_point_2d(25, 53), t_map_point_2d(18, 46)
		},
	},
	{ // k_formation_fort
		{
			t_map_point_2d(76, 51), t_map_point_2d(85, 55), t_map_point_2d(76, 60), t_map_point_2d(85, 64),
			t_map_point_2d(76, 69), t_map_point_2d(85, 73), t_map_point_2d(76, 78)
		},
		{
			t_map_point_2d(43, 23), t_map_point_2d(43, 31), t_map_point_2d(43, 40), t_map_point_2d(43, 49),
			t_map_point_2d(43, 57), t_map_point_2d(43, 67), t_map_point_2d(43, 74)
		},
	},
	{ // k_formation_castle
		{
			t_map_point_2d(76, 51), t_map_point_2d(85, 55), t_map_point_2d(76, 60), t_map_point_2d(85, 64),
			t_map_point_2d(76, 69), t_map_point_2d(85, 73), t_map_point_2d(76, 78)
		},
		{
			t_map_point_2d(43, 23), t_map_point_2d(36, 38), t_map_point_2d(43, 40), t_map_point_2d(25, 50),
			t_map_point_2d(43, 57), t_map_point_2d(36, 61), t_map_point_2d(43, 74)
		},
	},
	{ // k_formation_bridge
		{
			t_map_point_2d(71, 41), t_map_point_2d(78, 48), t_map_point_2d(71, 48), t_map_point_2d(78, 55),
			t_map_point_2d(71, 55), t_map_point_2d(78, 62), t_map_point_2d(71, 62)
		},
		{
			t_map_point_2d(31, 62), t_map_point_2d(24, 55), t_map_point_2d(31, 55), t_map_point_2d(24, 48),
			t_map_point_2d(31, 48), t_map_point_2d(24, 41), t_map_point_2d(31, 41)
		},
	},
};
