#include "precompiled.h"

#include "strip_resource_name.h"

std::string strip_extension(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		name.erase(position);
	return name;
}

std::string strip_prefix(std::string name)
{
	int position = name.find('.');

	if (position != std::string::npos)
		name.erase(0, position + 1);
	return name;
}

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

// Never called, like the four below.
std::string strip_folder(std::string name)
{
	int position = name.rfind('\\');

	if (position != std::string::npos)
		name.erase(0, position + 1);
	return name;
}

// Never called.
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

// Never called: "folder\" of "type.folder\name.extension", nothing without a folder.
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

// Never called.
std::string get_prefix(std::string name)
{
	int position = name.find('.');

	if (position == std::string::npos)
		position = 0;
	name.erase(position);
	return name;
}

// Never called.
std::string get_extension(std::string name)
{
	int position = name.rfind('.');

	if (position != std::string::npos)
		position++;
	name.erase(0, position);
	return name;
}
