#include "precompiled.h"

#include "selection_marker.h"

static std::string get_selection_marker_name(int type)
{
	return "internal.selected.army";
}

t_selection_marker::t_selection_marker(int type)
	: t_stationary_adventure_object(get_selection_marker_name(type))
{
}

std::unique_ptr<t_abstract_adv_object> t_selection_marker::clone() const
{
	return std::unique_ptr<t_abstract_adv_object>(new t_selection_marker(*this));
}

std::string t_selection_marker::get_name() const
{
	return "";
}

bool t_selection_marker::is_event_recordable() const
{
	return false;
}
