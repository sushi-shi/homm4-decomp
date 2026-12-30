// An event of the editor's map that is checked all the time.
//
// Evidence: the class is in the type information; the names of the members are ours.
#ifndef EDITOR_CONTINUOUS_EVENT_H
#define EDITOR_CONTINUOUS_EVENT_H

#include "editor_named_event.h"
#include "editor_script_event.h"

class t_editor_continuous_event : public t_editor_script_event, public t_editor_named_event
{
public:
	t_editor_continuous_event();
	t_editor_continuous_event(std::streambuf& stream, int version);

	t_editor_continuous_event const& operator=(t_editor_continuous_event const& other)
	{
		t_editor_continuous_event(other).swap(*this);
		return *this;
	}

	bool read(std::streambuf& stream, int version);
	void swap(t_editor_continuous_event& other)
	{
		t_editor_script_event::swap(other);
		t_editor_named_event::swap(other);
	}
	bool write(std::streambuf& stream) const;
}; // SIZE(t_editor_continuous_event, 0x14)

inline bool operator==(t_editor_continuous_event const& left, t_editor_continuous_event const& right)
{
	return static_cast<t_editor_script_event const&>(left) == static_cast<t_editor_script_event const&>(right)
	    && static_cast<t_editor_named_event const&>(left) == static_cast<t_editor_named_event const&>(right);
}

#endif
