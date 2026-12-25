// The names and the properties of all obstacles of the battlefields, in one file. So the game can
// choose obstacles without a look into the file of each one.
//
// Evidence: the debug map has the names of the classes, the functions and the constants. The names
// of the members are ours.
#ifndef COMBAT_HEADER_TABLE_H
#define COMBAT_HEADER_TABLE_H

#include <streambuf>
#include <string>
#include <vector>

#include "combat_object_model.h"
#include "resource_traits.h"

struct t_combat_header_obstacle_data
{
	std::string                name;
	t_combat_object_model_base model;
}; // SIZE(t_combat_header_obstacle_data, 0x38)

class t_combat_header_table
{
public:
	t_combat_header_table();
	~t_combat_header_table();

	void fill_obstacle_array(std::vector<t_combat_header_obstacle_data>& obstacles) const;
	void get_date_string(std::string& text) const;
	void insert(std::string const& name, t_combat_object_model_base const& model);
	bool read(std::streambuf& stream);
	// The length takes 32 bits here.
	void read_string(std::streambuf& stream, std::string& text);
	void set_date(long month, long day, long year, long hour, long minute);
	long size() const;
	bool write(std::streambuf& stream) const;
	void write_string(std::streambuf& stream, std::string const& text) const;

private:
	std::vector<t_combat_header_obstacle_data> m_obstacles;
	// When the file was made. The game does not use it.
	int m_day;
	int m_month;
	int m_year;
	int m_hour;
	int m_minute;
}; // SIZE(t_combat_header_table, 0x24)

template <>
class t_resource_traits<t_combat_header_table>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_combat_header_table& table)
{
	return table.read(stream);
}

extern std::string const k_combat_header_table_name;
extern std::string const k_combat_header_table_resource_name;

#endif
