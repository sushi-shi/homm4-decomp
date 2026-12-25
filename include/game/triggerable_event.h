// An event that happens when a script calls it by its name.
#ifndef TRIGGERABLE_EVENT_H
#define TRIGGERABLE_EVENT_H

#include <string>

#include "discrete_event.h"

class t_triggerable_event : public t_discrete_event
{
public:
	virtual ~t_triggerable_event() = 0;

	std::string const& get_name() const;
	void               set_name(std::string const& name);

protected:
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	std::string m_name;
}; // SIZE(t_triggerable_event, 0x48)

inline t_triggerable_event::~t_triggerable_event()
{
}

inline std::string const& t_triggerable_event::get_name() const
{
	return m_name;
}

inline void t_triggerable_event::set_name(std::string const& name)
{
	m_name = name;
}

#endif
