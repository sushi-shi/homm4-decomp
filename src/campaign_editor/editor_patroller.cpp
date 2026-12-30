#include "va.h"

#include "editor_patroller.h"

#include "patrol_radius.h"
#include "streambuf_operators.h"

VA(0x00582160, 0xf8)
bool read(std::streambuf& stream, t_editor_patrol_info& info)
{
	int type;
	int radius;

	try
	{
		type = get<signed char>(stream);
		if (type < 0 || type >= t_editor_patrol_info::k_type_count)
			return false;
		radius = get<signed char>(stream);
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	if (type == t_editor_patrol_info::k_type_guard)
	{
		if (radius < 1 || radius > k_max_guard_radius)
			return false;
	}
	else if (radius != k_unlimited_patrol_radius && (radius < 1 || radius > k_max_wander_radius))
		return false;
	if (radius != k_unlimited_patrol_radius && radius < k_min_patrol_radius)
		radius = k_min_patrol_radius;
	info = t_editor_patrol_info(t_editor_patrol_info::t_type(type), radius);
	return true;
}

VA(0x00582260, 0xc1)
bool write(std::streambuf& stream, t_editor_patrol_info const& info)
{
	try
	{
		put<signed char>(stream, info.get_type());
		put<signed char>(stream, info.get_radius());
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}
