// The settings that the game keeps in the registry.
#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include <string>

void set_default_configuration_key_name(std::string const& name);
bool get_config_value(char const* key_name, char const* name, int& value, bool is_global);
bool get_config_value(char const* name, int& value, bool is_global);
bool get_config_value(char const* key_name, char const* name, std::string& value, bool is_global);
bool get_config_value(char const* name, std::string& value, bool is_global);
void set_config_value(char const* key_name, char const* name, int value, bool is_global);
void set_config_value(char const* name, int value, bool is_global);
void set_config_value(char const* key_name, char const* name, std::string const& value, bool is_global);
void set_config_value(char const* name, std::string const& value, bool is_global);

#endif
