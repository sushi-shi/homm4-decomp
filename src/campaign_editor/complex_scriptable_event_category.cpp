#include "stdafx.h"

#include "complex_scriptable_event_category.h"

#include "campaign_editor_strings.h"
#include "external_string.h"

VA(0x00494d70, 0x1a)
std::string const& get_event_category_name(t_event_category category)
{
	static t_external_string const* const k_names[k_event_category_count] = {
		&k_event_category_built_in_str,
		&k_event_category_timed_str,
		&k_event_category_triggerable_str,
		&k_event_category_continuous_str,
	};

	return *k_names[category];
}
