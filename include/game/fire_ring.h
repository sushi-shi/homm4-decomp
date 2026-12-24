// The spell that burns everything around its target.
//
// Evidence: partial, only what ai_combat_data_cache asks for.
#ifndef FIRE_RING_H
#define FIRE_RING_H

#include "combat_spell.h"

class t_battlefield;
class t_combat_creature;
class t_combat_creature_list;
struct t_map_point_2d;

class t_fire_ring : public t_combat_spell
{
public:
	static void get_basic_target_list(t_battlefield& battlefield, t_combat_creature const* target, t_combat_creature_list& result);
	static void get_basic_target_list(t_battlefield& battlefield, t_map_point_2d const& point, t_combat_creature_list& result);
};

#endif
