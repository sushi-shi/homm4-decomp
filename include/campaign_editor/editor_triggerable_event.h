// An event of the editor's map that happens when a script calls it by its name.
#ifndef EDITOR_TRIGGERABLE_EVENT_H
#define EDITOR_TRIGGERABLE_EVENT_H

#include "fixed_ints.h"
#include "editor_discrete_event.h"
#include "editor_named_event.h"

class t_editor_triggerable_event : public t_editor_discrete_event, public t_editor_named_event
{
public:
	t_editor_triggerable_event();
	t_editor_triggerable_event(std::streambuf& stream, i32 version);
	t_editor_triggerable_event(t_editor_triggerable_event const& other)
		: t_editor_discrete_event(other), t_editor_named_event(other)
	{
	}

	t_editor_triggerable_event const& operator=(t_editor_triggerable_event const& other)
	{
		t_editor_triggerable_event(other).swap(*this);
		return *this;
	}

	bool read(std::streambuf& stream, i32 version);
	void swap(t_editor_triggerable_event& other)
	{
		t_editor_discrete_event::swap(other);
		t_editor_named_event::swap(other);
	}
	bool write(std::streambuf& stream) const;
};

inline bool operator==(t_editor_triggerable_event const& left, t_editor_triggerable_event const& right)
{
	return static_cast<t_editor_discrete_event const&>(left) == static_cast<t_editor_discrete_event const&>(right)
	    && static_cast<t_editor_named_event const&>(left) == static_cast<t_editor_named_event const&>(right);
}

#endif
