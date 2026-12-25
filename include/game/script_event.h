// An event of the map: it starts a script. The derived classes say when.
#ifndef SCRIPT_EVENT_H
#define SCRIPT_EVENT_H

#include <streambuf>

#include "counted_ptr.h"

class t_abstract_script_action;

class t_script_event : public t_counted_object
{
public:
	t_script_event();
	t_script_event(t_script_event const& other);
	virtual ~t_script_event() = 0;

	t_script_event& operator=(t_script_event const& other);

	t_abstract_script_action const& get_script() const;
	void                            set_script(t_counted_ptr<t_abstract_script_action> script);

protected:
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_abstract_script_action> m_script;
}; // SIZE(t_script_event, 0xc)

#endif
