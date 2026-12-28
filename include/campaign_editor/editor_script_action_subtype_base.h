// The base of the classes for one kind of action. What only needs the class of the kind stands
// here once: visiting, copying, comparing, describing and naming the kind.
//
// Evidence: the type information has t_editor_script_action_subtype_base<number> as the first base
// of all 54 classes, and the tables have the six functions below. How the template learns the class
// from the number is ours: t_editor_script_action_class, which stands with each class.
#ifndef EDITOR_SCRIPT_ACTION_SUBTYPE_BASE_H
#define EDITOR_SCRIPT_ACTION_SUBTYPE_BASE_H

#include "editor_script_action.h"
#include "editor_script_action_visitor.h"

template <t_script_action_type t_type>
struct t_editor_script_action_class;

template <t_script_action_type t_type>
class t_editor_script_action_subtype_base : public t_editor_script_action
{
public:
	virtual void                                  accept(t_editor_script_action_visitor& visitor);
	virtual void                                  accept(t_editor_script_action_visitor& visitor) const;
	virtual std::auto_ptr<t_editor_script_action> clone() const;
	virtual bool                                  equals(t_editor_script_action const& other) const;
	virtual std::string                           get_description(t_edit_script_context_info const& context, int indent) const;
	virtual t_script_action_type                  get_type() const;

private:
	typedef typename t_editor_script_action_class<t_type>::t_class t_class;

	t_class& get_this()
	{
		return static_cast<t_class&>(*this);
	}
	t_class const& get_this() const
	{
		return static_cast<t_class const&>(*this);
	}
};

template <t_script_action_type t_type>
void t_editor_script_action_subtype_base<t_type>::accept(t_editor_script_action_visitor& visitor)
{
	visitor.visit(get_this());
}

template <t_script_action_type t_type>
void t_editor_script_action_subtype_base<t_type>::accept(t_editor_script_action_visitor& visitor) const
{
	visitor.visit(get_this());
}

template <t_script_action_type t_type>
std::auto_ptr<t_editor_script_action> t_editor_script_action_subtype_base<t_type>::clone() const
{
	return std::auto_ptr<t_editor_script_action>(new t_class(get_this()));
}

template <t_script_action_type t_type>
bool t_editor_script_action_subtype_base<t_type>::equals(t_editor_script_action const& other) const
{
	if (other.get_type() != t_type)
		return false;
	return get_this() == static_cast<t_class const&>(other);
}

template <t_script_action_type t_type>
std::string t_editor_script_action_subtype_base<t_type>::get_description(t_edit_script_context_info const& context, int indent) const
{
	return ::get_description(get_this(), context, indent);
}

template <t_script_action_type t_type>
t_script_action_type t_editor_script_action_subtype_base<t_type>::get_type() const
{
	return t_type;
}

#endif
