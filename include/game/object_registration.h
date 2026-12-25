// Makes the objects of the adventure map from the names of their models. A class registers itself
// for a type of object with a static t_object_registration; it may do so for one subtype only.
//
// Evidence: the debug map has the classes and functions; the initializer of g_garrison_registration
// (0x00442380) gives the layout of a registration.
#ifndef OBJECT_REGISTRATION_H
#define OBJECT_REGISTRATION_H

#include <string>

#include "adv_object_type.h"

class t_stationary_adventure_object;

class t_object_factory_base
{
public:
	virtual t_stationary_adventure_object* create(std::string const&                 model_name,
	                                              t_qualified_adv_object_type const& type) const = 0;
};

template <class t_object>
class t_object_factory : public t_object_factory_base
{
public:
	virtual t_stationary_adventure_object* create(std::string const&                 model_name,
	                                              t_qualified_adv_object_type const& type) const;
};

template <class t_object>
t_stationary_adventure_object* t_object_factory<t_object>::create(std::string const& model_name,
                                                                  t_qualified_adv_object_type const& type) const
{
	return new t_object(model_name);
}

// For the classes whose constructor wants the type too, because the subtype decides
// about more than the picture.
template <class t_object>
class t_object_factory_with_type : public t_object_factory_base
{
public:
	virtual t_stationary_adventure_object* create(std::string const&                 model_name,
	                                              t_qualified_adv_object_type const& type) const;
};

template <class t_object>
t_stationary_adventure_object* t_object_factory_with_type<t_object>::create(std::string const& model_name,
                                                                            t_qualified_adv_object_type const& type) const
{
	return new t_object(model_name, type);
}

class t_object_registration_base
{
public:
	t_object_registration_base(t_adv_object_type type, t_object_factory_base const* factory);
	t_object_registration_base(t_adv_object_type type, int major_subtype, t_object_factory_base const* factory);
	t_object_registration_base(t_adv_object_type type, int major_subtype, int minor_subtype,
	                           t_object_factory_base const* factory);
};

template <class t_object>
class t_object_registration : public t_object_registration_base
{
public:
	t_object_registration(t_adv_object_type type);
	t_object_registration(t_adv_object_type type, int major_subtype);

private:
	t_object_factory<t_object> m_factory;
};

template <class t_object>
t_object_registration<t_object>::t_object_registration(t_adv_object_type type)
	: t_object_registration_base(type, &m_factory)
{
}

template <class t_object>
t_object_registration<t_object>::t_object_registration(t_adv_object_type type, int major_subtype)
	: t_object_registration_base(type, major_subtype, &m_factory)
{
}

template <class t_object>
class t_register_with_type : public t_object_registration_base
{
public:
	t_register_with_type(t_adv_object_type type);
	t_register_with_type(t_adv_object_type type, int major_subtype);

private:
	t_object_factory_with_type<t_object> m_factory;
};

template <class t_object>
t_register_with_type<t_object>::t_register_with_type(t_adv_object_type type)
	: t_object_registration_base(type, &m_factory)
{
}

template <class t_object>
t_register_with_type<t_object>::t_register_with_type(t_adv_object_type type, int major_subtype)
	: t_object_registration_base(type, major_subtype, &m_factory)
{
}

t_stationary_adventure_object* create_adv_object(std::string const& model_name);
t_stationary_adventure_object* create_adv_object(std::string const& model_name, t_qualified_adv_object_type const& type);

#endif
