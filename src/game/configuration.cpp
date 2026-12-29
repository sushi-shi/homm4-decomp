#include "precompiled.h"

#include "configuration.h"

#include <string.h>
#include <windows.h>

namespace
{

class t_registry_key
{
public:
	t_registry_key(bool for_user, char const* name);
	t_registry_key(HKEY parent, char const* name); // Dead in retail (never called)
	t_registry_key(t_registry_key const& parent, char const* name); // Dead in retail (never called)
	~t_registry_key();

	bool get_int(char const* name, int& value) const;
	bool get_string(char const* name, std::string& value) const;
	void set_value(char const* name, int value);
	void set_value(char const* name, char const* value);

protected:
	void open(HKEY parent, char const* name);

	HKEY m_key;
};

t_registry_key::t_registry_key(bool for_user, char const* name)
{
	if (for_user)
		open(HKEY_CURRENT_USER, name);
	else
		open(HKEY_LOCAL_MACHINE, name);
}

t_registry_key::t_registry_key(HKEY parent, char const* name)
{
	open(parent, name);
}

t_registry_key::t_registry_key(t_registry_key const& parent, char const* name)
{
	open(parent.m_key, name);
}

VA(0x0063b630, 0xa)
t_registry_key::~t_registry_key()
{
	RegCloseKey(m_key);
}

bool t_registry_key::get_int(char const* name, int& value) const
{
	DWORD type;
	DWORD size = sizeof(int);
	long  result = RegQueryValueEx(m_key, name, NULL, &type, reinterpret_cast<BYTE*>(&value), &size);

	if (result != ERROR_SUCCESS)
		return false;
	if (type != REG_DWORD)
		return false;
	return true;
}

// Retail bug: the size counts the zero at the end of the text, so the string gets it as a
// last character of its own.
bool t_registry_key::get_string(char const* name, std::string& value) const
{
	DWORD type;
	DWORD size = 0;
	long  result = RegQueryValueEx(m_key, name, NULL, &type, NULL, &size);

	if (result != ERROR_SUCCESS)
		return false;
	if (type != REG_SZ)
		return false;
	value.resize(size);
	result = RegQueryValueEx(m_key, name, NULL, &type, reinterpret_cast<BYTE*>(value.begin()), &size);
	if (result != ERROR_SUCCESS)
		return false;
	return true;
}

void t_registry_key::set_value(char const* name, int value)
{
	RegSetValueEx(m_key, name, 0, REG_DWORD, reinterpret_cast<BYTE*>(&value), sizeof(value));
}

void t_registry_key::set_value(char const* name, char const* value)
{
	BYTE const* data = reinterpret_cast<BYTE const*>(value);

	RegSetValueEx(m_key, name, 0, REG_SZ, data, strlen(value) + 1);
}

// Makes the key if there is none.
//
// Retail bug: nobody asks whether that worked. If it did not, m_key has no value, and the functions
// above go on with it.
void t_registry_key::open(HKEY parent, char const* name)
{
	DWORD disposition;

	RegCreateKeyEx(parent, name, 0, "", REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &m_key, &disposition);
}

}

DATA_AT(0x00aaf0a8)
static std::string g_default_key_name;

VA(0x0063b6c0, 0x174)
void set_default_configuration_key_name(std::string const& name)
{
	g_default_key_name = name;
}

// Dead in retail (never called).
bool get_config_value(char const* key_name, char const* name, int& value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	return key.get_int(name, value);
}

VA(0x0063b840, 0xbf)
bool get_config_value(char const* name, int& value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	return key.get_int(name, value);
}

VA(0x0063b900, 0x17f)
bool get_config_value(char const* key_name, char const* name, std::string& value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	return key.get_string(name, value);
}

VA(0x0063ba80, 0x183)
bool get_config_value(char const* name, std::string& value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	return key.get_string(name, value);
}

// Dead in retail (never called).
void set_config_value(char const* key_name, char const* name, int value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	key.set_value(name, value);
}

VA(0x0063bc10, 0x93)
void set_config_value(char const* name, int value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	key.set_value(name, value);
}

// Dead in retail (never called).
void set_config_value(char const* key_name, char const* name, std::string const& value, bool for_user)
{
	t_registry_key key(for_user, key_name);

	key.set_value(name, value.c_str());
}

VA(0x0063bcb0, 0xa2)
void set_config_value(char const* name, std::string const& value, bool for_user)
{
	t_registry_key key(for_user, g_default_key_name.c_str());

	key.set_value(name, value.c_str());
}
