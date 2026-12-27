// The two spells that color a creature: one that turns to stone and dies, and one that freezes.
#ifndef STONING_ANIMATION_H
#define STONING_ANIMATION_H

#include "fixed_ints.h"
#include "counted_animation.h"
#include "counted_idle_processor.h"

class t_combat_creature;

class t_stoning_animation : public t_counted_idle_processor, public t_counted_animation
{
public:
	t_stoning_animation(t_combat_creature& creature, i32 count);

	virtual void on_idle();

protected:
	t_combat_creature& m_creature;
	i32                m_count; // of the creatures that die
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
