// Makes the object that casts a spell in combat from the number of the spell. A class registers
// itself with a static t_combat_spell_registration, for one spell or for several.
#ifndef COMBAT_SPELL_REGISTRATION_H
#define COMBAT_SPELL_REGISTRATION_H

#include "spell.h"

class t_battlefield;
class t_combat_spell;

class t_spell_factory_base
{
public:
	virtual t_combat_spell* create(t_battlefield& battlefield, t_spell spell) const = 0;
}; // SIZE(t_spell_factory_base, 0x4)

template <class t_object>
class t_spell_factory : public t_spell_factory_base
{
public:
	virtual t_combat_spell* create(t_battlefield& battlefield, t_spell spell) const;
};

template <class t_object>
t_combat_spell* t_spell_factory<t_object>::create(t_battlefield& battlefield, t_spell spell) const
{
	return new t_object(battlefield, spell);
}

class t_combat_spell_registration_base
{
protected:
	void register_spell(t_spell spell, t_spell_factory_base* factory);
	void register_spells(t_spell const* spells, int count, t_spell_factory_base* factory);
};

template <class t_object>
class t_combat_spell_registration : private t_combat_spell_registration_base
{
public:
	t_combat_spell_registration(t_spell spell);
	t_combat_spell_registration(t_spell const* spells, int count);

private:
	t_spell_factory<t_object> m_factory;
};

template <class t_object>
t_combat_spell_registration<t_object>::t_combat_spell_registration(t_spell spell)
{
	register_spell(spell, &m_factory);
}

template <class t_object>
t_combat_spell_registration<t_object>::t_combat_spell_registration(t_spell const* spells, int count)
{
	register_spells(spells, count, &m_factory);
}

t_combat_spell* create_combat_spell(t_battlefield& battlefield, t_spell spell);

#endif
