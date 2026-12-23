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
