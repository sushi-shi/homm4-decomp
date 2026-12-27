// What an object of the editor's map that has scripts shows to those who go through all scripts.
//
// Evidence: the table has three functions that do nothing here. The names of the members are ours.
#ifndef EDITOR_SCRIPTABLE_OBJECT_H
#define EDITOR_SCRIPTABLE_OBJECT_H

#include "editor_script_enumeration_client.h"

class t_editor_scriptable_object
{
public:
	virtual void enumerate_script_actions(t_editor_script_action_enumeration_client& client) const
	{
	}
	virtual void enumerate_script_expressions(t_editor_script_expression_enumeration_client& client) const
	{
	}
	virtual void enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const
	{
	}

protected:
	~t_editor_scriptable_object()
	{
	}
}; // SIZE(t_editor_scriptable_object, 0x4)

#endif
