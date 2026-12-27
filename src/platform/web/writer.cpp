#include "../hosted/writer.h"

#include <utility>

namespace platform
{
// A page's files are in memory: the text is written at once.
struct t_writer::t_state
{
	std::function<void(std::string const&)> sink;
};

t_writer::t_writer(std::function<void(std::string const&)> sink)
	: m_state(new t_state { std::move(sink) })
{
}

t_writer::~t_writer() = default;

void t_writer::add(std::string const& text)
{
	m_state->sink(text);
}

void t_writer::flush()
{
}

void t_writer::finish()
{
}
}
