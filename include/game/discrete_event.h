// An event that happens at one moment: it gives or takes materials and shows a message.
#ifndef DISCRETE_EVENT_H
#define DISCRETE_EVENT_H

#include <string>

#include "material_array.h"
#include "script_event.h"

class t_adventure_frame;
class t_player;

class t_discrete_event : public t_script_event
{
public:
	t_discrete_event();
	virtual ~t_discrete_event() = 0;

	void               execute_effects(t_player& player, t_adventure_frame* frame) const;
	std::string const& get_message() const;

protected:
	bool read(std::streambuf& stream, int version);
	bool read_from_map(std::streambuf& stream, int map_format_version);
	bool write(std::streambuf& stream) const;

private:
	t_material_array m_materials;
	std::string      m_message;
}; // SIZE(t_discrete_event, 0x38)

inline t_discrete_event::~t_discrete_event()
{
}

inline std::string const& t_discrete_event::get_message() const
{
	return m_message;
}

#endif
