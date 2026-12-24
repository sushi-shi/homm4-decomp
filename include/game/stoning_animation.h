// The two spells that color a creature: one that turns to stone and dies, and one that freezes.
//
// Evidence: 0x00878D90 to 0x00879280.
#ifndef STONING_ANIMATION_H
#define STONING_ANIMATION_H

#include "counted_animation.h"
#include "counted_idle_processor.h"

class t_combat_creature;

class t_stoning_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_stoning_animation(t_combat_creature& creature, int count);

	virtual void on_idle();

protected:
	t_combat_creature& m_creature;
	int                m_count; // of the creatures that die
};

class t_freeze_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_freeze_animation(t_combat_creature& creature);

	virtual void on_idle();

protected:
	t_combat_creature& m_creature;
};

#endif
