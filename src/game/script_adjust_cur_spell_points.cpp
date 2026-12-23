#include "precompiled.h"

#include "script_adjust_cur_spell_points.h"

#include "basic_dialog.h"
#include "hero.h"
#include "script_action_execution_context.h"
#include "va.h"

namespace
{
	class t_adjust_spell_points_execution_context : public t_script_action_execution_context
	{
	public:
		t_adjust_spell_points_execution_context(bool changed)
			: m_changed(changed)
		{
		}

		bool get_changed() const
		{
			return m_changed;
		}

	private:
		bool m_changed;
	};
}

VA(0x0081D3F0, 0x84)
void t_script_increase_cur_spell_points::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_spell_points_execution_context const* context = dynamic_cast<t_adjust_spell_points_execution_context const*>(execution.get());

	if (context != 0 && context->get_changed())
		dialog->add_spell_points(get_adjustment());
}

VA(0x0081D480, 0x85)
void t_script_increase_cur_spell_points::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_spell_points_execution_context(hero != 0);
	if (hero != 0)
	{
		int spell_points = hero->get_spell_points() + get_adjustment();
		int maximum = hero->get_maximum_spell_points();

		if (spell_points > maximum)
			spell_points = maximum;
		hero->set_spell_points(spell_points);
	}
}

VA(0x0081D510, 0x86)
void t_script_decrease_cur_spell_points::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_spell_points_execution_context const* context = dynamic_cast<t_adjust_spell_points_execution_context const*>(execution.get());

	if (context != 0 && context->get_changed())
		dialog->add_spell_points(-get_adjustment());
}

VA(0x0081D5A0, 0x7f)
void t_script_decrease_cur_spell_points::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                         t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_spell_points_execution_context(hero != 0);
	if (hero != 0)
	{
		int spell_points = hero->get_spell_points() - get_adjustment();

		hero->set_spell_points(spell_points < 0 ? 0 : spell_points);
	}
}
