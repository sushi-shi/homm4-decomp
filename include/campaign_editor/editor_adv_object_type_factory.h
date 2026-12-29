// Makes the editor's object for a type of the map: every class of objects has one factory, which
// enters itself into the table of all types when the program starts.
//
// Evidence: the two functions of the table and the calls of the constructors. The names are
// ours. That the result is a stationary object shows in read_editor_adv_object and in the dialog of
// the palettes, which turn it into a t_editor_adv_object.
#ifndef EDITOR_ADV_OBJECT_TYPE_FACTORY_H
#define EDITOR_ADV_OBJECT_TYPE_FACTORY_H

#include <memory>
#include <string>

#include "adv_object_type.h"

class t_abstract_editor_adv_object_type_factory;
class t_adv_object_model;
class t_editor_stationary_adv_object;
template <class t_type>
class t_resource_cache;

// Enters a factory into the table of all types. The first entry makes the table, and the last
// one that goes takes it away.
class t_editor_adv_object_type_entry
{
public:
	t_editor_adv_object_type_entry(t_abstract_editor_adv_object_type_factory const& factory, t_adv_object_type type);
	t_editor_adv_object_type_entry(t_abstract_editor_adv_object_type_factory const& factory, t_adv_object_type type,
	                               int major_subtype);
	~t_editor_adv_object_type_entry();
};

class t_abstract_editor_adv_object_type_factory
{
public:
	~t_abstract_editor_adv_object_type_factory()
	{
	}

	virtual std::auto_ptr<t_editor_stationary_adv_object> create(std::string const& model_name) const = 0;
	virtual std::auto_ptr<t_editor_stationary_adv_object> create(t_resource_cache<t_adv_object_model> const& model) const = 0;
};

template <class t_object>
class t_editor_adv_object_type_factory : public t_abstract_editor_adv_object_type_factory
{
public:
	virtual std::auto_ptr<t_editor_stationary_adv_object> create(std::string const& model_name) const;
	virtual std::auto_ptr<t_editor_stationary_adv_object> create(t_resource_cache<t_adv_object_model> const& model) const;
};

template <class t_object>
std::auto_ptr<t_editor_stationary_adv_object> t_editor_adv_object_type_factory<t_object>::create(
	t_resource_cache<t_adv_object_model> const& model) const
{
	return std::auto_ptr<t_editor_stationary_adv_object>(new t_object(model));
}

template <class t_object>
std::auto_ptr<t_editor_stationary_adv_object> t_editor_adv_object_type_factory<t_object>::create(std::string const& model_name) const
{
	return std::auto_ptr<t_editor_stationary_adv_object>(new t_object(model_name));
}

// The object of a class without a factory is a plain t_editor_stationary_adv_object.
std::auto_ptr<t_editor_stationary_adv_object> create_editor_adv_object(t_qualified_adv_object_type const& type,
                                                                       t_resource_cache<t_adv_object_model> const& model);

// What the source of a class of objects has once: the factory of the class, entered for a type.
//
// Evidence: the constructor sets the table of the factory, calls the entry behind it and sets
// nothing more, and the destructor has no table of its own: so the two are members of a class
// without virtual functions.
template <class t_object>
class t_editor_adv_object_type_registration
{
public:
	t_editor_adv_object_type_registration(t_adv_object_type type);
	t_editor_adv_object_type_registration(t_adv_object_type type, int major_subtype);

private:
	t_editor_adv_object_type_factory<t_object> m_factory;
	t_editor_adv_object_type_entry             m_entry;
};

template <class t_object>
t_editor_adv_object_type_registration<t_object>::t_editor_adv_object_type_registration(t_adv_object_type type)
	: m_entry(m_factory, type)
{
}

template <class t_object>
t_editor_adv_object_type_registration<t_object>::t_editor_adv_object_type_registration(t_adv_object_type type, int major_subtype)
	: m_entry(m_factory, type, major_subtype)
{
}

#endif
