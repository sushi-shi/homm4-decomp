// Flows as fibers. Asyncify sets the call stack of one aside while another runs.
#include "../hosted/system.h"

#include <emscripten/fiber.h>

#include <cstdint>
#include <utility>
#include <vector>

namespace platform::system
{
namespace
{
	// A flow's C stack, and the room Asyncify needs for its call stack. The first flow's C stack is the program's
	// own (STACK_SIZE); its call stack can be deep, the others' are short.
	std::size_t const k_stack = 512 * 1024;
	std::size_t const k_unwound = 128 * 1024;
	std::size_t const k_first_unwound = 1024 * 1024;
}

struct t_flow::t_state
{
	emscripten_fiber_t    fiber;
	std::vector<char>     stack;
	std::vector<char>     unwound;
	std::function<void()> body;
	t_state*              back = nullptr;

	// A fiber's entry must not return: the flow that goes on at its end destroys it.
	static void enter(void* argument)
	{
		t_state& self = *static_cast<t_state*>(argument);

		self.body();
		emscripten_fiber_swap(&self.fiber, &self.back->fiber);
		__builtin_unreachable();
	}
};

t_flow::t_flow()
	: m_state(std::make_unique<t_state>())
{
	m_state->unwound.resize(k_first_unwound);
	emscripten_fiber_init_from_current_context(&m_state->fiber, m_state->unwound.data(), m_state->unwound.size());
}

t_flow::t_flow(std::function<void()> body, t_flow& back)
	: m_state(std::make_unique<t_state>())
{
	m_state->body = std::move(body);
	m_state->back = back.m_state.get();
	m_state->stack.resize(k_stack);
	m_state->unwound.resize(k_unwound);

	// A C stack starts at its top, and the compiler takes the top for a multiple of 16: it then adds a small number
	// to an address on the stack by setting bits. The memory of a vector lies at a multiple of 8 only.
	char* const       top = m_state->stack.data() + m_state->stack.size();
	std::size_t const size = top - m_state->stack.data() - (reinterpret_cast<std::uintptr_t>(top) & 15);

	emscripten_fiber_init(&m_state->fiber, t_state::enter, m_state.get(), m_state->stack.data(), size,
                       m_state->unwound.data(), m_state->unwound.size());
}

t_flow::~t_flow() = default;

void t_flow::switch_to(t_flow& next)
{
	emscripten_fiber_swap(&m_state->fiber, &next.m_state->fiber);
}
}
