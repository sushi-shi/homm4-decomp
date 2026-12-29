#include "precompiled.h"

#include "adventure_map.h"
#include "adventure_map_window.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "hero.h"
#include "player.h"
#include "script_action_execution_context.h"
#include "script_increase_experience.h"

namespace
{
	class t_increase_experience_execution_context : public t_script_action_execution_context
	{
	public:
		t_increase_experience_execution_context(t_counted_ptr<t_hero> hero, int experience, t_counted_ptr<t_adventure_map> map);

		t_counted_ptr<t_adventure_map> get_adventure_map() const
		{
			return m_adventure_map;
		}
		int get_experience() const
		{
			return m_experience;
		}
		t_counted_ptr<t_hero> get_hero() const
		{
			return m_hero;
		}
		t_counted_ptr<t_player> get_player() const
		{
			return m_player;
		}
		void set_player(t_counted_ptr<t_player> player)
		{
			m_player = player;
		}

	private:
		t_counted_ptr<t_adventure_map> m_adventure_map;
		int                            m_experience;
		t_counted_ptr<t_hero>          m_hero;
		t_counted_ptr<t_player>        m_player; // the owner of the hero
	}; // SIZE(t_increase_experience_execution_context, 0x18)

	inline t_increase_experience_execution_context::t_increase_experience_execution_context(t_counted_ptr<t_hero> hero, int experience,
	                                                                                        t_counted_ptr<t_adventure_map> map)
		: m_adventure_map(map), m_experience(experience), m_hero(hero)
	{
	}
}

static bool is_in_army(t_hero const* hero, t_creature_array const* army)
{
	if (army != NULL && hero != NULL)
		for (int i = 0; i < t_creature_array::k_size; i++)
			if (&(*army)[i] == hero)
				return true;
	return false;
}

// The player who has the hero: the owner of the army in which the hero stands, or NULL.
//
// Evidence: not `static`, or its code would stand behind that of the first function that calls it.
VA(0x0082d570, 0x51)
t_player* get_hero_owner(t_hero const* hero, t_creature_array const* army, t_player* player,
                         t_creature_array const* other_army, t_player* other_player)
{
	t_player* owner = NULL;

	if (is_in_army(hero, army))
		owner = player;
	else if (is_in_army(hero, other_army))
		owner = other_player;
	return owner;
}

VA(0x0082d5d0, 0x1a2)
void t_script_increase_experience::execute(t_script_context_hero const& context,
                                           t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_script_hero_adjustment_action<unsigned long>::execute(context, execution);

	t_increase_experience_execution_context* experience_context = dynamic_cast<t_increase_experience_execution_context*>(execution.get());

	if (experience_context != NULL && experience_context->get_hero() != NULL)
	{
		if (context.hero == experience_context->get_hero().get())
			experience_context->set_player(context.player);
		else
			experience_context->set_player(get_hero_owner(experience_context->get_hero().get(), context.army, context.player,
			                                              context.other_army, context.other_player));
	}
}

VA(0x0082d820, 0x14a)
void t_script_increase_experience::execute(t_script_context_town const& context,
                                           t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_script_hero_adjustment_action<unsigned long>::execute(context, execution);

	t_increase_experience_execution_context* experience_context = dynamic_cast<t_increase_experience_execution_context*>(execution.get());

	if (experience_context != NULL && experience_context->get_hero() != NULL)
	{
		t_player* owner = context.army != NULL ? context.army->get_owner() : NULL;

		experience_context->set_player(get_hero_owner(experience_context->get_hero().get(), context.army, owner,
		                                              context.other_army, context.other_player));
	}
}

VA(0x0082d970, 0x12c)
void t_script_increase_experience::execute(t_script_context_army const& context,
                                           t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_script_hero_adjustment_action<unsigned long>::execute(context, execution);

	t_increase_experience_execution_context* experience_context = dynamic_cast<t_increase_experience_execution_context*>(execution.get());

	if (experience_context != NULL && experience_context->get_hero() != NULL)
		experience_context->set_player(get_hero_owner(experience_context->get_hero().get(), context.army, context.player,
		                                              context.other_army, context.other_player));
}

VA(0x0082daa0, 0xe3)
void t_script_increase_experience::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                   t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_increase_experience_execution_context(hero, get_adjustment(), map);
	if (hero != NULL)
		hero->add_experience(get_adjustment());
}

