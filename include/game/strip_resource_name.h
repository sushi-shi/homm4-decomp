// Takes the name of a file in an archive apart: type.name.extension. With a
// folder in front, it is a path.
#ifndef STRIP_RESOURCE_NAME_H
#define STRIP_RESOURCE_NAME_H

#include <string>

std::string strip_extension(std::string name);
std::string strip_prefix(std::string name);
std::string strip_type_and_extension(std::string name);
// Dead in retail (never called): these five.
std::string strip_folder(std::string name);
std::string strip_folder_and_extension(std::string name);
std::string get_folder_name(std::string name);
std::string get_prefix(std::string name);
std::string get_extension(std::string name);

#endif
