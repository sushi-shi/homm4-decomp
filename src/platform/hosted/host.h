// The services behind include/platform that every system shares: the log, the game's clock, its tasks and the two
// roots of its files. Only the platform library includes this.
#ifndef PLATFORM_HOSTED_HOST_H
#define PLATFORM_HOSTED_HOST_H

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

#include "fixed_ints.h"

namespace platform::host
{
	// Reads HOMM4_DATA, HOMM4_USER_DATA, HOMM4_INPUT_REPLAY, HOMM4_INPUT_RECORD, HOMM4_REPLAY_PACE and
	// HOMM4_SCREENSHOT, finds the two roots and starts the window's library. False, with a line in the log, if the
	// game cannot start.
	bool startup();
	void shutdown();

	// The value of an environment variable, "" when it is not set.
	std::string environment(char const* name);

	// A line for the standard error stream, with [homm4] in front, and for the session's log.
	void log(char const* format, ...) __attribute__((format(printf, 1, 2)));

	// platform::report of notice.h.
	bool      reported();
	i32 const k_reported_status = 70;

	// --- The clock ---------------------------------------------------------------------------------------------
	//
	// Milliseconds as timeGetTime counts them. The clock is the game's own: it starts at a fixed value and moves
	// when the game waits.
	//
	//     a replay            by the length of each wait, at once: the run is as fast as the host allows and does
	//                         the same work at the same time of the clock every time
	//     a person plays      the same, and each wait also lasts that long on the host. Where the game computed for
	//                         longer than its clock shows, the clock steps on at the next look for an event, and
	//                         the recording notes the step, so that a replay of it has the same clock.
	//     HOMM4_REPLAY_PACE=1 a replay at the host's pace, to watch it
	std::uint32_t ticks();
	// The same without the bookkeeping of a read, for a log; any thread.
	std::uint32_t clock_unread();

	// No person is at the controls: a replay drives the game.
	bool unattended();

	// How far the host is ahead of the clock while a person plays, and the step that takes it up.
	std::uint32_t clock_lag();
	void          advance_clock(std::uint32_t milliseconds);

	// The time of day in seconds since 1970 at which the clock started: 2000-01-01 under a replay, or the date of
	// its recording; the host's time when a person plays. The game asks before the program's main runs (its random
	// numbers start from the time), so this and unattended() answer from the environment at the first question.
	std::int64_t start_date();

	// --- Tasks -------------------------------------------------------------------------------------------------
	//
	// The game's threads take turns with the main one instead of running beside it: one runs at a time, and the
	// others get a turn when it waits, in the order they were started.
	using t_task_id = std::uint32_t;

	t_task_id const k_main_task = 1;

	// The task first runs at the next wait of the main one. The number is never 0.
	t_task_id start_task(std::function<void()> body);
	bool      task_finished(t_task_id task);
	t_task_id current_task();

	// Waits until ready() is true or, with a time, until it is over. False when the time ran out. ready is only
	// asked while no other task runs.
	bool wait_until(std::function<bool()> const& ready, std::optional<std::uint32_t> milliseconds = std::nullopt);
	void sleep(std::uint32_t milliseconds);

	// The main task looks for an event and has none: the others get their turn.
	void yield_to_tasks();

	// The main task waits for an event of the window, at most this long. A wait of 0 lets one millisecond pass, so
	// that a game that keeps asking moves on.
	void wait_for_event(std::uint32_t milliseconds);

	// --- Files -------------------------------------------------------------------------------------------------
	//
	// The installed game (HOMM4_DATA), which is only read, and the player's folder (HOMM4_USER_DATA), where
	// everything goes that the game writes.
	std::string const& data_root();
	std::string const& user_root();
}

#endif
