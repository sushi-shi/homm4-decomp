#include "../hosted/writer.h"

#include "fixed_ints.h"

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>

namespace platform
{
struct t_writer::t_state
{
	std::function<void(std::string const&)> sink;
	std::mutex                              mutex;
	std::condition_variable                 wake;
	std::string                             text;
	bool                                    asked = false;
	bool                                    writing = false;
	bool                                    closing = false;
	std::thread                             thread;

	explicit t_state(std::function<void(std::string const&)> to)
		: sink(std::move(to)), thread([this] { run(); })
	{
	}

	void run()
	{
		std::unique_lock<std::mutex> lock(mutex);

		for (;;)
		{
			wake.wait(lock, [this] { return asked || closing; });
			asked = false;

			std::string piece = std::exchange(text, std::string());

			if (!piece.empty())
			{
				writing = true;
				lock.unlock();
				sink(piece);
				lock.lock();
				writing = false;
			}
			else if (closing)
				return;
		}
	}
};

t_writer::t_writer(std::function<void(std::string const&)> sink)
	: m_state(std::make_unique<t_state>(std::move(sink)))
{
}

t_writer::~t_writer()
{
	{
		std::lock_guard<std::mutex> lock(m_state->mutex);

		m_state->closing = true;
	}
	m_state->wake.notify_one();
	m_state->thread.join();
}

void t_writer::add(std::string const& text)
{
	std::lock_guard<std::mutex> lock(m_state->mutex);

	m_state->text += text;
}

void t_writer::flush()
{
	{
		std::lock_guard<std::mutex> lock(m_state->mutex);

		m_state->asked = true;
	}
	m_state->wake.notify_one();
}

void t_writer::finish()
{
	for (i32 i = 0; i < 1000; ++i)
	{
		if (m_state->mutex.try_lock())
		{
			bool const done = m_state->text.empty() && !m_state->writing;

			m_state->asked = true;
			m_state->mutex.unlock();
			m_state->wake.notify_one();
			if (done)
				return;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}
}
