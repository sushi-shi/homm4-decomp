// platform/file.h over the two roots.
#include "platform/file.h"

#include "files.h"
#include "host.h"
#include "session.h"
#include "window.h"

#include "platform/clock.h"
#include "platform/notice.h"

#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <filesystem>
#include <system_error>

namespace
{
	// What current_folder reports for the top of the game's folders.
	char const k_game_folder[] = "C:\\Heroes4";

	// The game's names are ASCII, and its own comparisons (stricmp in the "C" locale) change only A to Z. Other
	// bytes must match exactly.
	char lower(char value)
	{
		return value >= 'A' && value <= 'Z' ? static_cast<char>(value - 'A' + 'a') : value;
	}

	std::string lowered(std::string const& text)
	{
		std::string result = text;

		for (char& value : result)
			value = lower(value);
		return result;
	}

	bool same_name(std::string const& left, char const* right)
	{
		std::string::size_type i = 0;

		for (; i < left.size() && right[i] != 0; ++i)
		{
			if (lower(left[i]) != lower(right[i]))
				return false;
		}
		return i == left.size() && right[i] == 0;
	}

	bool exists(std::string const& path, bool* is_folder = nullptr)
	{
		struct stat status;

		if (stat(path.c_str(), &status) != 0)
			return false;
		if (is_folder != nullptr)
			*is_folder = S_ISDIR(status.st_mode);
		return true;
	}

	std::string join(std::string const& folder, std::string const& name)
	{
		if (folder.empty())
			return name;
		if (folder.back() == '/')
			return folder + name;
		return folder + "/" + name;
	}

	// Names the entry of a folder that is spelled like name. The exact spelling wins; otherwise exactly one entry
	// may differ in case.
	bool find_entry(std::string const& folder, std::string const& name, std::string& entry)
	{
		if (exists(join(folder, name)))
		{
			entry = name;
			return true;
		}

		DIR* listing = opendir(folder.empty() ? "." : folder.c_str());

		if (listing == nullptr)
			return false;

		i32         matches = 0;
		std::string match;

		while (dirent const* item = readdir(listing))
		{
			if (same_name(name, item->d_name))
			{
				match = item->d_name;
				++matches;
			}
		}
		closedir(listing);
		if (matches != 1)
			return false;
		entry = match;
		return true;
	}

	// A game path taken apart: a host path from the host's root, or the parts below the top of the game's folders.
	struct t_parsed
	{
		bool                     is_host = false;
		bool                     has_trailing_slash = false;
		std::vector<std::string> parts;
	};

	std::vector<std::string> g_current_folder;

	std::vector<std::string> split(std::string const& path)
	{
		std::vector<std::string> parts;
		std::string::size_type   start = 0;

		while (start <= path.size())
		{
			std::string::size_type end = path.find('/', start);

			if (end == std::string::npos)
				end = path.size();
			if (end > start)
				parts.push_back(path.substr(start, end - start));
			start = end + 1;
		}
		return parts;
	}

	// "." is dropped and ".." removes the part before it; neither climbs above the top.
	void append(std::vector<std::string>& out, std::vector<std::string> const& parts)
	{
		for (std::string const& part : parts)
		{
			if (part == ".")
				continue;
			if (part == "..")
			{
				if (!out.empty())
					out.pop_back();
				continue;
			}
			out.push_back(part);
		}
	}

	t_parsed parse(char const* game_path)
	{
		std::string path(game_path);
		t_parsed    parsed;

		std::replace(path.begin(), path.end(), '\\', '/');
		parsed.has_trailing_slash = !path.empty() && path.back() == '/';
		if (!path.empty() && path[0] == '/')
		{
			parsed.is_host = true;
			append(parsed.parts, split(path));
			return parsed;
		}

		// A drive letter starts at the top; so does k_game_folder itself.
		bool from_top = false;

		if (path.size() >= 2 && path[1] == ':')
		{
			std::string top = std::string(k_game_folder).substr(2);

			std::replace(top.begin(), top.end(), '\\', '/');
			path.erase(0, 2);
			from_top = true;
			if (path.size() >= top.size() && same_name(path.substr(0, top.size()), top.c_str())
       && (path.size() == top.size() || path[top.size()] == '/'))
				path.erase(0, top.size());
		}
		if (!from_top)
			parsed.parts = g_current_folder;
		append(parsed.parts, split(path));
		return parsed;
	}

	// The host's spelling of the parts below a root; true if all exist.
	bool spell_in(std::string const& root, std::vector<std::string> const& parts, std::string& result)
	{
		bool found = true;

		result = root;
		for (std::string const& part : parts)
		{
			std::string entry = part;

			if (found && !find_entry(result, part, entry))
				found = false;
			result = join(result, entry);
		}
		return found;
	}

	bool spell_host(t_parsed const& parsed, std::string& result)
	{
		bool const found = spell_in("/", parsed.parts, result);

		if (parsed.has_trailing_slash && result.back() != '/')
			result += '/';
		return found;
	}

