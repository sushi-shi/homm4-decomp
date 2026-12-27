// platform/settings.h over a file in the player's folder, registry.reg, in the text of REGEDIT4:
//
//     REGEDIT4
//
//     [HKEY_CURRENT_USER\SOFTWARE\New World Computing\Heroes of Might and Magic IV]
//     "resolution"=dword:00000400
//     "last_map"="maps\\tutorial.h4c"
//
// The names of keys and values compare without regard to ASCII case, as in the registry. The file is written again
// after every change. A value of another kind than the game writes (hex:...) is kept as its text.
#include "platform/settings.h"

#include "host.h"

#include "platform/notice.h"

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <variant>

namespace
{
	// A number, a text, or the text of a line the game does not make.
	struct t_other
	{
		std::string text;
	};

	using t_value = std::variant<std::uint32_t, std::string, t_other>;

	std::string lowered(std::string const& text)
	{
		std::string result = text;

		for (char& value : result)
		{
			if (value >= 'A' && value <= 'Z')
				value = static_cast<char>(value - 'A' + 'a');
		}
		return result;
	}

	struct t_key
	{
		std::string name;
		// The lowered name of a value -> its spelling and the value.
		std::map<std::string, std::pair<std::string, t_value>> values;
	};

	using t_keys = std::map<std::string, t_key>;

	std::string file_path()
	{
		return platform::host::user_root() + "/registry.reg";
	}

	std::string quoted(std::string const& text)
	{
		std::string result = "\"";

		for (char value : text)
		{
			if (value == '\\' || value == '"')
				result += '\\';
			result += value;
		}
		return result + "\"";
	}

	bool unquote(std::string const& line, std::string::size_type& at, std::string& out)
	{
		if (at >= line.size() || line[at] != '"')
			return false;
		out.clear();
		for (++at; at < line.size(); ++at)
		{
			if (line[at] == '\\' && at + 1 < line.size())
			{
				out += line[++at];
				continue;
			}
			if (line[at] == '"')
			{
				++at;
				return true;
			}
			out += line[at];
		}
		return false;
	}

	void save(t_keys const& keys)
	{
		// Written beside the old file and renamed over it, so that a run that ends here leaves the settings it had.
		std::string const next = file_path() + ".new";
		std::ofstream     file(next, std::ios::binary | std::ios::trunc);

		file << "REGEDIT4\r\n";
		for (auto const& [folded, key] : keys)
		{
			file << "\r\n[" << key.name << "]\r\n";
			for (auto const& [lower, entry] : key.values)
			{
				file << quoted(entry.first) << "=";
				if (std::uint32_t const* number = std::get_if<std::uint32_t>(&entry.second))
				{
					char hex[16];

					std::snprintf(hex, sizeof(hex), "dword:%08x", static_cast<unsigned>(*number));
					file << hex;
				}
				else if (std::string const* text = std::get_if<std::string>(&entry.second))
					file << quoted(*text);
				else
					file << std::get<t_other>(entry.second).text;
				file << "\r\n";
			}
		}
		file.close();
		if (!file || std::rename(next.c_str(), file_path().c_str()) != 0)
			platform::report("settings", "cannot write %s: %s", file_path().c_str(), std::strerror(errno));
	}

	// The value after the "=" of a line.
	t_value parse(std::string const& text)
	{
		if (text[0] == '"')
		{
			std::string            string;
			std::string::size_type at = 0;

			if (unquote(text, at, string) && at == text.size())
				return string;
		}
		else if (text.compare(0, 6, "dword:") == 0)
		{
			char*               end = nullptr;
			std::uint32_t const number = static_cast<std::uint32_t>(std::strtoul(text.c_str() + 6, &end, 16));

			if (text.size() > 6 && *end == 0)
				return number;
		}
		return t_other { text };
	}

	// No file yet means a player who starts for the first time. A line that is no setting is reported and lost at
	// the next change.
	t_keys load()
	{
		t_keys        keys;
		std::ifstream file(file_path(), std::ios::binary);
		std::string   line;
		t_key*        key = nullptr;

		for (int count = 1; std::getline(file, line); ++count)
		{
			if (!line.empty() && line.back() == '\r')
				line.pop_back();
			if (line.empty() || line == "REGEDIT4")
				continue;
			if (line.size() > 2 && line[0] == '[' && line.back() == ']')
			{
				std::string const name = line.substr(1, line.size() - 2);

				key = &keys[lowered(name)];
				key->name = name;
				continue;
			}

			std::string::size_type at = 0;
			std::string            name;

			if (key != nullptr && unquote(line, at, name) && at + 1 < line.size() && line[at] == '=')
				key->values[lowered(name)] = std::make_pair(name, parse(line.substr(at + 1)));
			else
				platform::report("settings", "%s line %d is not a setting: %s", file_path().c_str(), count, line.c_str());
		}
		return keys;
	}

	// The player's settings, read when the game first asks for one.
	t_keys& stored()
	{
		// Never given back: the game's global objects go after the platform's local ones would, and may still ask.
		static t_keys& keys = *new t_keys(load());

		return keys;
	}

	std::string key_name(platform::t_settings_root root, char const* key)
	{
		return std::string(root == platform::k_settings_user ? "HKEY_CURRENT_USER\\" : "HKEY_LOCAL_MACHINE\\") + key;
	}

	// The value of that name, or null.
	t_value const* find(platform::t_settings_root root, char const* key, char const* name)
	{
		t_keys const&          keys = stored();
		t_keys::const_iterator found = keys.find(lowered(key_name(root, key)));

		if (found == keys.end())
			return nullptr;

		auto const value = found->second.values.find(lowered(name));

		return value == found->second.values.end() ? nullptr : &value->second.second;
	}

	void store(platform::t_settings_root root, char const* key, char const* name, t_value const& value)
	{
		t_keys&           keys = stored();
		std::string const full = key_name(root, key);
		t_key&            entry = keys[lowered(full)];

		if (entry.name.empty())
			entry.name = full;
		entry.values[lowered(name)] = std::make_pair(std::string(name), value);
		save(keys);
	}
}

bool platform::read_setting(t_settings_root root, char const* key, char const* name, int& value)
{
	t_value const* found = find(root, key, name);

	if (found == nullptr || !std::holds_alternative<std::uint32_t>(*found))
		return false;
	value = static_cast<int>(std::get<std::uint32_t>(*found));
	return true;
}

bool platform::read_setting(t_settings_root root, char const* key, char const* name, std::string& value)
{
	t_value const* found = find(root, key, name);

	if (found == nullptr || !std::holds_alternative<std::string>(*found))
		return false;
	value = std::get<std::string>(*found);
	return true;
}

void platform::write_setting(t_settings_root root, char const* key, char const* name, int value)
{
	store(root, key, name, static_cast<std::uint32_t>(value));
}

void platform::write_setting(t_settings_root root, char const* key, char const* name, char const* value)
{
	store(root, key, name, std::string(value));
}