VA(0x0082dcf0, 0xec)
void t_script_increase_experience::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_increase_experience_execution_context const* context = dynamic_cast<t_increase_experience_execution_context const*>(execution.get());

	if (context != NULL && context->get_hero() != NULL)
		dialog->add_experience(context->get_experience(), context->get_hero().get());
}

VA(0x0082dde0, 0x288)
void t_script_increase_experience::finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_increase_experience_execution_context const* context = dynamic_cast<t_increase_experience_execution_context const*>(execution.get());

	if (context != NULL && context->get_hero() != NULL && context->get_adventure_map() != NULL
	    && !context->get_adventure_map()->is_game_over())
	{
		t_adventure_frame* frame;

		if (context->get_adventure_map()->get_map_window() != NULL)
		{
			context->get_adventure_map()->get_map_window()->halt_movement();
			frame = context->get_adventure_map()->get_map_window()->get_frame();
		}
		else
			frame = NULL;
		context->get_hero()->check_level(*context->get_adventure_map(), frame, context->get_player().get());
	}
}

VA(0x0082e0b0, 0xda)
void t_script_increase_experience_level::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (hero == NULL)
		return;

	int experience = 0;
	int count = get_adjustment();

	for (int i = 0; i < count; i++)
		experience += hero->add_experience_level();
	execution = new t_increase_experience_execution_context(hero, experience, map);
}

VA(0x0082e190, 0xec)
void t_script_increase_experience_level::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_increase_experience_execution_context const* context = dynamic_cast<t_increase_experience_execution_context const*>(execution.get());

	if (context != NULL && context->get_hero() != NULL)
		dialog->add_experience(context->get_experience(), context->get_hero().get());
}

VA(0x0082e280, 0x1a2)
void t_script_increase_experience_level::execute(t_script_context_hero const& context,
                                                 t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_script_hero_adjustment_action<unsigned char>::execute(context, execution);

	t_increase_experience_execution_context* experience_context = dynamic_cast<t_increase_experience_execution_context*>(execution.get());

	if (experience_context != NULL && experience_context->get_hero() != NULL)
	{
		if (context.hero == experience_context->get_hero().get())
			experience_context->set_player(context.player);
		else
			experience_context->set_player(get_hero_owner(experience_context->get_hero().get(), context.army, context.player,
			                                              context.other_army, context.other_player));
	}
}

VA(0x0082e430, 0x14a)
void t_script_increase_experience_level::execute(t_script_context_town const& context,
                                                 t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_script_hero_adjustment_action<unsigned char>::execute(context, execution);

	t_increase_experience_execution_context* experience_context = dynamic_cast<t_increase_experience_execution_context*>(execution.get());

	if (experience_context != NULL && experience_context->get_hero() != NULL)
	{
		t_player* owner = context.army != NULL ? context.army->get_owner() : NULL;

		experience_context->set_player(get_hero_owner(experience_context->get_hero().get(), context.army, owner,
		                                              context.other_army, context.other_player));
	}
}

VA(0x0082e580, 0x12c)
void t_script_increase_experience_level::execute(t_script_context_army const& context,
                                                 t_counted_ptr<t_script_action_execution_context>& execution) const
{
	t_script_hero_adjustment_action<unsigned char>::execute(context, execution);

	t_increase_experience_execution_context* experience_context = dynamic_cast<t_increase_experience_execution_context*>(execution.get());

	if (experience_context != NULL && experience_context->get_hero() != NULL)
		experience_context->set_player(get_hero_owner(experience_context->get_hero().get(), context.army, context.player,
		                                              context.other_army, context.other_player));
}

VA(0x0082e6b0, 0x283)
void t_script_increase_experience_level::finish_execute(t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_increase_experience_execution_context const* context = dynamic_cast<t_increase_experience_execution_context const*>(execution.get());

	if (context != NULL && context->get_hero() != NULL && context->get_adventure_map() != NULL
	    && !context->get_adventure_map()->is_game_over())
	{
		t_adventure_frame* frame;

		if (context->get_adventure_map()->get_map_window() != NULL)
		{
			context->get_adventure_map()->get_map_window()->halt_movement();
			frame = context->get_adventure_map()->get_map_window()->get_frame();
		}
		else
			frame = NULL;
		context->get_hero()->check_level(*context->get_adventure_map(), frame, context->get_player().get());
	}
}
