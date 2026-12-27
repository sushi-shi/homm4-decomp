#include "host.h"

#include "audio.h"
#include "files.h"
#include "session.h"
#include "system.h"
#include "window.h"

#include "platform/clock.h"
#include "platform/notice.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <memory>
#include <mutex>
#include <set>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

#include <strings.h>

namespace platform::host
{
namespace
{
	namespace fs = std::filesystem;

	// --- The clock -------------------------------------------------------------------------------------------

	// The clock starts here, so that the game's arithmetic on times near zero never matters, and stays well away
	// from the end of 32 bits.
	std::uint32_t const k_clock_start = 1000000;
	// A task that reads the clock this often without waiting is polling it; the clock moves on by a millisecond so
	// that it can finish.
	i32 const k_reads_per_millisecond = 10000;

	std::uint32_t g_now = k_clock_start;
	i32           g_reads = 0;
	// Each wait also lasts that long on the host.
	bool g_paced = true;
	// The host's time that the clock's start stands for. When the game computes, the host gets ahead. With a
	// person the clock then steps on (clock_lag); a replay has its script for that and only moves the origin.
	std::chrono::steady_clock::time_point g_pace_origin;
	std::chrono::milliseconds const       k_pace_slack(50);

	std::chrono::steady_clock::time_point host_time_of(std::uint32_t clock)
	{
		return g_pace_origin + std::chrono::milliseconds(clock - k_clock_start);
	}

	bool reached(std::uint32_t now, std::uint32_t deadline)
	{
		return static_cast<std::int32_t>(now - deadline) >= 0;
	}

	bool earlier(std::uint32_t left, std::uint32_t right)
	{
		return static_cast<std::int32_t>(left - right) < 0;
	}

	// --- Tasks -----------------------------------------------------------------------------------------------

	// A task starts, takes turns with the main one, and ends:
	//
	//     fresh ---> running <---> waiting
	//                   |
	//                   +---> finished
	struct t_fresh
	{
	};
	struct t_running
	{
	};
	// The main task asks ready while the task rests, so the game's state is never read by two at once.
	struct t_waiting
	{
		std::function<bool()> const* ready;
		std::optional<std::uint32_t> deadline;
	};
	struct t_finished
	{
	};

	struct t_task
	{
		t_task_id                                               id;
		std::variant<t_fresh, t_running, t_waiting, t_finished> state;
		system::t_flow                                          flow;

		// The main task.
		t_task()
			: id(k_main_task), state(t_running())
		{
		}
		t_task(t_task_id number, std::function<void()> body);
	};

	// The main task and the others in the order they were started. They last as long as the program: at its end
	// some still rest.
	t_task& main_task()
	{
		static t_task& task = *new t_task;

		return task;
	}

	std::vector<std::unique_ptr<t_task>>& g_tasks = *new std::vector<std::unique_ptr<t_task>>;

	// The task whose turn it is; null on a thread that is none of the game's, such as the sound device's.
	thread_local t_task* g_task = nullptr;

	t_task::t_task(t_task_id number, std::function<void()> body)
		: id(number), state(t_fresh()), flow([this, body = std::move(body)] {
			  g_task = this;
			  body();
			  state = t_finished();
		  }, main_task().flow)
	{
	}

	// The caller rests until a task switches back to it.
	void switch_to(t_task& self, t_task& next)
	{
		self.flow.switch_to(next.flow);
		g_task = &self;
	}

	bool can_run(t_task const& task, std::uint32_t now)
	{
		if (t_waiting const* waiting = std::get_if<t_waiting>(&task.state))
			return (waiting->deadline && reached(now, *waiting->deadline)) || (*waiting->ready)();
		return true;
	}

	// The main task gives every task that can run one turn, in the order they were started.
	void run_ready_tasks()
	{
		for (std::size_t i = 0; i < g_tasks.size();)
		{
			t_task& task = *g_tasks[i];

			if (can_run(task, g_now))
			{
				task.state = t_running();
				switch_to(main_task(), task);
			}
			if (std::holds_alternative<t_finished>(task.state))
				g_tasks.erase(g_tasks.begin() + static_cast<std::ptrdiff_t>(i));
			else
				++i;
		}
	}

	// The earliest time at which a waiting task goes on by itself, if any.
	std::optional<std::uint32_t> next_deadline()
	{
		std::optional<std::uint32_t> first;

		for (std::unique_ptr<t_task> const& task : g_tasks)
		{
			t_waiting const* waiting = std::get_if<t_waiting>(&task->state);

			if (waiting != nullptr && waiting->deadline && (!first || earlier(*waiting->deadline, *first)))
				first = waiting->deadline;
		}
		return first;
	}

