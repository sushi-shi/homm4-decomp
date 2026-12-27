#include "precompiled.h"

#include "configuration.h"

#include <string.h>

#include "platform/settings.h"

namespace
{

class t_registry_key
{
public:
	t_registry_key(bool for_user, char const* name);

	bool get_int(char const* name, i32& value) const;
	bool get_string(char const* name, std::string& value) const;
	void set_value(char const* name, i32 value);
	void set_value(char const* name, char const* value);

protected:
	platform::t_settings_root m_root;
	std::string               m_key;
};

t_registry_key::t_registry_key(bool for_user, char const* name)
{
	if (for_user)
		m_root = platform::k_settings_user;
	else
		m_root = platform::k_settings_computer;
	m_key = name;
}

bool t_registry_key::get_int(char const* name, i32& value) const
{
	return platform::read_setting(m_root, m_key.c_str(), name, value);
}

// Retail bug: the size counts the zero at the end of the text, so the string gets it as a
// last character of its own.
bool t_registry_key::get_string(char const* name, std::string& value) const
{
	if (!platform::read_setting(m_root, m_key.c_str(), name, value))
		return false;
	value += '\0';
	return true;
}

void t_registry_key::set_value(char const* name, i32 value)
{
	platform::write_setting(m_root, m_key.c_str(), name, value);
}

void t_registry_key::set_value(char const* name, char const* value)
{
	platform::write_setting(m_root, m_key.c_str(), name, value);
}

}

static std::string g_default_key_name;

void set_default_configuration_key_name(std::string const& name)
{
	g_default_key_name = name;
}

// Never called.
bool get_config_value(char const* key_name, char const* name, i32& value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	return key.get_int(name, value);
}

bool get_config_value(char const* name, i32& value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	return key.get_int(name, value);
}

bool get_config_value(char const* key_name, char const* name, std::string& value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	return key.get_string(name, value);
}

bool get_config_value(char const* name, std::string& value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	return key.get_string(name, value);
}

// Never called.
void set_config_value(char const* key_name, char const* name, i32 value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	key.set_value(name, value);
}

void set_config_value(char const* name, i32 value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	key.set_value(name, value);
}

// Never called.
void set_config_value(char const* key_name, char const* name, std::string const& value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	key.set_value(name, value.c_str());
}

void set_config_value(char const* name, std::string const& value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	key.set_value(name, value.c_str());
}
