#include "session.h"

#include "host.h"
#include "system.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <set>
#include <system_error>
#include <utility>
#include <vector>

namespace platform::session
{
namespace
{
	namespace fs = std::filesystem;

	struct t_session
	{
		std::string user_root;
		std::string folder;
		std::string start;
		std::FILE*  log = nullptr;
		// Files of the player's folder copied into start/ or written, relative.
		std::set<std::string> seen;
	};

	// The program's session, if it keeps one.
	std::optional<t_session> g_session;
	void (*g_flush_recording)() = [] {};

	std::string stamp(char const* format)
	{
		std::time_t now = std::time(nullptr);
		struct tm   parts;
		char        text[64];

		localtime_r(&now, &parts);
		std::strftime(text, sizeof(text), format, &parts);
		return text;
	}

	// The newest session folders stay; the oldest go first. The names sort by their time.
	void rotate(fs::path const& sessions, std::size_t keep)
	{
		std::error_code       error;
		std::vector<fs::path> folders;

		for (fs::directory_iterator at(sessions, error), end; !error && at != end; at.increment(error))
		{
			if (at->is_directory(error))
				folders.push_back(at->path());
		}
		std::sort(folders.begin(), folders.end());
		while (folders.size() > keep)
		{
			fs::remove_all(folders.front(), error);
			folders.erase(folders.begin());
		}
	}

	// The path relative to the player's folder, or nothing when it lies outside it, is the folder itself or
	// belongs to the sessions.
	std::optional<std::string> relative_to_user(t_session const& session, std::string const& path)
	{
		std::string const& root = session.user_root;

		if (path.size() <= root.size() + 1 || path.compare(0, root.size(), root) != 0 || path[root.size()] != '/')
			return std::nullopt;

		std::string relative = path.substr(root.size() + 1);

		if (relative == "sessions" || relative.compare(0, 9, "sessions/") == 0)
			return std::nullopt;
		return relative;
	}
}

std::optional<std::string> startup(std::string const& user_root)
{
	fs::path const  sessions = fs::path(user_root) / "sessions";
	std::error_code error;

	fs::create_directories(sessions, error);
	rotate(sessions, k_kept_sessions - 1);

	std::string const name = stamp("%Y-%m-%d_%H-%M-%S");
	fs::path          folder = sessions / name;

	for (i32 suffix = 2; fs::exists(folder, error); ++suffix)
		folder = sessions / (name + "-" + std::to_string(suffix));
	if (!fs::create_directories(folder / "start", error))
	{
		std::fprintf(stderr, "[homm4] cannot create the session folder %s\n", folder.c_str());
		return std::nullopt;
	}
	g_session.emplace();
	g_session->user_root = user_root;
	g_session->folder = folder.string();
	g_session->start = (folder / "start").string();
	g_session->log = std::fopen((folder / "session.log").c_str(), "w");
	// The settings are read before the game asks for any file.
	note_read(user_root + "/registry.reg");
	system::install_crash_handler(g_session->folder + "/crash.txt", g_session->folder + "/last-screen.bmp");
	return (folder / "input.replay.gz").string();
}

void describe_host()
{
	if (!g_session)
		return;
	host::log("session %s", g_session->folder.c_str());
	host::log("installed game %s", host::data_root().c_str());
	host::log("player's folder %s", host::user_root().c_str());

	char const* video = SDL_GetCurrentVideoDriver();

	host::log("SDL %d.%d.%d, video driver %s", SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION,
           video != nullptr ? video : "none");
}

void log(char const* line)
{
	if (!g_session || g_session->log == nullptr)
		return;
	std::fprintf(g_session->log, "%s %10u %s\n", stamp("%H:%M:%S").c_str(), host::clock_unread(), line);
	std::fflush(g_session->log);
}

void note_read(std::string const& host_path)
{
	if (!g_session)
		return;

	std::optional<std::string> const relative = relative_to_user(*g_session, host_path);

	if (!relative || !g_session->seen.insert(*relative).second)
		return;

	std::error_code error;
	fs::path const  target = fs::path(g_session->start) / *relative;

	if (fs::is_directory(host_path, error))
		fs::create_directories(target, error);
	else if (fs::exists(host_path, error))
	{
		fs::create_directories(target.parent_path(), error);
		fs::copy_file(host_path, target, fs::copy_options::overwrite_existing, error);
	}
}

void note_written(std::string const& host_path)
{
	if (!g_session)
		return;

	std::optional<std::string> const relative = relative_to_user(*g_session, host_path);

	if (relative && g_session->seen.insert(*relative).second)
		host::log("writes %s", relative->c_str());
}

void set_recording_flush(void (*flush)())
{
	g_flush_recording = flush;
}

void flush_recording()
{
	g_flush_recording();
}

void finish()
{
	if (!g_session)
		return;

	char const* audio = SDL_GetCurrentAudioDriver();

	host::log("audio driver %s", audio != nullptr ? audio : "none");
	host::log("the program ends normally");
	if (std::FILE* log = std::exchange(g_session->log, nullptr))
		std::fclose(log);
}
}
