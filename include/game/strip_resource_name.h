// Takes the name of a file in an archive apart: type.name.extension.
#ifndef STRIP_RESOURCE_NAME_H
#define STRIP_RESOURCE_NAME_H

#include <string>

std::string strip_extension(std::string name);
std::string strip_prefix(std::string name);
std::string strip_type_and_extension(std::string name);

#endif
