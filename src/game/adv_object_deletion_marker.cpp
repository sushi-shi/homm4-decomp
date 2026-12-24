#include "precompiled.h"

#include "adv_object_deletion_marker.h"

#include "adventure_map.h"
#include "object_registration.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_map_version = 1;

	t_object_registration<t_adv_object_deletion_marker> g_registration(k_adv_object_deletion_marker);
}

VA(0x0044a730, 0x15)
void t_adv_object_deletion_marker::place(t_adventure_map& map, t_adv_map_point const& point)
{
	map.add_deletion_marker(m_name, point);
}

VA(0x0044a750, 0x7a)
bool t_adv_object_deletion_marker::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	return version < 1 || read_string16(stream, m_name);
}