	enum class t_wake
	{
		at_the_time,  // only when the time has come
		at_an_event   // or when the system has something for the window
	};

	// Lets time pass for a main task that nothing else can satisfy: up to the deadline, but no further than the
	// next moment at which a task or the replay has something to do.
	void pass_time(std::uint32_t deadline, t_wake wake)
	{
		window::present();

		std::uint32_t target = deadline;

		if (std::optional<std::uint32_t> next = next_deadline(); next && earlier(*next, target))
			target = *next;
		if (std::optional<std::uint32_t> next = window::next_action_time(); next && earlier(*next, target))
			target = *next;
		if (!earlier(g_now, target))
			target = g_now + 1;
		g_reads = 0;
		system::give_turn();
		if (!g_paced)
		{
			g_now = target;
			return;
		}

		auto const moment = host_time_of(target);
		auto       now = std::chrono::steady_clock::now();

		if (now < moment)
		{
			if (wake == t_wake::at_an_event)
				system::rest_until(moment);
			else
				system::sleep_until(moment);
			now = std::chrono::steady_clock::now();
		}
		else if (unattended() && now - moment > k_pace_slack)
			g_pace_origin += now - moment;
		if (now >= moment)
		{
			g_now = target;
			return;
		}

		// Something woke the rest early. The clock stands where the host is.
		auto const passed = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_pace_origin).count();
		std::uint32_t const here = k_clock_start + static_cast<std::uint32_t>(passed);

		if (earlier(g_now, here))
			g_now = here;
	}

	std::string g_data_root;
	std::string g_user_root;

	fs::path without_trailing_slash(fs::path const& folder)
	{
		return folder.has_filename() ? folder : folder.parent_path();
	}

	std::set<std::string> g_reported;
}

std::string environment(char const* name)
{
	char const* value = std::getenv(name);

	return value != nullptr ? value : "";
}

void log(char const* format, ...)
{
	char         line[2048];
	std::va_list arguments;

	va_start(arguments, format);
	std::vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	std::fprintf(stderr, "[homm4] %s\n", line);
	session::log(line);
}

bool reported()
{
	return !g_reported.empty();
}

std::uint32_t ticks()
{
	window::present_standing();
	system::give_turn();
	if (g_task == &main_task() && ++g_reads >= k_reads_per_millisecond)
	{
		++g_now;
		g_reads = 0;
		// Polling is computing, not waiting: it is not slept for.
		g_pace_origin -= std::chrono::milliseconds(1);
	}
	return g_now;
}

std::uint32_t clock_unread()
{
	return g_now;
}

bool unattended()
{
	static bool const value = !environment("HOMM4_INPUT_REPLAY").empty();

	return value;
}

std::uint32_t clock_lag()
{
	if (unattended())
		return 0;

	auto const lag = std::chrono::steady_clock::now() - host_time_of(g_now);
	auto const count = std::chrono::duration_cast<std::chrono::milliseconds>(lag).count();

	return count > 0 ? static_cast<std::uint32_t>(count) : 0;
}

void advance_clock(std::uint32_t milliseconds)
{
	g_now += milliseconds;
	g_reads = 0;
}

std::int64_t start_date()
{
	static std::int64_t const date = [] {
		if (!unattended())
			return static_cast<std::int64_t>(std::time(nullptr)) - k_clock_start / 1000;
		// 2000-01-01 00:00:00 UTC.
		return window::replay_date().value_or(946684800LL);
	}();

	return date;
}

t_task_id start_task(std::function<void()> body)
{
	static t_task_id last = k_main_task;

	g_tasks.push_back(std::make_unique<t_task>(++last, std::move(body)));
	return last;
}

bool task_finished(t_task_id id)
{
	for (std::unique_ptr<t_task> const& task : g_tasks)
	{
		if (task->id == id)
			return std::holds_alternative<t_finished>(task->state);
	}
	return true;
}

t_task_id current_task()
{
	return g_task != nullptr ? g_task->id : k_main_task;
}

bool wait_until(std::function<bool()> const& ready, std::optional<std::uint32_t> milliseconds)
{
	std::optional<std::uint32_t> deadline;

	if (milliseconds)
		deadline = g_now + *milliseconds;

	t_task& self = *g_task;

	for (;;)
	{
		if (ready())
			return true;
		if (deadline && reached(g_now, *deadline))
			return false;
		if (&self == &main_task())
		{
			run_ready_tasks();
			if (ready())
				return true;
			if (deadline && reached(g_now, *deadline))
				return false;
			pass_time(deadline ? *deadline : g_now + 1, t_wake::at_the_time);
		}
		else
		{
			self.state = t_waiting { &ready, deadline };
			switch_to(self, main_task());
		}
	}
}

