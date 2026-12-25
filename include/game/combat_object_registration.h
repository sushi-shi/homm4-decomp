// Makes objects of the battlefield from the type that a saved game names. A class registers itself
// with a static t_combat_object_registration.
#ifndef COMBAT_OBJECT_REGISTRATION_H
#define COMBAT_OBJECT_REGISTRATION_H

#include "combat_object_type.h"

class t_battlefield;
class t_combat_saveable_object;

class t_combat_object_factory_base
{
public:
	virtual t_combat_saveable_object* create(t_battlefield& battlefield) const = 0;
};

template <class t_object>
class t_combat_object_factory : public t_combat_object_factory_base
{
public:
	virtual t_combat_saveable_object* create(t_battlefield& battlefield) const;
};

template <class t_object>
t_combat_saveable_object* t_combat_object_factory<t_object>::create(t_battlefield& battlefield) const
{
	return new t_object(battlefield);
}

class t_combat_object_registration_base
{
protected:
	void register_object(t_combat_object_type type, t_combat_object_factory_base* factory);
};

template <class t_object>
class t_combat_object_registration : private t_combat_object_registration_base
{
public:
	t_combat_object_registration(t_combat_object_type type);

private:
	t_combat_object_factory<t_object> m_factory;
};

template <class t_object>
t_combat_object_registration<t_object>::t_combat_object_registration(t_combat_object_type type)
{
	register_object(type, &m_factory);
}

t_combat_object_factory_base const* get_combat_object_factory(t_combat_object_type type);
t_combat_saveable_object*           create_combat_object(t_battlefield& battlefield, t_combat_object_type type);

#endif