	// The installed game's spelling of a folder, for making the same one in the player's folder.
	std::string installed_spelling(std::vector<std::string> const& parts)
	{
		std::string spelled;

		spell_in(platform::host::data_root(), parts, spelled);

		std::string::size_type const slash = spelled.rfind('/');

		return slash == std::string::npos ? spelled : spelled.substr(slash + 1);
	}

	std::string spell_for_writing(t_parsed const& parsed, bool makes_folders)
	{
		std::string result;

		if (parsed.is_host)
		{
			spell_host(parsed, result);
			return result;
		}
		result = platform::host::user_root();

		std::vector<std::string> prefix;

		for (std::size_t i = 0; i < parsed.parts.size(); ++i)
		{
			std::string const& part = parsed.parts[i];
			std::string        entry;

			prefix.push_back(part);
			if (!find_entry(result, part, entry))
			{
				entry = installed_spelling(prefix);
				if (entry.empty())
					entry = part;
				if (makes_folders && i + 1 < parsed.parts.size())
					mkdir(join(result, entry).c_str(), 0755);
			}
			result = join(result, entry);
		}
		if (parsed.has_trailing_slash)
			result += '/';
		if (makes_folders)
			platform::session::note_written(result);
		return result;
	}

	// A session keeps a copy of each file of the player's folder that the game finds there (session.h).
	std::optional<std::string> spell_for_reading(t_parsed const& parsed)
	{
		std::string result;

		if (parsed.is_host)
			return spell_host(parsed, result) ? std::optional(result) : std::nullopt;
		if (spell_in(platform::host::user_root(), parsed.parts, result))
		{
			platform::session::note_read(result);
			return result;
		}
		if (spell_in(platform::host::data_root(), parsed.parts, result))
			return result;
		return std::nullopt;
	}

	bool wildcard(char const* pattern, char const* name)
	{
		if (*pattern == 0)
			return *name == 0;
		if (*pattern == '*')
		{
			for (char const* rest = name;; ++rest)
			{
				if (wildcard(pattern + 1, rest))
					return true;
				if (*rest == 0)
					return false;
			}
		}
		if (*name == 0)
			return false;
		if (*pattern != '?' && lower(*pattern) != lower(*name))
			return false;
		return wildcard(pattern + 1, name + 1);
	}

	// "*.*" matches a name without a point too, as Windows has it.
	bool matches(std::string const& pattern, char const* name)
	{
		return pattern == "*.*" || wildcard(pattern.c_str(), name);
	}

	// What a mode of fopen does with the file:
	//
	//     r, rb          read      finds a file in either root
	//     r+, rb+        update    finds one too, and changes it
	//     w, a, w+       create    makes one in the player's folder if need be
	enum class t_access
	{
		read,
		update,
		create
	};

	t_access access_of(char const* mode)
	{
		if (strpbrk(mode, "wa") != nullptr)
			return t_access::create;
		return strchr(mode, '+') != nullptr ? t_access::update : t_access::read;
	}

	// Under a replay every file is as old as the replay's day, so that the lists of saved games look the same in
	// every run.
	std::time_t modified(std::time_t on_disk)
	{
		return platform::host::unattended() ? platform::current_time() : on_disk;
	}
}

std::optional<std::string> platform::files::for_reading(char const* game_path)
{
	return spell_for_reading(parse(game_path));
}

std::string platform::files::for_writing(char const* game_path)
{
	return spell_for_writing(parse(game_path), true);
}

bool platform::files::in_installed_game(std::string const& host_path)
{
	std::string const& root = host::data_root();

	return host_path.compare(0, root.size(), root) == 0
	    && (host_path.size() == root.size() || host_path[root.size()] == '/');
}

std::vector<platform::files::t_entry> platform::files::list(char const* game_pattern)
{
	t_parsed             parsed = parse(game_pattern);
	std::vector<t_entry> entries;

	if (parsed.parts.empty())
		return entries;

	std::string const pattern = parsed.parts.back();

	parsed.parts.pop_back();

	std::vector<std::string> folders;
	std::string              spelled;

	if (parsed.is_host)
	{
		if (spell_in("/", parsed.parts, spelled))
			folders.push_back(spelled);
	}
	else
	{
		if (spell_in(host::user_root(), parsed.parts, spelled))
			folders.push_back(spelled);
		if (spell_in(host::data_root(), parsed.parts, spelled))
			folders.push_back(spelled);
	}

	std::vector<std::string> seen;

	for (std::string const& folder : folders)
	{
		DIR* listing = opendir(folder.c_str());

		// The game lists folders that need not exist.
		if (listing == nullptr)
			continue;
		session::note_read(folder);
		while (dirent const* item = readdir(listing))
		{
			std::string const name = item->d_name;
			// The top of the game's folders is like the root of a drive.
			bool const is_link = name == "." || name == "..";

			if ((is_link && (parsed.is_host || parsed.parts.empty())) || !matches(pattern, name.c_str()))
				continue;

			std::string const key = lowered(name);
			std::string const path = join(folder, name);
			struct stat       status;

			if (std::find(seen.begin(), seen.end(), key) != seen.end() || stat(path.c_str(), &status) != 0)
				continue;
			seen.push_back(key);
			if (!is_link)
				session::note_read(path);

			t_entry entry;

			entry.name = name;
			entry.is_folder = S_ISDIR(status.st_mode);
			entry.size = static_cast<std::uint64_t>(status.st_size);
			entry.modified = modified(status.st_mtime);
			entries.push_back(entry);
		}
		closedir(listing);
	}
	// Windows lists a folder in the order of its upper-case names.
	std::sort(entries.begin(), entries.end(), [](t_entry const& left, t_entry const& right) {
		std::string l = left.name;
		std::string r = right.name;

		for (char& value : l)
			value = static_cast<char>(value >= 'a' && value <= 'z' ? value - 'a' + 'A' : value);
		for (char& value : r)
			value = static_cast<char>(value >= 'a' && value <= 'z' ? value - 'a' + 'A' : value);
		return l < r;
	});
	return entries;
}

