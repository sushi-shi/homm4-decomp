// The names and help texts of buttons and icons. They stand in tables, a block for each window.
#ifndef INTERFACE_HELP_H
#define INTERFACE_HELP_H

#include "counted_object.h"

#include <string>

class t_window;

struct t_item_help : public t_counted_object
{
	std::string name;
	std::string help;
};

// Evidence: partial, without the members.
class t_help_block
{
public:
	// Without regard to case. The texts are empty if there is no such item.
	t_item_help const& operator[](std::string const& keyword) const;

	std::string get_help(std::string const& keyword) const;
	std::string get_name(std::string const& keyword) const;
};

t_help_block const& get_help_block(std::string const& name);
std::string         get_element_help(std::string const& block, std::string const& keyword);
std::string         get_element_name(std::string const& block, std::string const& keyword);

// Sets the text of the help balloon and that of the right mouse button.
void set_help(t_window* window, t_help_block const& block, std::string const& keyword);

#endif
