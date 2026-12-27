// A file written beside the game: a busy disk can hold up a write for tenths of a second, and the game must not
// stand still for it. On Linux a thread of its own writes (linux/writer.cpp); a page's files are in memory, and the
// text is written at once (web/writer.cpp).
#ifndef PLATFORM_HOSTED_WRITER_H
#define PLATFORM_HOSTED_WRITER_H

#include <functional>
#include <memory>
#include <string>

namespace platform
{
	class t_writer
	{
	public:
		// Calls sink with what was added, in order, always from the same thread.
		explicit t_writer(std::function<void(std::string const&)> sink);
		// Writes the rest.
		~t_writer();
		t_writer(t_writer const&) = delete;
		t_writer& operator=(t_writer const&) = delete;

		// Any thread.
		void add(std::string const& text);
		// Has everything added so far written soon.
		void flush();
		// The same, and waits until it is, for a second at most: a program that crashes waits with the lock perhaps
		// held, so this tries for it.
		void finish();

	private:
		struct t_state;

		std::unique_ptr<t_state> m_state;
	};
}

#endif
