// An object of the editor's map with an owner and with events that scripts can trigger: the
// dwellings, the lighthouse, the shipyard, the windmill and the other mills.
//
// Evidence: the type information has the class, its state and the state's error. The names of the
// members are ours.
#ifndef EDITOR_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_H
#define EDITOR_OWNABLE_SCRIPTABLE_STATIONARY_ADV_OBJECT_H

#include <exception>
#include <vector>

#include "editor_ownable_event.h"
#include "editor_ownable_stationary_adv_object.h"
#include "editor_scriptable_object.h"

class t_editor_ownable_scriptable_stationary_adv_object : public t_editor_ownable_stationary_adv_object,
														  public t_editor_scriptable_object
{
public:
	typedef std::vector<t_editor_ownable_triggerable_event> t_triggerable_event_vector;

	t_editor_ownable_scriptable_stationary_adv_object(std::string const& model_name)
		: t_editor_ownable_stationary_adv_object(model_name)
	{
	}
	t_editor_ownable_scriptable_stationary_adv_object(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_ownable_stationary_adv_object(model)
	{
	}

	virtual void             enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void             enumerate_triggerable_event_names(t_editor_triggerable_event_name_enumeration_client& client) const;
	virtual void             export_text(std::ostream& stream) const;
	virtual t_script_context get_script_context() const;
	t_triggerable_event_vector const& get_triggerable_events() const
	{
		return m_triggerable_events;
	}
	virtual bool has_text() const;
	virtual void import_text(std::istream& stream);
	void         set_triggerable_events(t_triggerable_event_vector& events) // the vector is empty then
	{
		m_triggerable_events.swap(events);
		events.clear();
	}

protected:
	// What a derived class reads before it changes the object. The object itself holds the vector:
	// the state is only for reading.
	struct t_state
	{
		class t_read_failure : public std::exception
		{
		};

		t_state(std::streambuf& stream, int version);

		t_triggerable_event_vector m_triggerable_events;
	};

	void swap(t_state& state)
	{
		m_triggerable_events.swap(state.m_triggerable_events);
	}
	bool write_state(std::streambuf& stream) const;

private:
	t_triggerable_event_vector m_triggerable_events;
}; // SIZE(t_editor_ownable_scriptable_stationary_adv_object, 0x34)

#endif