void sleep(std::uint32_t milliseconds)
{
	if (milliseconds == 0)
	{
		if (g_task == &main_task())
			run_ready_tasks();
		else
			wait_until([] { return false; }, 0);
		return;
	}
	wait_until([] { return false; }, milliseconds);
}

void yield_to_tasks()
{
	if (g_task == &main_task())
		run_ready_tasks();
}

void wait_for_event(std::uint32_t milliseconds)
{
	if (g_task != &main_task())
		return;

	std::uint32_t const deadline = g_now + milliseconds;

	do
	{
		run_ready_tasks();
		if (window::has_event())
			return;
		pass_time(deadline, t_wake::at_an_event);
	} while (!reached(g_now, deadline));
	run_ready_tasks();
}

std::string const& data_root()
{
	return g_data_root;
}

std::string const& user_root()
{
	return g_user_root;
}

namespace
{
	// The folder of the game that a person named, who may mean its Data folder.
	fs::path game_folder(fs::path const& named)
	{
		fs::path const folder = without_trailing_slash(named);

		return strcasecmp(folder.filename().c_str(), "Data") == 0 ? folder.parent_path() : folder;
	}

	// The installed game of this start. HOMM4_DATA may name any folder: the game says itself which file it lacks.
	std::optional<std::string> data_folder()
	{
		std::string const named = environment("HOMM4_DATA");

		if (named.empty())
		{
			std::optional<std::string> found = system::installed_game();

			if (!found)
				log("set HOMM4_DATA to the folder of an installed Heroes IV Complete");
			return found;
		}

		fs::path const folder = game_folder(named);

		if (!fs::is_directory(folder))
		{
			log("HOMM4_DATA: %s is not a folder", folder.c_str());
			return std::nullopt;
		}
		return folder.string();
	}

	// The recording to write of this start, or nothing. A person's input is recorded in a new session (session.h)
	// unless HOMM4_INPUT_RECORD names a file or says "off". A replay's is only recorded on demand.
	std::optional<std::string> recording_path()
	{
		std::string const choice = environment("HOMM4_INPUT_RECORD");

		if (choice == "off" || choice == "0" || (choice.empty() && unattended()))
			return std::nullopt;
		if (!choice.empty())
			return choice;
		return session::startup(g_user_root);
	}
}

bool startup()
{
	g_task = &main_task();

	g_paced = !unattended() || environment("HOMM4_REPLAY_PACE") == "1";

	std::optional<std::string> data = data_folder();

	if (!data)
		return false;
	g_data_root = std::move(*data);
	g_user_root = environment("HOMM4_USER_DATA");
	if (g_user_root.empty())
		g_user_root = system::player_folder();
	g_user_root = without_trailing_slash(g_user_root).string();

	std::error_code error;

	fs::create_directories(g_user_root, error);
	if (error)
	{
		log("cannot create the player's folder %s: %s", g_user_root.c_str(), error.message().c_str());
		return false;
	}

	// The installer of the original makes the folder of the saved games.
	if (!files::for_reading("games"))
		fs::create_directory(fs::path(g_user_root) / "games", error);

	std::optional<std::string> const record = recording_path();

	g_pace_origin = std::chrono::steady_clock::now();
	if (!window::startup(record.value_or(""), environment("HOMM4_SCREENSHOT")))
		return false;
	session::describe_host();
	return true;
}

void shutdown()
{
	// What sounded after the last call of the game for sound.
	audio::render();
	session::finish();
	window::shutdown();
	if (unattended() && reported())
	{
		std::fflush(nullptr);
		std::_Exit(k_reported_status);
	}
}
}

void platform::report(char const* kind, char const* format, ...)
{
	{
		// The sound device's thread can report beside the game.
		static std::mutex& guard = *new std::mutex;
		std::lock_guard<std::mutex> lock(guard);

		if (!host::g_reported.insert(kind).second)
			return;
	}

	char         line[2048];
	std::va_list arguments;

	va_start(arguments, format);
	std::vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	host::log("NOT SUPPORTED, %s: %s", kind, line);
}

uint32_t platform::milliseconds()
{
	return host::ticks();
}

void platform::sleep(uint32_t milliseconds)
{
	host::sleep(milliseconds);
}

// The clock adds to the date at which it started.
time_t platform::current_time()
{
	return static_cast<time_t>(host::start_date() + host::ticks() / 1000);
}

tm platform::local_time(time_t time)
{
	tm parts;

	if (host::unattended())
		gmtime_r(&time, &parts);
	else
		localtime_r(&time, &parts);
	return parts;
}
