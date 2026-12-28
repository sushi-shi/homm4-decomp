// Asks an object of the editor's map whether it is of one class, without dynamic_cast.
//
// Evidence: the type information has the class. The names of its members and of the function are
// ours.
#ifndef EDITOR_ADV_OBJECT_SUBTYPE_GETTER_H
#define EDITOR_ADV_OBJECT_SUBTYPE_GETTER_H

#include "editor_adv_object.h"
#include "editor_adv_object_visitor.h"

template <class t_subtype>
class t_editor_adv_object_subtype_getter : public t_editor_adv_object_visitor
{
public:
	t_editor_adv_object_subtype_getter()
		: m_object(0)
	{
	}

	t_subtype const* get() const
	{
		return m_object;
	}
	using t_editor_adv_object_visitor::visit;
	virtual bool visit(t_subtype const& object)
	{
		m_object = &object;
		return true;
	}

private:
	t_subtype const* m_object;
};

// Null for an object of another class.
template <class t_subtype>
t_subtype const* get_subtype(t_editor_adv_object const& object, t_subtype const* = 0)
{
	t_editor_adv_object_subtype_getter<t_subtype> getter;

	object.accept(getter);
	return getter.get();
}

#endif
