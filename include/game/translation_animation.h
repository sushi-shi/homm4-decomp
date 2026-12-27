// Moves a creature to another place in a straight line without the pictures of a walk.
#ifndef TRANSLATION_ANIMATION_H
#define TRANSLATION_ANIMATION_H

#include "fixed_ints.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "map_point_3d.h"

class t_combat_creature;

class t_translation_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_translation_animation(t_combat_creature& creature, t_map_point_3d const& end);

	virtual void on_idle();

protected:
	t_combat_creature& m_creature;
	t_map_point_3d     m_end;
	t_map_point_3d     m_distance; // of the whole way
	i32                m_steps_left;
	t_map_point_3d     m_start;
	t_map_point_3d     m_moved; // so far, times the number of steps
};

#endif
