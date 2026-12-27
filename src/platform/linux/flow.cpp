// Flows as threads that take turns.
#include "../hosted/system.h"

#include <condition_variable>
#include <mutex>
#include <optional>
#include <pthread.h>
#include <system_error>
#include <utility>

namespace platform::system
{
namespace
{
	// The game's threads had 1 MB of stack on Windows, and records grow with the size of a pointer.
	std::size_t const k_thread_stack = 8 << 20;

	std::mutex g_mutex;
}

struct t_flow::t_state
{
	std::condition_variable turn;
	std::function<void()>   body;
	t_state*                back = nullptr;
	// The program's first flow has none to wait for at its end.
	std::optional<pthread_t> thread;

	static t_state* running;

	static void* enter(void* argument)
	{
		t_state& self = *static_cast<t_state*>(argument);

		{
			std::unique_lock<std::mutex> lock(g_mutex);

			self.turn.wait(lock, [&] { return running == &self; });
		}
		self.body();

		std::lock_guard<std::mutex> lock(g_mutex);

		running = self.back;
		running->turn.notify_one();
		return nullptr;
	}
};

t_flow::t_state* t_flow::t_state::running = nullptr;

t_flow::t_flow()
	: m_state(std::make_unique<t_state>())
{
	t_state::running = m_state.get();
}

t_flow::t_flow(std::function<void()> body, t_flow& back)
	: m_state(std::make_unique<t_state>())
{
	m_state->body = std::move(body);
	m_state->back = back.m_state.get();

	pthread_attr_t attributes;
	pthread_t      thread;

	pthread_attr_init(&attributes);
	pthread_attr_setstacksize(&attributes, k_thread_stack);

	int const error = pthread_create(&thread, &attributes, t_state::enter, m_state.get());

	pthread_attr_destroy(&attributes);
	if (error != 0)
		throw std::system_error(error, std::generic_category(), "a thread of the game");
	m_state->thread = thread;
}

// The thread's own end is over before the next flow goes on, so that it happens at the same point of every run and
// the heap repeats with it.
t_flow::~t_flow()
{
	if (m_state->thread)
		pthread_join(*m_state->thread, nullptr);
}

void t_flow::switch_to(t_flow& next)
{
	std::unique_lock<std::mutex> lock(g_mutex);

	t_state::running = next.m_state.get();
	t_state::running->turn.notify_one();
	m_state->turn.wait(lock, [&] { return t_state::running == m_state.get(); });
}
}
