// The names and help texts of buttons and icons. They stand in a table, a block
// of lines for each window.
#ifndef INTERFACE_HELP_H
#define INTERFACE_HELP_H

#include <map>
#include <string>

#include "counted_object.h"
#include "counted_ptr.h"
#include "string_insensitive_compare.h"

class t_window;

struct t_item_help : public t_counted_object
{
	t_item_help(std::string const& new_name, std::string const& new_help)
	{
		name = new_name;
		help = new_help;
	}

	std::string name;
	std::string help;
}; // SIZE(t_item_help, 0x28)

class t_help_block : public t_counted_object
{
public:
	void add(std::string const& keyword, std::string const& name, std::string const& help)
	{
		m_items[keyword] = new t_item_help(name, help);
	}
	// Without regard to case. The texts are empty if there is no such item.
	t_item_help const& operator[](std::string const& keyword) const;

	std::string get_help(std::string const& keyword) const;
	std::string get_name(std::string const& keyword) const;

private:
	typedef std::map<std::string, t_counted_ptr<t_item_help>, t_string_insensitive_less> t_item_map;

	t_item_map m_items;
}; // SIZE(t_help_block, 0x18)

t_help_block const& get_help_block(std::string const& name);
std::string         get_element_help(std::string const& block, std::string const& keyword);
std::string         get_element_name(std::string const& block, std::string const& keyword);

// Sets the text of the help balloon and that of the right mouse button.
void set_help(t_window* window, t_help_block const& block, std::string const& keyword);
void set_help_balloon(t_window* window, t_help_block const& block, std::string const& keyword); // without the text for the right button

#endif
