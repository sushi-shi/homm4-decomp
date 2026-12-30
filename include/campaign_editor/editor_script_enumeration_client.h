// Those who ask an object of the editor's map, or the map, for all its scripts and names.
//
// Evidence: the classes are in the type information as the bases of those who collect the names of
// variables, events and heroes. The last of the four belongs to t_editor_hero_holder. The names of
// the functions are ours.
#ifndef EDITOR_SCRIPT_ENUMERATION_CLIENT_H
#define EDITOR_SCRIPT_ENUMERATION_CLIENT_H

#include <string>

#include "script_context_type.h"

class t_editor_script_action;
class t_editor_script_boolean_expression;
class t_editor_script_numeric_expression;

class t_editor_script_action_enumeration_client
{
public:
	virtual void receive(t_editor_script_action const& action, t_script_context context) = 0;

protected:
	~t_editor_script_action_enumeration_client()
	{
	}
};

class t_editor_script_expression_enumeration_client
{
public:
	virtual void receive(t_editor_script_boolean_expression const& expression, t_script_context context) = 0;
	virtual void receive(t_editor_script_numeric_expression const& expression, t_script_context context) = 0;

protected:
	~t_editor_script_expression_enumeration_client()
	{
	}
};

class t_editor_triggerable_event_name_enumeration_client
{
public:
	virtual void receive(std::string const& name) = 0;
};

class t_editor_hero_name_enumeration_client
{
public:
	virtual void receive(std::string const& name) = 0;

protected:
	~t_editor_hero_name_enumeration_client()
	{
	}
};

#endif
