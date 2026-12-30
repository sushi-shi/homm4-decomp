#include "precompiled.h"

#include "interface_help.h"

#include "pointer_cache.h"
#include "table.h"
#include "window.h"

static t_item_help const k_no_help("", "");

namespace
{
	// The columns of the table: the window is the block, and the first text its balloon.
	enum t_help_column : i32
	{
		k_column_window,
		k_column_item,
		k_column_balloon_text,
		k_column_right_click_text
	};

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

std::string t_help_block::get_name(std::string const& keyword) const
{
	t_item_map::const_iterator item = m_items.find(keyword);

	if (item == m_items.end())
		return "";
	return item->second->name;
}

std::string t_help_block::get_help(std::string const& keyword) const
{
	t_item_map::const_iterator item = m_items.find(keyword);

	if (item == m_items.end())
		return "";
	return item->second->help;
}

t_item_help const& t_help_block::operator[](std::string const& keyword) const
{
	t_item_map::const_iterator item = m_items.find(keyword);

	if (item == m_items.end())
		return k_no_help;
	return *item->second;
}

// A row has the names of the block and of the item, the name to show and the help text.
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
		if ((*row)[k_column_window].empty())
			continue;
		block_name = (*row)[k_column_window];

		t_counted_ptr<t_help_block> block;
		iterator                    entry = find(block_name);

		if (entry != end())
			block = entry->second;
		else
		{
			block = new t_help_block;
			insert(value_type(block_name, block));
		}
		if (row->size() > k_column_balloon_text)
			name = (*row)[k_column_balloon_text];
		else
			name = "";
		if (row->size() > k_column_right_click_text)
			help = (*row)[k_column_right_click_text];
		else
			help = std::string();
		block->add((*row)[k_column_item], name, help);
	}
}

t_help_block const& get_help_block(std::string const& name)
{
	static t_help_table table;

	return table[name];
}

std::string get_element_name(std::string const& block, std::string const& keyword)
{
	return get_help_block(block).get_name(keyword);
}

std::string get_element_help(std::string const& block, std::string const& keyword)
{
	return get_help_block(block).get_help(keyword);
}

void set_help(t_window* window, t_help_block const& block, std::string const& keyword)
{
	t_item_help const& item = block[keyword];

	window->set_help_balloon_text(item.name);
	window->set_right_click_text(item.help);
}

// Never called.
void set_help_balloon(t_window* window, t_help_block const& block, std::string const& keyword)
{
	t_item_help const& item = block[keyword];

	window->set_help_balloon_text(item.name);
}
