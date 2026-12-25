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

// Dead in retail (never called), like the four below.
//
// Evidence: the sizes and calls of the five are those of the debug build; that the folder ends with
// a backslash is ours.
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

// Dead in retail (never called): "folder\" of "type.folder\name.extension",
// nothing without a folder.
//
// Evidence: the characters are ours. `name = '.'` for an empty name instead of the backslash
// for one that is not has the same size and calls.
std::string get_folder_name(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		name.erase(position);
	position = name.find('.');
	if (position != std::string::npos)
		name.erase(0, position + 1);
	position = name.rfind('\\');
	if (position == std::string::npos)
		name.erase();
	else
		name.erase(position);
	if (!name.empty())
		name += '\\';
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
