#include "precompiled.h"

#include "obelisk_marker.h"

#include "adv_obelisk_marker.h"
#include "adventure_map.h"
#include "object_registration.h"
#include "obelisk_color.h"
#include "owned_adv_object.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	t_object_registration<t_adv_obelisk_marker> k_registration(k_adv_object_obelisk_marker);
}

VA(0x007c6840, 0x12f)
bool t_obelisk_marker::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > 0)
		return false;
	m_position.row = get<unsigned long>(stream);
	m_position.column = get<unsigned long>(stream);
	m_position.level = get<unsigned char>(stream);
	m_radius = get<unsigned short>(stream);
	return true;
}

VA(0x007c6970, 0x107)
bool t_obelisk_marker::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, 0);
	put<unsigned long>(stream, m_position.row);
	put<unsigned long>(stream, m_position.column);
	put<unsigned char>(stream, m_position.level);
	put<unsigned short>(stream, m_radius);
	return true;
}

VA(0x007c6a80, 0xa2)
bool t_adv_obelisk_marker::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > 1)
		return false;
	if (version > 0)
		m_radius = get<unsigned short>(stream);
	else
		m_radius = 0;
	return true;
}

VA(0x007c6b30, 0x91)
void t_adv_obelisk_marker::place(t_adventure_map& map, t_adv_map_point const& point)
{
	map.add_obelisk_marker(get_color(), t_obelisk_marker(point, m_radius));
}
