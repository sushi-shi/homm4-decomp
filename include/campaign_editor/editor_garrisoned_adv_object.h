// An abandoned mine of the editor's map, and the base of mines and garrisons, which have an owner:
// an object with stacks of its own and with scripts.
//
// Evidence: the type information has the class and its bases, and the class is registered for the
// abandoned mine. The members are named after the game's t_ownable_garrisonable_adv_object.
#ifndef EDITOR_GARRISONED_ADV_OBJECT_H
#define EDITOR_GARRISONED_ADV_OBJECT_H

#include <vector>

#include "copy_on_write_ptr.h"
#include "editor_army_troops.h"
#include "editor_hero_holder.h"
#include "editor_ownable_event.h"
#include "editor_scriptable_object.h"
#include "editor_stationary_adv_object.h"
#include "script_context_type.h"
#include "static_vector.h"

class t_editor_garrisoned_adv_object : public t_editor_stationary_adv_object, public t_editor_scriptable_object,
                                       public t_editor_hero_holder
{
public:
	// The numbers of t_garrison_scriptable_event in the game's ownable_garrisonable_adv_object.h.
	enum
	{
		k_garrison_event_begin_combat,
		k_garrison_event_lose_combat,
		k_garrison_event_win_combat,
		k_garrison_event_entered,

		k_garrison_scriptable_event_count
	};

	typedef t_static_vector<t_editor_ownable_built_in_event, k_garrison_scriptable_event_count> t_built_in_event_vector;
	typedef std::vector<t_editor_ownable_continuous_event>                                      t_continuous_event_vector;
	typedef std::vector<t_editor_ownable_timed_event>                                           t_timed_event_vector;
	typedef std::vector<t_editor_ownable_triggerable_event>                                     t_triggerable_event_vector;

	t_editor_garrisoned_adv_object(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name), m_has_garrison(false)
	{
	}
	t_editor_garrisoned_adv_object(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model), m_has_garrison(false)
	{
	}

	static t_script_context get_script_context(int event); // of a built-in one

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual void                                 enumerate_hero_names(t_editor_hero_name_enumeration_client& client) const;
	virtual void                                 enumerate_script_actions(t_editor_script_action_enumeration_client& client) const;
	virtual void                                 enumerate_triggerable_event_names(
		t_editor_triggerable_event_name_enumeration_client& client) const;
	virtual void                                 export_text(std::ostream& stream) const;
	virtual bool                                 has_text() const;
	virtual void                                 import_text(std::istream& stream);
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;

	t_editor_ownable_built_in_event const& get_built_in_event(int event) const
	{
		return m_built_in_events->at(event);
	}
	t_continuous_event_vector const& get_continuous_events() const
	{
		return *m_continuous_events;
	}
	t_editor_army_troops const& get_garrison() const
	{
		return *m_garrison;
	}
	t_timed_event_vector const& get_timed_events() const
	{
		return *m_timed_events;
	}
	t_triggerable_event_vector const& get_triggerable_events() const
	{
		return *m_triggerable_events;
	}
	bool has_garrison() const
	{
		return m_has_garrison;
	}
	void remove_garrison()
	{
		m_has_garrison = false;
		m_garrison.reset();
	}
	void set_built_in_event(int event, t_editor_ownable_built_in_event const& new_event)
	{
		m_built_in_events->at(event) = new_event;
	}
	void set_continuous_events(t_continuous_event_vector& events) // the vector is empty then
	{
		m_continuous_events->swap(events);
		events.clear();
	}
	void set_garrison(t_editor_army_troops const& garrison)
	{
		m_has_garrison = true;
		*m_garrison = garrison;
	}
	void set_timed_events(t_timed_event_vector& events) // the vector is empty then
	{
		m_timed_events->swap(events);
		events.clear();
	}
	void set_triggerable_events(t_triggerable_event_vector& events) // the vector is empty then
	{
		m_triggerable_events->swap(events);
		events.clear();
	}

protected:
	// The part of the file behind the number of its version.
	bool read(std::streambuf& stream, unsigned short version);
	bool write_data(std::streambuf& stream) const;

private:
	bool read_built_in_events(std::streambuf& stream, unsigned short version);
	bool read_continuous_events(std::streambuf& stream, unsigned short version);
	bool read_garrison(std::streambuf& stream, unsigned short version);
	bool read_timed_events(std::streambuf& stream, unsigned short version);
	bool read_triggerable_events(std::streambuf& stream, unsigned short version);
	bool write_built_in_events(std::streambuf& stream) const;
	bool write_continuous_events(std::streambuf& stream) const;
	bool write_garrison(std::streambuf& stream) const;
	bool write_timed_events(std::streambuf& stream) const;
	bool write_triggerable_events(std::streambuf& stream) const;

	bool                                            m_has_garrison;
	t_copy_on_write_ptr<t_editor_army_troops>       m_garrison;
	t_copy_on_write_ptr<t_built_in_event_vector>    m_built_in_events;
	t_copy_on_write_ptr<t_continuous_event_vector>  m_continuous_events;
	t_copy_on_write_ptr<t_timed_event_vector>       m_timed_events;
	t_copy_on_write_ptr<t_triggerable_event_vector> m_triggerable_events;
}; // SIZE(t_editor_garrisoned_adv_object, 0x38)

#endif
