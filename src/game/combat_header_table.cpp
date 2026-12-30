#include "precompiled.h"

#include "combat_header_table.h"

#include "format_string.h"
#include "resource_traits.h"
#include "streambuf_operators.h"

DATA_AT(0x00982720)
char const t_resource_traits<t_combat_header_table>::prefix[] = "combat_header_table_cache";
DATA_AT(0x0098273c)
char const t_resource_traits<t_combat_header_table>::extension[] = "dat";

DATA_AT(0x00aa6f70)
std::string const k_combat_header_table_resource_name = "combat_header";
DATA_AT(0x00aa6f60)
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

// Dead in retail (never called): the date and the time of the table as a text, such as
// "3/14/2002   2:05 PM".
//
// Evidence: size and calls are those of the debug build, and the Mac version keeps the four texts
// between those of combat_creature and combat_label. How the hour is taken apart is a guess: "/"
// and "%" have the 39 bytes that stand in front of the first text there, and so has "m_hour < 12 ||
// m_hour == 24" in place of the division.
void t_combat_header_table::get_date_string(std::string& text) const
{
	int hour = m_hour % 12;

	if (m_hour / 12 == 0)
	{
		if (m_minute < 10)
			text = format_string("%i/%i/%i   %i:0%i AM", m_month, m_day, m_year, m_hour, m_minute);
		else
			text = format_string("%i/%i/%i   %i:%i AM", m_month, m_day, m_year, m_hour, m_minute);
	}
	else
	{
		if (m_minute < 10)
			text = format_string("%i/%i/%i   %i:0%i PM", m_month, m_day, m_year, hour, m_minute);
		else
			text = format_string("%i/%i/%i   %i:%i PM", m_month, m_day, m_year, hour, m_minute);
	}
}

// Dead in retail (never called).
void t_combat_header_table::insert(std::string const& name, t_combat_object_model_base const& model)
{
	t_combat_header_obstacle_data data;

	data.name = name;
	data.model = model;
	m_obstacles.push_back(data);
}

VA(0x005ff650, 0x252)
bool t_combat_header_table::read(std::streambuf& stream)
{
	try
	{
		m_month = get<unsigned long>(stream);
		m_day = get<unsigned long>(stream);
		m_year = get<unsigned long>(stream);
		m_hour = get<unsigned long>(stream);
		m_minute = get<unsigned long>(stream);

		long count = get<unsigned long>(stream);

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
	long length = get<unsigned long>(stream);

	text.resize(length);

	std::string::iterator character;

	for (character = text.begin(); character != text.end(); character++)
		*character = get<char>(stream);
}

// Dead in retail (never called).
void t_combat_header_table::set_date(long month, long day, long year, long hour, long minute)
{
	m_month = month;
	m_day = day;
	m_year = year;
	m_hour = hour;
	m_minute = minute;
}

// Dead in retail (never called).
long t_combat_header_table::size() const
{
	return m_obstacles.size();
}

// Dead in retail (never called).
//
//     4       4     4      4      4        4       for each obstacle: 4, its name, its model
//     +-------+-----+------+------+--------+-------+--------+------+-------+-----
//     | month | day | year | hour | minute | count | length | name | model | ...
//     +-------+-----+------+------+--------+-------+--------+------+-------+-----
bool t_combat_header_table::write(std::streambuf& stream) const
{
	try
	{
		put<long>(stream, m_month);
		put<long>(stream, m_day);
		put<long>(stream, m_year);
		put<long>(stream, m_hour);
		put<long>(stream, m_minute);
		put<long>(stream, m_obstacles.size());

		std::vector<t_combat_header_obstacle_data>::const_iterator obstacle;

		for (obstacle = m_obstacles.begin(); obstacle != m_obstacles.end(); obstacle++)
		{
			write_string(stream, obstacle->name);
			obstacle->model.write(stream);
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

// Dead in retail (never called).
void t_combat_header_table::write_string(std::streambuf& stream, std::string const& text) const
{
	put<long>(stream, text.length());

	std::string::const_iterator character;

	for (character = text.begin(); character != text.end(); character++)
		put<char>(stream, *character);
}
