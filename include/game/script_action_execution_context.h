// What an action keeps between its execution and the end of it, e.g. for the icons of the dialog.
// An action that needs something derives its own class.
#ifndef SCRIPT_ACTION_EXECUTION_CONTEXT_H
#define SCRIPT_ACTION_EXECUTION_CONTEXT_H

#include "counted_object.h"
#include "uncopyable.h"

class t_script_action_execution_context : public t_counted_object, private t_uncopyable
{
public:
	t_script_action_execution_context()
	{
	}
}; // SIZE(t_script_action_execution_context, 0x8)

#endif
