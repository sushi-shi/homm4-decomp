// The spells that heal a creature and bring its dead back to life.
#ifndef RESURRECTION_SPELL_H
#define RESURRECTION_SPELL_H

#include <string>

#include "combat_creature_list.h"
#include "combat_spell_single_target.h"
#include "counted_ptr.h"
#include "scroll_menu.h"

class t_resurrection_spell : public t_combat_spell_single_target
{
public:
	t_resurrection_spell(t_battlefield& battlefield, t_spell spell);
	virtual ~t_resurrection_spell();

	virtual double                 ai_weight(t_combat_creature const& target) const;
	virtual bool                   can_cast(t_screen_point const& point) const;
	virtual void                   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual double                 get_cancel_weight(t_combat_creature const& target) const;
	virtual t_mouse_window*        mouse_move(t_screen_point const& point, std::string& help_text);
	virtual bool                   left_click(t_screen_point const& point);
	// The creatures under the point that the spell can help. Several dead ones
	// can lie in one place.
	virtual t_combat_creature_list get_targets(t_screen_point const& point) const;

protected:
	virtual int         get_basic_health_power() const;
	virtual int         get_health_power(t_combat_creature const& target) const; // not more than the target can use
	virtual std::string get_text(t_combat_creature* creature);
	virtual void        resurrect(t_counted_ptr<t_combat_creature> creature);

	t_counted_ptr<t_scroll_menu> m_menu; // of the dead creatures in one place
}; // SIZE(t_resurrection_spell, 0x40)

// Brings the caster itself back to life.
class t_rebirth_spell : public t_resurrection_spell
{
public:
	t_rebirth_spell(t_battlefield& battlefield, t_spell spell);

	virtual bool          begin_casting();
	virtual void          begin_remote_casting(std::list<t_combat_target> const& targets);
	virtual t_action_list generate_combat_ai_action_list(t_combat_ai& ai);
	virtual void          initiate_remote_casting();
}; // SIZE(t_rebirth_spell, 0x40)

#endif
