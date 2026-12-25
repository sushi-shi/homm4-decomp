// The action that teaches a hero a spell.
#ifndef SCRIPT_GIVE_SPELL_H
#define SCRIPT_GIVE_SPELL_H

#include "script_hero_action.h"
#include "spell.h"

class t_script_give_spell : public t_script_hero_action
{
public:
	t_script_give_spell()
		: m_spell(k_spell_bless)
	{
	}

	virtual bool read(std::streambuf& stream, int version);
	virtual bool read_from_map(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;

	t_spell get_spell() const
	{
		return m_spell;
	}

protected:
	virtual void add_icons(t_basic_dialog* dialog, t_counted_ptr<t_script_action_execution_context> execution) const;

private:
	virtual void do_action(t_hero* hero, t_counted_ptr<t_script_action_execution_context>& execution) const;

	t_spell m_spell;
}; // SIZE(t_script_give_spell, 0x10)

template <>
class t_script_action<k_script_give_spell> : public t_script_action_base<k_script_give_spell, t_script_give_spell>
{
};

#endif
