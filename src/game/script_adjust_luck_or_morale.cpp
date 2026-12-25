#include "precompiled.h"

#include "script_adjust_luck_or_morale.h"

#include "basic_dialog.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "script_action_execution_context.h"
#include "va.h"

namespace
{
	class t_adjust_attribute_execution_context : public t_script_action_execution_context
	{
	public:
		t_adjust_attribute_execution_context(bool changed)
			: m_changed(changed)
		{
		}

		bool get_changed() const
		{
			return m_changed;
		}

	private:
		bool m_changed;
	}; // SIZE(t_adjust_attribute_execution_context, 0xc)
}

VA(0x0081ed00, 0x9d)
bool t_script_adjust_attribute::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_stack_adjustment_action<unsigned char>::read_from_map(stream, version))
		return false;
	m_adjustment *= m_sign;
	return true;
}

VA(0x0081eda0, 0x92)
void t_script_adjust_attribute::add_icons(t_basic_dialog*                                  dialog,
                                          t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != 0 && context->get_changed())
	{
		if (m_attribute == k_stat_luck)
			dialog->add_luck(get_adjustment());
		else
			dialog->add_morale(get_adjustment());
	}
}

VA(0x0081ee40, 0x6a)
void t_script_adjust_attribute::make_adjustment(t_creature_stack* stack,
                                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_attribute_execution_context(stack != 0);
	if (stack != 0)
		stack->add_bonus(m_attribute, get_adjustment());
}

VA(0x0081eeb0, 0x6f)
void t_script_adjust_attribute::make_adjustment(t_creature_array* army,
                                                t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_attribute_execution_context(army != 0);
	if (army != 0)
		army->add_bonus(m_attribute, get_adjustment());
}