// The installed game is never written: "r+" of one of its files opens it for reading only.
FILE* platform::open_file(char const* path, char const* mode)
{
	t_parsed const parsed = parse(path);
	t_access const access = access_of(mode);

	// What was drawn is seen before a long read.
	window::present_standing();
	if (access == t_access::create)
	{
		std::string const written = spell_for_writing(parsed, true);
		FILE*             file = fopen(written.c_str(), mode);

		if (file == nullptr)
			report("file", "write %s: %s", written.c_str(), strerror(errno));
		return file;
	}

	std::optional<std::string> const found = spell_for_reading(parsed);

	if (!found)
	{
		errno = ENOENT;
		return nullptr;
	}

	bool const kept = access == t_access::update && files::in_installed_game(*found);

	return fopen(found->c_str(), kept ? "rb" : mode);
}

std::string platform::installed_maps()
{
	std::string folder;

	spell_in(host::data_root(), { "Maps" }, folder);
	return folder;
}

bool platform::belongs_to_installation(std::string const& host_path)
{
	return files::in_installed_game(host_path);
}

std::string platform::file_to_read(char const* path)
{
	t_parsed const                   parsed = parse(path);
	std::optional<std::string> const found = spell_for_reading(parsed);

	window::present_standing();
	return found ? *found : spell_for_writing(parsed, false);
}

std::string platform::file_to_write(char const* path)
{
	return files::for_writing(path);
}

std::string platform::file_to_update(char const* path)
{
	std::optional<std::string> const found = files::for_reading(path);
	std::string const                written = files::for_writing(path);

	if (found && files::in_installed_game(*found))
	{
		std::error_code error;

		std::filesystem::copy_file(*found, written, error);
		if (error)
			report("file", "cannot copy %s to %s: %s", found->c_str(), written.c_str(), error.message().c_str());
	}
	return written;
}

bool platform::delete_file(char const* path)
{
	std::optional<std::string> const found = files::for_reading(path);

	if (!found)
		return false;
	if (files::in_installed_game(*found))
	{
		host::log("%s belongs to the installed game and stays", found->c_str());
		return true;
	}
	if (unlink(found->c_str()) != 0)
	{
		report("file", "cannot delete %s: %s", found->c_str(), strerror(errno));
		return false;
	}
	return true;
}

bool platform::rename_file(char const* from, char const* to)
{
	std::optional<std::string> const found = files::for_reading(from);

	if (!found)
		return false;

	std::string const written = files::for_writing(to);
	std::error_code   error;

	if (files::in_installed_game(*found))
		std::filesystem::copy_file(*found, written, std::filesystem::copy_options::overwrite_existing, error);
	else
		std::filesystem::rename(*found, written, error);
	if (error)
	{
		report("file", "cannot rename %s to %s: %s", found->c_str(), written.c_str(), error.message().c_str());
		return false;
	}
	return true;
}

std::string platform::current_folder()
{
	std::string folder = k_game_folder;

	for (std::string const& part : g_current_folder)
		folder += "\\" + part;
	return folder;
}

bool platform::change_folder(char const* path)
{
	t_parsed const parsed = parse(path);

	if (parsed.is_host)
		return false;
	if (!parsed.parts.empty())
	{
		std::optional<std::string> const found = spell_for_reading(parsed);
		bool                             is_folder = false;

		if (!found || !exists(*found, &is_folder) || !is_folder)
			return false;
	}
	g_current_folder = parsed.parts;
	return true;
}

struct platform::t_file_search
{
	std::vector<files::t_entry> entries;
	std::size_t                 next = 0;
};

platform::t_file_search* platform::find_first(char const* pattern, t_found_file& found)
{
	t_file_search* search = new t_file_search { files::list(pattern), 0 };

	if (find_next(search, found))
		return search;
	delete search;
	return nullptr;
}

bool platform::find_next(t_file_search* search, t_found_file& found)
{
	if (search->next >= search->entries.size())
		return false;

	files::t_entry const& entry = search->entries[search->next++];

	snprintf(found.name, sizeof(found.name), "%s", entry.name.c_str());
	found.is_folder = entry.is_folder;
	found.time_write = entry.modified;
	found.size = static_cast<u32>(entry.size);
	return true;
}

void platform::close_find(t_file_search* search)
{
	delete search;
}
