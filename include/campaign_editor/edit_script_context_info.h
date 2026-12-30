// What the dialogs of a script know about the map around it: the names that the maker can choose
// from, and what the script belongs to.
//
// Evidence: the class's name stands in the type information of those who derive from it. The names
// of the members are ours, and so are those of the file and of the type of the sets. Their order is
// that of the table.
#ifndef EDIT_SCRIPT_CONTEXT_INFO_H
#define EDIT_SCRIPT_CONTEXT_INFO_H

#include <string>

#include "counted_set.h"
#include "string_insensitive_compare.h"
#include "town_type.h"

typedef t_counted_set<std::string, t_string_insensitive_less> t_editor_name_set;

class t_edit_script_context_info
{
public:
	virtual void                     add_boolean_variable_name(std::string const& name) const = 0;
	virtual void                     add_numeric_variable_name(std::string const& name) const = 0;
	virtual t_editor_name_set const& get_boolean_variable_names() const = 0;
	virtual t_editor_name_set const& get_deletion_marker_names() const = 0;
	virtual t_editor_name_set const& get_hero_names() const = 0;
	virtual t_editor_name_set const& get_numeric_variable_names() const = 0;
	virtual t_editor_name_set const& get_town_names() const = 0;
	// Of the town that has the script: k_town_none without one, or if the game chooses it.
	virtual t_town_type              get_town_type() const = 0;
	virtual t_editor_name_set const& get_triggerable_event_names() const = 0;

protected:
	~t_edit_script_context_info()
	{
	}
};

#endif
