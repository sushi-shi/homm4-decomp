#include "precompiled.h"

#include "combat_header_table.h"

#include "format_string.h"
#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x00982720)
char const t_resource_traits<t_combat_header_table>::prefix[] = "combat_header_table_cache";
DATA(0x0098273c)
char const t_resource_traits<t_combat_header_table>::extension[] = "dat";

DATA(0x00aa6f70)
std::string const k_combat_header_table_resource_name = "combat_header";
DATA(0x00aa6f60)
std::string const k_combat_header_table_name = format_string("%s.%s.h4d", t_resource_traits<t_combat_header_table>::prefix,
                                                             k_combat_header_table_resource_name.c_str());

VA(0x005ff300, 0x16)
t_combat_header_table::t_combat_header_table()
{
}

VA(0x005ff320, 0xc1)
t_combat_header_table::~t_combat_header_table()
{
}

VA(0x005ff3f0, 0x159)
void t_combat_header_table::fill_obstacle_array(std::vector<t_combat_header_obstacle_data>& obstacles) const
{
	std::vector<t_combat_header_obstacle_data>::const_iterator obstacle;

	for (obstacle = m_obstacles.begin(); obstacle != m_obstacles.end(); obstacle++)
	{
		t_combat_header_obstacle_data data;

		data.name = obstacle->name;
		data.model = obstacle->model;
		obstacles.push_back(data);
	}
}

VA(0x005ff650, 0x252)
bool t_combat_header_table::read(std::streambuf& stream)
{
	try
	{
		m_date[1] = get<long>(stream);
		m_date[0] = get<long>(stream);
		m_date[2] = get<long>(stream);
		m_date[3] = get<long>(stream);
		m_date[4] = get<long>(stream);

		long count = get<long>(stream);

		m_obstacles.resize(count);

		std::vector<t_combat_header_obstacle_data>::iterator obstacle;

		for (obstacle = m_obstacles.begin(); obstacle != m_obstacles.end(); obstacle++)
		{
			read_string(stream, obstacle->name);
			obstacle->model.read(stream);
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	return true;
}

VA(0x005ff8f0, 0x157)
void t_combat_header_table::read_string(std::streambuf& stream, std::string& text)
{
	long length = get<long>(stream);

	text.resize(length);

	std::string::iterator character;

	for (character = text.begin(); character != text.end(); character++)
		*character = get<char>(stream);
}

// Dead in retail (never called).
long t_combat_header_table::size() const
{
	return m_obstacles.size();
}
