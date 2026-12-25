// What can be hit in combat: a creature, the gate of a castle or a summoned obstacle.
//
// Evidence: partial. The virtual functions stand in the order of the table 0x00982450
// of t_combat_creature, with the names of the debug map; add_damage (0x00555ef0)
// shows the last two members.
#ifndef ATTACKABLE_OBJECT_H
#define ATTACKABLE_OBJECT_H

#include <string>

#include "abstract_creature.h"
#include "abstract_target.h"
#include "combat_action_message.h"
#include "creature_ability.h"

class t_abstract_combat_object;
class t_attack_angle_list;
class t_battlefield;
class t_combat_creature;
class t_combat_object_list;

class t_attackable_object : virtual public t_abstract_target, virtual public t_has_defense
{
public:
	t_attackable_object()
	{
		m_is_elevated = false;
		m_new_damage = 0;
	}

	// Returns the damage that the object really takes: no more than the hit points that are left.
	virtual int                             add_damage(int damage, t_combat_creature* attacker, bool luck_applies, bool is_permanent,
	                                                   t_combat_action_message const& message);
	virtual void                            add_poison(int damage, t_combat_creature const& attacker);
	virtual void                            apply_damage(t_battlefield& battlefield, bool show) = 0;
	virtual bool                            begin_panic(t_combat_creature const& attacker);
	virtual bool                            can_retaliate(t_combat_creature const& attacker, bool ranged, int time) const;
	virtual void                            check_blocking();
	virtual bool                            check_guardian_robe();
	virtual void                            flinch(t_combat_creature const& attacker, t_combat_action_message const& message);
	virtual t_abstract_combat_object const* get_const_object() const = 0;
	virtual std::string                     get_object_name() const = 0;
	virtual t_combat_object_list            get_objects() const = 0;
	virtual int                             get_total_hits(bool permanent = false, t_spell ignored_spell = k_spell_none) const = 0;
	virtual bool                            has_ability(t_creature_ability ability) const;
	virtual bool                            is_alive() const = 0;
	virtual bool                            is_blocking_attack() const;
	virtual bool                            is_gate() const;
	virtual bool                            is_giant() const;
	virtual void                            preload_flinch(t_combat_creature const& attacker);

	t_attack_angle_list const& get_attack_angles(t_battlefield const& battlefield);
	int                        get_new_damage() const
	{
		return m_new_damage;
	}
	t_abstract_combat_object*       get_object()
	{
		return const_cast<t_abstract_combat_object*>(get_const_object());
	}
	t_abstract_combat_object const* get_object() const
	{
		return get_const_object();
	}
	bool is_awake() const;
	bool is_in_tower() const
	{
		return m_is_elevated;
	}
	bool is_living_creature() const
	{
		return !has_ability(k_ability_undead) && !has_ability(k_ability_mechanical) && !has_ability(k_ability_elemental);
	}
	void on_battlefield_destruction_attackable_object();

protected:
	bool                    m_is_elevated; // on a tower
	int                     m_new_damage;  // that apply_damage has yet to take off
	t_combat_action_message m_damage_message;
};

#endif
