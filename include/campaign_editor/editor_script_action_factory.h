// Makes the actions of a script out of a map. There is one factory for each kind of action.
#ifndef EDITOR_SCRIPT_ACTION_FACTORY_H
#define EDITOR_SCRIPT_ACTION_FACTORY_H

#include "fixed_ints.h"
#include "editor_script_action.h"
#include "uncopyable.h"

class t_editor_script_action_factory : private t_uncopyable
{
public:
	virtual std::unique_ptr<t_editor_script_action> read(std::streambuf& stream, i32 version) const = 0;

protected:
	t_editor_script_action_factory(t_script_action_type type);
	~t_editor_script_action_factory()
	{
	}
};

#endif
