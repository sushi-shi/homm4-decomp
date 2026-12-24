// The names and help texts of buttons and icons. They stand in tables, a block for each window.
#ifndef INTERFACE_HELP_H
#define INTERFACE_HELP_H

#include <string>

class t_help_block;
class t_window;

t_help_block const& get_help_block(std::string const& name);

// Sets the text of the help balloon and that of the right mouse button.
void set_help(t_window* window, t_help_block const& block, std::string const& keyword);

#endif
