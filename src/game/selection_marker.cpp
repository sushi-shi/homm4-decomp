#include "precompiled.h"

#include "selection_marker.h"

#include "va.h"

static std::string get_selection_marker_name(int type);

VA(0x0083cf50, 0x14c)
t_selection_marker::t_selection_marker(int type)
	: t_stationary_adventure_object(get_selection_marker_name(type))
{
}

VA(0x0083d0a0, 0xc1)
static std::string get_selection_marker_name(int type)
{
	return "internal.selected.army";
}

VA(0x0083d200, 0x138)
std::auto_ptr<t_abstract_adv_object> t_selection_marker::clone() const
{
	return std::auto_ptr<t_abstract_adv_object>(new t_selection_marker(*this));
}

// Folded with the one of t_path_arrow.
std::string t_selection_marker::get_name() const
{
	return "";
}

bool t_selection_marker::is_event_recordable() const
{
	return false;
}
