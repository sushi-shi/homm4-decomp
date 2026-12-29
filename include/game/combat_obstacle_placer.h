// Chooses the obstacles of a battlefield.
//
// Evidence: the names of the types and functions are those of the debug build, those of the
// members are ours. The constructor 0x006092d0, examine (0x0060a3b0) and place_obstacle
// (0x00609f50) show the layouts.
#ifndef COMBAT_OBSTACLE_PLACER_H
#define COMBAT_OBSTACLE_PLACER_H

#include <string.h>

#include <string>
#include <vector>

#include "combat_header_obstacle_data.h"
#include "isometric_map.h"
#include "map_point_2d_list.h"
#include "map_rect_2d.h"
#include "obstacle_type.h"
#include "terrain_type.h"

class t_battlefield;

int const k_basic_terrain_count = k_terrain_subterranean + 1;

// How well a kind of obstacle suits its surroundings, from the table combat_obstacles.
struct t_obstacle_weighting
{
	int terrain[k_basic_terrain_count];
	int adjacent[k_obstacle_type_count];
	int overlap[k_obstacle_type_count];
};

struct t_obstacle_weight
{
	t_combat_header_obstacle_data const* data;
	int                                  weight;
};

struct t_obstacle_placer_data
{
	t_obstacle_placer_data();

	bool           allows_obstacles; // nothing must stay free here
	bool           unknown_1;        // Dead in retail (never read): always false; neither the debug build nor Complete names it
	bool           is_queued;
	unsigned short chance; // of an obstacle, in thousandths
	int            adjacent[k_obstacle_type_count]; // what the obstacles nearby add to the weight of each kind
	int            overlap[k_obstacle_type_count];
}; // SIZE(t_obstacle_placer_data, 0x138)

class t_combat_obstacle_placer
{
public:
	t_combat_obstacle_placer(t_battlefield& battlefield, bool is_siege, int castle_row);

	void execute();

protected:
	void clear_rect(t_map_rect_2d const& rect);
	void clear_start_positions();
	void cut_path(t_map_point_2d const& start, t_map_point_2d const& end, int width);
	void cut_path(int width);
	void cut_paths();
	void examine(t_map_point_2d const& point);
	int  get_weight(t_combat_object_model_base const& model, t_map_point_2d const& position) const;
	void place_obstacle(std::string const& name, t_map_point_2d const& position);
	void push_points(t_map_rect_2d const& rect, int distance);
	void push_points(t_map_point_2d const& point, int distance);

	t_battlefield&                          m_battlefield;
	int                                     m_castle_row;
	t_isometric_map<t_obstacle_placer_data> m_map;
	bool                                    m_is_siege;
	t_map_point_2d_list                     m_points; // the cells that are still to be examined
};

std::vector<t_combat_header_obstacle_data> const& get_obstacle_data();
t_obstacle_weighting const&                       get_weighting(t_obstacle_type type);

#endif
