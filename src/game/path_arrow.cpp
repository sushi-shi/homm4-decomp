#include "precompiled.h"

#include "path_arrow.h"

// By the color, the turn to the next direction and the first direction.
//
//     turn       picture
//     0          straight, by the first direction
//     1          an eighth to the right, by the first direction
//     2 .. 6     straight, by the next direction
//     7          an eighth to the left, by the first direction
//
// The ninth of a row, for k_direction_count as the first direction, is the end of the way.
DATA_AT(0x00a76430)
static char const* k_model_names[k_path_arrow_color_count][k_direction_count][k_direction_count + 1] =
{
	{
		{"internal.green_arrow.straight.ne", "internal.green_arrow.straight.e", "internal.green_arrow.straight.se",
		 "internal.green_arrow.straight.s", "internal.green_arrow.straight.sw", "internal.green_arrow.straight.w",
		 "internal.green_arrow.straight.nw", "internal.green_arrow.straight.n", "internal.green_arrow.dest"},
		{"internal.green_arrow.right.ne", "internal.green_arrow.right.e", "internal.green_arrow.right.se",
		 "internal.green_arrow.right.s", "internal.green_arrow.right.sw", "internal.green_arrow.right.w",
		 "internal.green_arrow.right.nw", "internal.green_arrow.right.n", "internal.green_arrow.dest"},
		{"internal.green_arrow.straight.se", "internal.green_arrow.straight.s", "internal.green_arrow.straight.sw",
		 "internal.green_arrow.straight.w", "internal.green_arrow.straight.nw", "internal.green_arrow.straight.n",
		 "internal.green_arrow.straight.ne", "internal.green_arrow.straight.e", "internal.green_arrow.dest"},
		{"internal.green_arrow.straight.s", "internal.green_arrow.straight.sw", "internal.green_arrow.straight.w",
		 "internal.green_arrow.straight.nw", "internal.green_arrow.straight.n", "internal.green_arrow.straight.ne",
		 "internal.green_arrow.straight.e", "internal.green_arrow.straight.se", "internal.green_arrow.dest"},
		{"internal.green_arrow.straight.sw", "internal.green_arrow.straight.w", "internal.green_arrow.straight.nw",
		 "internal.green_arrow.straight.n", "internal.green_arrow.straight.ne", "internal.green_arrow.straight.e",
		 "internal.green_arrow.straight.se", "internal.green_arrow.straight.s", "internal.green_arrow.dest"},
		{"internal.green_arrow.straight.w", "internal.green_arrow.straight.nw", "internal.green_arrow.straight.n",
		 "internal.green_arrow.straight.ne", "internal.green_arrow.straight.e", "internal.green_arrow.straight.se",
		 "internal.green_arrow.straight.s", "internal.green_arrow.straight.sw", "internal.green_arrow.dest"},
		{"internal.green_arrow.straight.nw", "internal.green_arrow.straight.n", "internal.green_arrow.straight.ne",
		 "internal.green_arrow.straight.e", "internal.green_arrow.straight.se", "internal.green_arrow.straight.s",
		 "internal.green_arrow.straight.sw", "internal.green_arrow.straight.w", "internal.green_arrow.dest"},
		{"internal.green_arrow.left.ne", "internal.green_arrow.left.e", "internal.green_arrow.left.se",
		 "internal.green_arrow.left.s", "internal.green_arrow.left.sw", "internal.green_arrow.left.w",
		 "internal.green_arrow.left.nw", "internal.green_arrow.left.n", "internal.green_arrow.dest"}
	},
	{
		{"internal.yellow_arrow.straight.ne", "internal.yellow_arrow.straight.e", "internal.yellow_arrow.straight.se",
		 "internal.yellow_arrow.straight.s", "internal.yellow_arrow.straight.sw", "internal.yellow_arrow.straight.w",
		 "internal.yellow_arrow.straight.nw", "internal.yellow_arrow.straight.n", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.right.ne", "internal.yellow_arrow.right.e", "internal.yellow_arrow.right.se",
		 "internal.yellow_arrow.right.s", "internal.yellow_arrow.right.sw", "internal.yellow_arrow.right.w",
		 "internal.yellow_arrow.right.nw", "internal.yellow_arrow.right.n", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.straight.se", "internal.yellow_arrow.straight.s", "internal.yellow_arrow.straight.sw",
		 "internal.yellow_arrow.straight.w", "internal.yellow_arrow.straight.nw", "internal.yellow_arrow.straight.n",
		 "internal.yellow_arrow.straight.ne", "internal.yellow_arrow.straight.e", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.straight.s", "internal.yellow_arrow.straight.sw", "internal.yellow_arrow.straight.w",
		 "internal.yellow_arrow.straight.nw", "internal.yellow_arrow.straight.n", "internal.yellow_arrow.straight.ne",
		 "internal.yellow_arrow.straight.e", "internal.yellow_arrow.straight.se", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.straight.sw", "internal.yellow_arrow.straight.w", "internal.yellow_arrow.straight.nw",
		 "internal.yellow_arrow.straight.n", "internal.yellow_arrow.straight.ne", "internal.yellow_arrow.straight.e",
		 "internal.yellow_arrow.straight.se", "internal.yellow_arrow.straight.s", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.straight.w", "internal.yellow_arrow.straight.nw", "internal.yellow_arrow.straight.n",
		 "internal.yellow_arrow.straight.ne", "internal.yellow_arrow.straight.e", "internal.yellow_arrow.straight.se",
		 "internal.yellow_arrow.straight.s", "internal.yellow_arrow.straight.sw", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.straight.nw", "internal.yellow_arrow.straight.n", "internal.yellow_arrow.straight.ne",
		 "internal.yellow_arrow.straight.e", "internal.yellow_arrow.straight.se", "internal.yellow_arrow.straight.s",
		 "internal.yellow_arrow.straight.sw", "internal.yellow_arrow.straight.w", "internal.yellow_arrow.dest"},
		{"internal.yellow_arrow.left.ne", "internal.yellow_arrow.left.e", "internal.yellow_arrow.left.se",
		 "internal.yellow_arrow.left.s", "internal.yellow_arrow.left.sw", "internal.yellow_arrow.left.w",
		 "internal.yellow_arrow.left.nw", "internal.yellow_arrow.left.n", "internal.yellow_arrow.dest"}
	},
	{
		{"internal.red_arrow.straight.ne", "internal.red_arrow.straight.e", "internal.red_arrow.straight.se",
		 "internal.red_arrow.straight.s", "internal.red_arrow.straight.sw", "internal.red_arrow.straight.w",
		 "internal.red_arrow.straight.nw", "internal.red_arrow.straight.n", "internal.red_arrow.dest"},
		{"internal.red_arrow.right.ne", "internal.red_arrow.right.e", "internal.red_arrow.right.se",
		 "internal.red_arrow.right.s", "internal.red_arrow.right.sw", "internal.red_arrow.right.w",
		 "internal.red_arrow.right.nw", "internal.red_arrow.right.n", "internal.red_arrow.dest"},
		{"internal.red_arrow.straight.se", "internal.red_arrow.straight.s", "internal.red_arrow.straight.sw",
		 "internal.red_arrow.straight.w", "internal.red_arrow.straight.nw", "internal.red_arrow.straight.n",
		 "internal.red_arrow.straight.ne", "internal.red_arrow.straight.e", "internal.red_arrow.dest"},
		{"internal.red_arrow.straight.s", "internal.red_arrow.straight.sw", "internal.red_arrow.straight.w",
		 "internal.red_arrow.straight.nw", "internal.red_arrow.straight.n", "internal.red_arrow.straight.ne",
		 "internal.red_arrow.straight.e", "internal.red_arrow.straight.se", "internal.red_arrow.dest"},
		{"internal.red_arrow.straight.sw", "internal.red_arrow.straight.w", "internal.red_arrow.straight.nw",
		 "internal.red_arrow.straight.n", "internal.red_arrow.straight.ne", "internal.red_arrow.straight.e",
		 "internal.red_arrow.straight.se", "internal.red_arrow.straight.s", "internal.red_arrow.dest"},
		{"internal.red_arrow.straight.w", "internal.red_arrow.straight.nw", "internal.red_arrow.straight.n",
		 "internal.red_arrow.straight.ne", "internal.red_arrow.straight.e", "internal.red_arrow.straight.se",
		 "internal.red_arrow.straight.s", "internal.red_arrow.straight.sw", "internal.red_arrow.dest"},
		{"internal.red_arrow.straight.nw", "internal.red_arrow.straight.n", "internal.red_arrow.straight.ne",
		 "internal.red_arrow.straight.e", "internal.red_arrow.straight.se", "internal.red_arrow.straight.s",
		 "internal.red_arrow.straight.sw", "internal.red_arrow.straight.w", "internal.red_arrow.dest"},
		{"internal.red_arrow.left.ne", "internal.red_arrow.left.e", "internal.red_arrow.left.se",
		 "internal.red_arrow.left.s", "internal.red_arrow.left.sw", "internal.red_arrow.left.w",
		 "internal.red_arrow.left.nw", "internal.red_arrow.left.n", "internal.red_arrow.dest"}
	}
};

VA(0x007dbc90, 0xe1)
static std::string get_model_name(t_direction direction, t_direction next_direction, t_path_arrow_color color)
{
	int turn = (next_direction - direction + 8) & 7;

	return k_model_names[color][turn][direction];
}

VA(0x007dbb30, 0x156)
t_path_arrow::t_path_arrow(t_direction direction, t_direction next_direction, t_path_arrow_color color)
	: t_stationary_adventure_object(::get_model_name(direction, next_direction, color))
{
}

VA(0x007dbe10, 0x138)
std::auto_ptr<t_abstract_adv_object> t_path_arrow::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_path_arrow(*this));
}

VA(0x007dbf50, 0xc7)
std::string t_path_arrow::get_name() const
{
	return "";
}

bool t_path_arrow::is_event_recordable() const
{
	return false;
}
