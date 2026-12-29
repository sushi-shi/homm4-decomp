// An event of a script that lies on the editor's map and happens to the army that steps on it;
// Pandora's box is the same thing with another picture. It keeps the name of the event.
#ifndef EDITOR_PLACED_EVENT_TRIGGER_H
#define EDITOR_PLACED_EVENT_TRIGGER_H

#include "editor_stationary_adv_object.h"

class t_editor_placed_event_trigger : public t_editor_stationary_adv_object
{
public:
	t_editor_placed_event_trigger(std::string const& model_name)
		: t_editor_stationary_adv_object(model_name)
	{
	}
	t_editor_placed_event_trigger(t_resource_cache<t_adv_object_model> const& model)
		: t_editor_stationary_adv_object(model)
	{
	}

	virtual void                                 accept(t_editor_adv_object_visitor& visitor);
	virtual void                                 accept(t_editor_adv_object_visitor& visitor) const;
	virtual std::auto_ptr<t_abstract_adv_object> clone() const;
	virtual bool                                 read(std::streambuf& stream);
	virtual bool                                 write(std::streambuf& stream) const;

	std::string const& get_event_name() const
	{
		return m_event_name;
	}
	void set_event_name(std::string const& name)
	{
		m_event_name = name;
	}

private:
	std::string m_event_name;
}; // SIZE(t_editor_placed_event_trigger, 0x28)

#endif
