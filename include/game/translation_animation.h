// Moves a creature slowly to another place of the battlefield.
//
// Evidence: the constructor (0x008C6CB0) and on_idle (0x008C6E80).
#ifndef TRANSLATION_ANIMATION_H
#define TRANSLATION_ANIMATION_H

#include "counted_animation.h"
#include "counted_idle_processor.h"
#include "map_point_3d.h"

class t_combat_creature;

class t_translation_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_translation_animation(t_combat_creature& creature, t_map_point_3d const& destination);

protected:
	virtual void on_idle();

	t_combat_creature& m_creature;
	t_map_point_3d     m_destination;
	t_map_point_3d     m_distance; // to the destination
	int                m_frames_left;
	t_map_point_3d     m_start;
	t_map_point_3d     m_total; // of the distances of all frames so far, in parts of a frame
};

#endif
