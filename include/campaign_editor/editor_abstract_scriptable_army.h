// The scripts of an army on the editor's map, and of a monster: three events that every army has,
// and any number of timed, triggerable and continuous ones.
//
// Evidence: the type information has both classes, and the errors of the events. The names of the
// members are ours.
#ifndef EDITOR_ABSTRACT_SCRIPTABLE_ARMY_H
#define EDITOR_ABSTRACT_SCRIPTABLE_ARMY_H

#include <exception>
#include <vector>

#include "editor_ownable_event.h"
#include "editor_scriptable_object.h"
#include "owned_ptr.h"
#include "script_context_type.h"
#include "static_vector.h"

// The numbers of t_army_scriptable_event in the game's army.h.
enum
{
	k_army_event_begin_combat,
	k_army_event_lose_combat,
	k_army_event_win_combat,

	k_army_scriptable_event_count
};

// Copies of it have events of their own.
class t_editor_army_events
{
public:
	class t_read_failure : public std::exception
	{
	};
	typedef t_static_vector<t_editor_ownable_built_in_event, k_army_scriptable_event_count> t_built_in_event_vector;
	typedef std::vector<t_editor_ownable_continuous_event>                                 t_continuous_event_vector;
	typedef std::vector<t_editor_ownable_timed_event>                                      t_timed_event_vector;
	typedef std::vector<t_editor_ownable_triggerable_event>                                t_triggerable_event_vector;

	t_editor_army_events();
	t_editor_army_events(std::streambuf& stream, int version);
	t_editor_army_events(t_editor_army_events const& other);
	~t_editor_army_events();

	void                                   export_text(std::ostream& stream) const;
	t_editor_ownable_built_in_event const& get_built_in_event(int event) const;
	t_continuous_event_vector const&       get_continuous_events() const;
	t_timed_event_vector const&            get_timed_events() const;
	t_triggerable_event_vector const&      get_triggerable_events() const;
	bool                                   has_text() const;
	void                                   import_text(std::istream& stream);
	void                                   set_built_in_event(int event, t_editor_ownable_built_in_event const& new_event);
	// These three take the events out of the vector that they get.
	void set_continuous_events(t_continuous_event_vector& events);
	void set_timed_events(t_timed_event_vector& events);
	void set_triggerable_events(t_triggerable_event_vector& events);
	void swap(t_editor_army_events& other)
	{
		m_data.swap(other.m_data);
	}
	bool write(std::streambuf& stream) const; // throws t_streambuf_write_failure if the numbers of the events cannot be written

private:
	struct t_data;

	t_owned_ptr<t_data> m_data;
}; // SIZE(t_editor_army_events, 0x4)

// Evidence: in edit_army the constructor of the built-in events stands before the functions of the
// events page. Only a class that the headers define puts it there.
struct t_editor_army_events::t_data
{
	t_data()
	{
	}
	t_data(std::streambuf& stream, int version);

	t_built_in_event_vector    m_built_in_events;
	t_timed_event_vector       m_timed_events;
	t_triggerable_event_vector m_triggerable_events;
	t_continuous_event_vector  m_continuous_events;
};

class t_editor_abstract_scriptable_army : public t_editor_scriptable_object
{
public:
	static t_script_context get_script_context(int event); // of a built-in one

	virtual void                enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void                enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const;
	virtual t_editor_army_events&       get_events() = 0;
	virtual t_editor_army_events const& get_events() const = 0;

	t_editor_ownable_built_in_event const& get_built_in_event(int event) const
	{
		return get_events().get_built_in_event(event);
	}
	t_editor_army_events::t_continuous_event_vector const& get_continuous_events() const
	{
		return get_events().get_continuous_events();
	}
	t_editor_army_events::t_timed_event_vector const& get_timed_events() const
	{
		return get_events().get_timed_events();
	}
	t_editor_army_events::t_triggerable_event_vector const& get_triggerable_events() const
	{
		return get_events().get_triggerable_events();
	}
	void set_built_in_event(int event, t_editor_ownable_built_in_event const& new_event)
	{
		get_events().set_built_in_event(event, new_event);
	}
	// These three take the events out of the vector that they get.
	void set_continuous_events(t_editor_army_events::t_continuous_event_vector& events)
	{
		get_events().set_continuous_events(events);
	}
	void set_timed_events(t_editor_army_events::t_timed_event_vector& events)
	{
		get_events().set_timed_events(events);
	}
	void set_triggerable_events(t_editor_army_events::t_triggerable_event_vector& events)
	{
		get_events().set_triggerable_events(events);
	}

protected:
	~t_editor_abstract_scriptable_army()
	{
	}
}; // SIZE(t_editor_abstract_scriptable_army, 0x4)

#endif
