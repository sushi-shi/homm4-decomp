#include "precompiled.h"

#include "script_adjust_hero_attribute.h"

#include "basic_dialog.h"
#include "hero.h"
#include "script_action_execution_context.h"
#include "streambuf_operators.h"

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

VA(0x0081dac0, 0xd4)
bool t_script_adjust_hero_attribute::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_hero_adjustment_action<unsigned short>::read_from_map(stream, version))
		return false;
	m_adjustment *= m_sign;
	m_permanent = get<unsigned char>(stream) != 0;
	return true;
}

// Retail bug: a saved game has the adjustment a second time, as one byte, and that one counts. So
// what is more than 127 or less than -128 comes back wrong.
VA(0x0081dba0, 0xe4)
bool t_script_adjust_hero_attribute::read(std::streambuf& stream, int version)
{
	if (!t_script_hero_adjustment_action<unsigned short>::read(stream, version))
		return false;
	m_adjustment = get<signed char>(stream);
	m_permanent = get<bool>(stream);
	return true;
}

VA(0x0081dc90, 0xe2)
bool t_script_adjust_hero_attribute::write(std::streambuf& stream) const
{
	if (!t_script_hero_adjustment_action<unsigned short>::write(stream))
		return false;
	put<signed char>(stream, m_adjustment);
	put(stream, m_permanent);
	return true;
}

VA(0x0081dd80, 0x8f)
void t_script_adjust_hero_attribute::make_adjustment(t_adventure_map* map, t_hero* hero,
                                                     t_counted_ptr<t_script_action_execution_context>& execution) const
{
	execution = new t_adjust_attribute_execution_context(hero != NULL);
	if (hero == NULL)
		return;
	if (m_permanent)
		hero->add_bonus(m_attribute, get_adjustment());
	else
		hero->add_temp_bonus(m_attribute, get_adjustment());
}

VA(0x0081de10, 0x84)
void t_script_hero_increase_defense::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_defense(get_adjustment());
}

VA(0x0081dea0, 0x84)
void t_script_hero_decrease_defense::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_defense(get_adjustment());
}

VA(0x0081df30, 0x84)
void t_script_hero_increase_speed::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_speed(get_adjustment());
}

VA(0x0081dfc0, 0x84)
void t_script_hero_decrease_speed::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_speed(get_adjustment());
}

VA(0x0081e050, 0x84)
void t_script_hero_increase_max_spell_points::add_icons(t_basic_dialog*                                  dialog,
                                                        t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_spell_points(get_adjustment());
}

VA(0x0081e0e0, 0x84)
void t_script_hero_decrease_max_spell_points::add_icons(t_basic_dialog*                                  dialog,
                                                        t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_spell_points(get_adjustment());
}

VA(0x0081e170, 0x84)
void t_script_adjust_hero_attack::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_adjust_attribute_execution_context const* context = dynamic_cast<t_adjust_attribute_execution_context const*>(execution.get());

	if (context != NULL && context->get_changed())
		dialog->add_attack(get_adjustment());
}
