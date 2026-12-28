// An action of a script as the editor keeps it: visited by its class, copied, compared, described
// in the list of the script, written to the map, and asked for its texts when they are written out
// for translation.
//
// Evidence: the table of the class has eleven functions; one is defined here. The class
// itself, its derived classes and the visitor are named by the type information, the members are
// ours: they stand in the order of the alphabet, as in t_editor_adv_object.
#ifndef EDITOR_SCRIPT_ACTION_H
#define EDITOR_SCRIPT_ACTION_H

#include <iosfwd>
#include <memory>
#include <string>

#include "script_action_type.h"

class t_edit_script_context_info;
class t_editor_script_action_visitor;

class t_editor_script_action
{
public:
	virtual ~t_editor_script_action()
	{
	}

	virtual void                                  accept(t_editor_script_action_visitor& visitor) = 0;
	virtual void                                  accept(t_editor_script_action_visitor& visitor) const = 0;
	virtual std::auto_ptr<t_editor_script_action> clone() const = 0;
	virtual bool                                  equals(t_editor_script_action const& other) const = 0;
	virtual void                                  export_text(std::ostream& stream) const;
	// One line for each action, moved to the right by indent.
	virtual std::string          get_description(t_edit_script_context_info const& context, int indent) const = 0;
	virtual t_script_action_type get_type() const = 0;
	virtual bool                 has_text() const;
	virtual void                 import_text(std::istream& stream);

	// The description at the top level, as shown in the script editor.
	std::string get_description(t_edit_script_context_info const& context) const
	{
		return get_description(context, 0);
	}

	// The keyword of an action in front of what belongs to it. Both functions stand in
	// editor_script_action_factory.cpp.
	static std::auto_ptr<t_editor_script_action> read(std::streambuf& stream, int version);
	bool                                         write(std::streambuf& stream) const;

protected:
	virtual bool write_data(std::streambuf& stream) const = 0;
}; // SIZE(t_editor_script_action, 0x4)

#endif
