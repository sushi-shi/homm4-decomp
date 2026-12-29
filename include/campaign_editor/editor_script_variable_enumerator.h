// Gives the names of all variables that a script changes or asks for to whatever it was made with:
// a function object that takes a name, or a reference to something that receives names.
//
// Evidence: the class is in the type information, once with each of two function objects in
// editor_adventure_map.cpp and once with a reference to the context that adv_object_listing_window
// edits scripts in. Its bases are private there, so the class itself hands them to a script. The
// names of the file and of the members are ours.
#ifndef EDITOR_SCRIPT_VARIABLE_ENUMERATOR_H
#define EDITOR_SCRIPT_VARIABLE_ENUMERATOR_H

#include "editor_script_action_subtypes.h"
#include "editor_script_crawler.h"
#include "editor_script_expression_subtypes.h"

template <class t_client>
class t_editor_script_variable_enumerator : private t_editor_script_crawler
{
public:
	t_editor_script_variable_enumerator(t_client client);
	virtual ~t_editor_script_variable_enumerator()
	{
	}

	void enumerate(t_editor_script_action const& action)
	{
		action.accept(*this);
	}
	void enumerate(t_editor_script_boolean_expression const& expression)
	{
		expression.accept(*this);
	}
	void enumerate(t_editor_script_numeric_expression const& expression)
	{
		expression.accept(*this);
	}

	using t_editor_script_crawler::visit;
	virtual void visit(t_editor_script_set_boolean_variable const& action);
	virtual void visit(t_editor_script_set_numeric_variable const& action);
	virtual void visit(t_editor_script_numeric_variable const& expression);
	virtual void visit(t_editor_script_boolean_variable const& expression);

private:
	t_client m_client;
};

template <class t_client>
t_editor_script_variable_enumerator<t_client>::t_editor_script_variable_enumerator(t_client client)
	: m_client(client)
{
}

template <class t_client>
void t_editor_script_variable_enumerator<t_client>::visit(t_editor_script_set_boolean_variable const& action)
{
	m_client.receive_boolean_variable_name(action.get_variable_name());
	t_editor_script_crawler::visit(action);
}

template <class t_client>
void t_editor_script_variable_enumerator<t_client>::visit(t_editor_script_set_numeric_variable const& action)
{
	m_client.receive_numeric_variable_name(action.get_variable_name());
	t_editor_script_crawler::visit(action);
}

template <class t_client>
void t_editor_script_variable_enumerator<t_client>::visit(t_editor_script_boolean_variable const& expression)
{
	m_client.receive_boolean_variable_name(expression.get_name());
}

template <class t_client>
void t_editor_script_variable_enumerator<t_client>::visit(t_editor_script_numeric_variable const& expression)
{
	m_client.receive_numeric_variable_name(expression.get_name());
}

#endif
