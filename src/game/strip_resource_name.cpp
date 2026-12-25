#include "precompiled.h"

#include "strip_resource_name.h"

#include "va.h"

VA(0x00879dd0, 0x174)
std::string strip_extension(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		name.erase(position);
	return name;
}

VA(0x00879f50, 0x182)
std::string strip_prefix(std::string name)
{
	int position = name.find('.');

	if (position != std::string::npos)
		name.erase(0, position + 1);
	return name;
}

VA(0x0087a0e0, 0x1fe)
std::string strip_type_and_extension(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		name.erase(position);
	position = name.find('.');
	if (position != std::string::npos)
		name.erase(0, position + 1);
	return name;
}

// Dead in retail (never called), like the three below.
//
// Evidence: the sizes and calls of the four are those of the debug build of October 2002; that the folder ends with a backslash is
// ours. That build has a fifth, get_folder_name(std::string), whose 0x12c bytes and eleven calls do not tell what it cuts off.
std::string strip_folder(std::string name)
{
	int position = name.rfind('\\');

	if (position != std::string::npos)
		name.erase(0, position + 1);
	return name;
}

// Dead in retail (never called).
std::string strip_folder_and_extension(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		name.erase(position);
	position = name.rfind('\\');
	if (position != std::string::npos)
		name.erase(0, position + 1);
	return name;
}

// Dead in retail (never called).
std::string get_prefix(std::string name)
{
	int position = name.find('.');

	if (position == std::string::npos)
		position = 0;
	name.erase(position);
	return name;
}

// Dead in retail (never called).
std::string get_extension(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		position++;
	name.erase(0, position);
	return name;
}
