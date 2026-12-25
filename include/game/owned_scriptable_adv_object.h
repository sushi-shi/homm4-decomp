// What a player can own and what can carry the events that the author of a map writes.
//
// Evidence: the unit owned_scriptable_adv_object uses all the members.
#ifndef OWNED_SCRIPTABLE_ADV_OBJECT_H
#define OWNED_SCRIPTABLE_ADV_OBJECT_H

#include <vector>

#include "counted_ptr.h"
#include "owned_adv_object.h"
#include "ownable_event.h"

class t_owned_scriptable_adv_object : public t_owned_adv_object
{
public:
	t_owned_scriptable_adv_object(std::string const& model_name)
		: t_owned_adv_object(model_name)
	{
	}

	virtual int  get_version() const;
	virtual bool process_triggerable_events(t_adventure_map& map, std::string const& name);
	virtual bool read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version);
	virtual bool write(std::streambuf& stream) const;

protected:
	typedef std::vector<t_counted_ptr<t_ownable_triggerable_event> > t_event_vector;

	static void copy_events(t_owned_scriptable_adv_object& destination, t_owned_scriptable_adv_object const& source);
	bool        read_from_map(std::streambuf& stream, t_progress_handler* handler, int version);

private:
	bool read_events(std::streambuf& stream, int version);
	bool read_events_from_map(std::streambuf& stream, int version);
	bool write_events(std::streambuf& stream) const;

	t_event_vector m_events;
}; // SIZE(t_owned_scriptable_adv_object, 0x74)

#endif
