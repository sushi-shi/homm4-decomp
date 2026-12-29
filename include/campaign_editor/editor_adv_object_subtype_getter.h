// Asks an object of the editor's map whether it is of one class, without dynamic_cast.
//
// Evidence: the tables at 0x7232c8 and 0x749d94 override both visits of their class, at
// slots 12, 13 and 28, 29. All four are 0x61ee50, which stores the object at offset 4 and
// returns true.
#ifndef EDITOR_ADV_OBJECT_SUBTYPE_GETTER_H
#define EDITOR_ADV_OBJECT_SUBTYPE_GETTER_H

#include "editor_adv_object.h"
#include "editor_adv_object_visitor.h"

template <class t_subtype>
class t_editor_adv_object_subtype_getter : private t_editor_adv_object_visitor
{
public:
	t_subtype const* get(t_editor_adv_object const& object);
	using t_editor_adv_object_visitor::visit;
	virtual bool visit(t_subtype& object);
	virtual bool visit(t_subtype const& object);

private:
	t_subtype const* m_object;
}; // SIZE(t_editor_adv_object_subtype_getter, 0x8)

template <class t_subtype>
t_subtype const* t_editor_adv_object_subtype_getter<t_subtype>::get(t_editor_adv_object const& object)
{
	m_object = NULL;
	object.accept(*this);
	return m_object;
}

template <class t_subtype>
bool t_editor_adv_object_subtype_getter<t_subtype>::visit(t_subtype& object)
{
	m_object = &object;
	return true;
}

template <class t_subtype>
bool t_editor_adv_object_subtype_getter<t_subtype>::visit(t_subtype const& object)
{
	m_object = &object;
	return true;
}

// Returns NULL for an object of another class.
template <class t_subtype>
t_subtype const* get_subtype(t_editor_adv_object const& object)
{
	t_editor_adv_object_subtype_getter<t_subtype> getter;

	return getter.get(object);
}

#endif
