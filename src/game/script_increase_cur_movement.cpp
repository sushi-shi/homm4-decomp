#include "precompiled.h"

#include "script_increase_cur_movement.h"

#include "basic_dialog.h"
#include "creature_array.h"
#include "script_action_execution_context.h"
#include "va.h"

namespace
{
	class t_increase_movement_execution_context : public t_script_action_execution_context
	{
	public:
		t_increase_movement_execution_context(bool changed)
			: m_changed(changed)
		{
		}

		bool get_changed() const
		{
			return m_changed;
		}

	private:
		bool m_changed;
	}; // SIZE(t_increase_movement_execution_context, 0xc)
}

VA(0x0082d160, 0x84)
void t_script_increase_cur_movement::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_increase_movement_execution_context const* context = dynamic_cast<t_increase_movement_execution_context const*>(execution.get());

	if (context != 0 && context->get_changed())
		dialog->add_movement(get_adjustment());
}

VA(0x0082d1f0, 0x6b)
void t_script_increase_cur_movement::do_action(t_creature_array*                                 army,
                                               t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_increase_movement_execution_context(army != 0);
	if (army != 0)
		army->change_movement(get_adjustment());
}
