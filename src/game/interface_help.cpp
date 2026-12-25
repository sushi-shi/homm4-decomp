#include "precompiled.h"

#include "interface_help.h"

#include "pointer_cache.h"
#include "table.h"
#include "va.h"
#include "window.h"

DATA(0x00abdcc0)
static t_item_help const k_no_help("", "");

namespace
{
	class t_help_table : public std::map<std::string, t_counted_ptr<t_help_block>, t_string_insensitive_less>
	{
	public:
		t_help_table();

		t_help_block const& operator[](std::string const& name) const
		{
			const_iterator item = find(name);

			return *item->second;
		}
	};
}

VA(0x0074aff0, 0x16d)
std::string t_help_block::get_name(std::string const& keyword) const
{
	t_item_map::const_iterator item = m_items.find(keyword);

	if (item == m_items.end())
		return "";
	return item->second->name;
}

VA(0x0074b160, 0x16d)
std::string t_help_block::get_help(std::string const& keyword) const
{
	t_item_map::const_iterator item = m_items.find(keyword);

	if (item == m_items.end())
		return "";
	return item->second->help;
}

VA(0x0074b2d0, 0x5e)
t_item_help const& t_help_block::operator[](std::string const& keyword) const
{
	t_item_map::const_iterator item = m_items.find(keyword);

	if (item == m_items.end())
		return k_no_help;
	return *item->second;
}

// A row has the names of the block and of the item, the name to show and the help text.
VA(0x0074b330, 0x4c9)
t_help_table::t_help_table()
{
	t_pointer_cache<t_table> cache = t_pointer_cache<t_table>("interface");
	t_cached_ptr<t_table>    table = cache.get();
	t_table::const_iterator  row = table->begin();
	std::string              block_name;
	std::string              name;
	std::string              help;

	for (++row; row != table->end(); ++row)
	{
		if ((*row)[0].empty())
			continue;
		block_name = (*row)[0];

		t_counted_ptr<t_help_block> block;
		iterator                    entry = find(block_name);

		if (entry != end())
			block = entry->second;
		else
		{
			block = new t_help_block;
			insert(value_type(block_name, block));
		}
		if (row->size() > 2)
			name = (*row)[2];
		else
			name = "";
		if (row->size() > 3)
			help = (*row)[3];
		else
			help = std::string();
		block->add((*row)[1], name, help);
	}
}

VA(0x0074bc40, 0x7e)
t_help_block const& get_help_block(std::string const& name)
{
	DATA(0x00abdca8)
	static t_help_table table;

	return table[name];
}

VA(0x0074bcd0, 0x97)
std::string get_element_name(std::string const& block, std::string const& keyword)
{
	return get_help_block(block).get_name(keyword);
}

VA(0x0074bd70, 0x97)
std::string get_element_help(std::string const& block, std::string const& keyword)
{
	return get_help_block(block).get_help(keyword);
}

VA(0x0074be10, 0x1fd)
void set_help(t_window* window, t_help_block const& block, std::string const& keyword)
{
	t_item_help const& item = block[keyword];

	window->set_help_balloon_text(item.name);
	window->set_right_click_text(item.help);
}

// Dead in retail (never called).
void set_help_balloon(t_window* window, t_help_block const& block, std::string const& keyword)
{
	t_item_help const& item = block[keyword];

	window->set_help_balloon_text(item.name);
}
