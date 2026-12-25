// A spell while it is cast on the battlefield: the player chooses the target, the computer
// player gets its choices here.
//
// Evidence: the vftable 0x00982cec and those of the derived classes; the debug map has the names.
// The constructor (0x00611bf0) and set_artifact (0x00612870) show the members.
#ifndef COMBAT_SPELL_H
#define COMBAT_SPELL_H

#include <list>
#include <string>

#include "artifact_type.h"
#include "battlefield.h"
#include "combat_creature.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "spell.h"

class t_abstract_combat_ai_action;
class t_combat_ai;
class t_combat_target;
class t_mouse_window;

struct t_screen_point;

class t_combat_spell : public t_counted_object
{
public:
	typedef std::list< t_counted_ptr<t_abstract_combat_ai_action> > t_action_list;

	t_combat_spell(t_battlefield& battlefield, t_spell spell);

	virtual void            ai_cast_spell();
	virtual double          ai_weight(t_combat_creature const& target) const;
	virtual bool            begin_casting() = 0;
	virtual void            begin_remote_casting(std::list<t_combat_target> const& targets) = 0;
	virtual bool            can_cast(t_screen_point const& point) const;
	virtual bool            can_cast_on(t_combat_creature* target, std::string* reason) const;
	virtual bool            cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power, bool mirrored);
	virtual void            cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual void            execute(t_combat_creature& target) = 0;
	virtual void            execute_mirror_spell(t_counted_ptr<t_combat_creature> target, int power);
	virtual t_action_list   generate_combat_ai_action_list(t_combat_ai& ai) = 0;
	virtual double          get_cancel_weight(t_combat_creature const& target) const = 0;
	virtual void            initiate_remote_casting() = 0;
	virtual t_mouse_window* mouse_move(t_screen_point const& point, std::string& help_text);
	virtual void            left_button_down(t_screen_point const& point);
	virtual bool            left_click(t_screen_point const& point);

	std::string                      get_action_text(bool mirrored) const;
	t_spell                          get_spell() const
	{
		return m_spell;
	}
	t_artifact_type                  get_artifact_type() const
	{
		return m_artifact_type;
	}
	t_counted_ptr<t_combat_creature> get_caster() const
	{
		return m_caster;
	}
	// Tell the other player of a network game about it.
	void                             net_send_spell(t_spell spell, std::list<t_combat_target> const& targets);
	void                             net_send_spell(std::list<t_combat_target> const& targets);
	bool                             is_potion() const
	{
		return m_is_from_artifact && m_backpack_index >= 0;
	}
	void                             play_sound() const;
	void                             set_artifact(t_artifact_slot slot, int backpack_index);
	void                             set_cast_spell(t_spell spell)
	{
		m_cast_spell = spell;
	}
	void                             set_caster(t_counted_ptr<t_combat_creature> caster)
	{
		m_caster = caster;
	}

protected:
	void pay_cost();

	std::string                      m_artifact_name;
	t_artifact_slot                  m_artifact_slot;
	t_artifact_type                  m_artifact_type;
	int                              m_backpack_index;
	t_battlefield&                   m_battlefield;
	t_spell                          m_cast_spell;
	t_counted_ptr<t_combat_creature> m_caster;
	bool                             m_is_from_artifact;
	t_spell                          m_spell;
}; // SIZE(t_combat_spell, 0x38)

#endif
