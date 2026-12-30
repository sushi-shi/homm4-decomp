// An event that is checked all the time.
#ifndef CONTINUOUS_EVENT_H
#define CONTINUOUS_EVENT_H

#include <string>

#include "script_event.h"

class t_continuous_event : public t_script_event
{
public:
	virtual ~t_continuous_event() = 0;

protected:
	bool read_from_map(std::streambuf& stream, int map_format_version);

private:
	std::string m_name; // Dead in retail (never read)
}; // SIZE(t_continuous_event, 0x1c)

inline t_continuous_event::~t_continuous_event()
{
}

#endif
