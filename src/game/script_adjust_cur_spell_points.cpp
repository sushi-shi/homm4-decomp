#include "precompiled.h"

#include "script_adjust_cur_spell_points.h"

#include "basic_dialog.h"
#include "hero.h"
#include "script_action_execution_context.h"

namespace
{
	class t_adjust_spell_points_execution_context : public t_script_action_execution_context
	{
	public:
		t_adjust_spell_points_execution_context(bool has_hero)
			: m_has_hero(has_hero)
		{
		}

		bool has_hero() const
		{
			return m_has_hero;
		}

	private:
		bool m_has_hero;
	}; // SIZE(t_adjust_spell_points_execution_context, 0xc)
}

// The number is that of the script, also if the hero got less.
VA(0x0081d3f0, 0x84)
void t_script_increase_cur_spell_points::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_spell_points_execution_context const* context = dynamic_cast<t_adjust_spell_points_execution_context const*>(execution.get());

	if (context != NULL && context->has_hero())
		dialog->add_spell_points(get_adjustment());
}

VA(0x0081d480, 0x85)
void t_script_increase_cur_spell_points::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_spell_points_execution_context(hero != NULL);
	if (hero != NULL)
	{
		int spell_points = hero->get_spell_points() + get_adjustment();
		int maximum = hero->get_maximum_spell_points();

		if (spell_points > maximum)
			spell_points = maximum;
		hero->set_spell_points(spell_points);
	}
}

VA(0x0081d510, 0x86)
void t_script_decrease_cur_spell_points::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_spell_points_execution_context const* context = dynamic_cast<t_adjust_spell_points_execution_context const*>(execution.get());

	if (context != NULL && context->has_hero())
		dialog->add_spell_points(-get_adjustment());
}

VA(0x0081d5a0, 0x7f)
void t_script_decrease_cur_spell_points::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_spell_points_execution_context(hero != NULL);
	if (hero != NULL)
	{
		int spell_points = hero->get_spell_points() - get_adjustment();

		hero->set_spell_points(spell_points < 0 ? 0 : spell_points);
	}
}
