#include "precompiled.h"

#include "script_give_spell.h"

#include "basic_dialog.h"
#include "hero.h"
#include "script_action_execution_context.h"
#include "spell_properties.h"
#include "va.h"

namespace
{
	class t_give_spell_execution_context : public t_script_action_execution_context
	{
	public:
		t_give_spell_execution_context(bool changed)
			: m_changed(changed)
		{
		}

		bool get_changed() const
		{
			return m_changed;
		}

	private:
		bool m_changed;
	}; // SIZE(t_give_spell_execution_context, 0xc)
}

VA(0x0082bda0, 0xbe)
bool t_script_give_spell::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_hero_action::read_from_map(stream, version))
		return false;
	m_spell = static_cast<t_spell>(get<unsigned short>(stream));
	return m_spell >= 0 && m_spell < k_spell_count && is_teachable(m_spell);
}

VA(0x0082be60, 0x91)
bool t_script_give_spell::read(std::streambuf& stream, int version)
{
	if (!t_script_hero_action::read(stream, version))
		return false;
	m_spell = get<t_spell>(stream);
	return m_spell >= 0 && m_spell < k_spell_count;
}

VA(0x0082bf00, 0x7d)
bool t_script_give_spell::write(std::streambuf& stream) const
{
	if (!t_script_hero_action::write(stream))
		return false;
	put(stream, m_spell);
	return true;
}

VA(0x0082bf80, 0x86)
void t_script_give_spell::add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const
{
	t_give_spell_execution_context const* context = dynamic_cast<t_give_spell_execution_context const*>(execution.get());

	if (context != 0 && context->get_changed())
		dialog->add_spell(get_spell(), false);
}

VA(0x0082c010, 0x110)
void t_script_give_spell::do_action(t_hero* hero, t_counted_ptr<t_script_action_execution_context>& execution) const
{
	if (hero != 0)
	{
		if (hero->in_spellbook(get_spell()))
			return;

		bool learned = hero->learn_spell(get_spell());

		execution = new t_give_spell_execution_context(learned);
	}
}
