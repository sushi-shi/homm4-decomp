// Makes the actions of a script out of a map. There is one factory for each kind of action.
//
// Evidence: the class is in the type information with one virtual function. The names of the
// members are ours.
#ifndef EDITOR_SCRIPT_ACTION_FACTORY_H
#define EDITOR_SCRIPT_ACTION_FACTORY_H

#include "editor_script_action.h"
#include "uncopyable.h"

class t_editor_script_action_factory : private t_uncopyable
{
public:
	virtual std::auto_ptr<t_editor_script_action> read(std::streambuf& stream, int version) const = 0;

protected:
	t_editor_script_action_factory(t_script_action_type type);
	~t_editor_script_action_factory()
	{
	}
}; // SIZE(t_editor_script_action_factory, 0x4)

#endif
