#include "precompiled.h"

#include "diff.h"

#include "memory_buffer.h"
#include "owned_ptr.h"
#include "streambuf_operators.h"

#include <string.h>

int const k_match_size = 16;    // as many equal bytes end a difference
int const k_search_window = 64;

// How a part begins.
unsigned char const k_diff_same = 0;
unsigned char const k_diff_changed = 1;
unsigned char const k_diff_end = 2;

struct t_diff_state
{
	t_diff_state()
		: old_position(0), new_position(0)
	{
	}

	char* old_buffer;
	int   old_size;
	char* new_buffer;
	int   new_size;
	int   old_position;
	int   new_position;
};

// Finds the next place where both are equal again, and how far it is in each.
VA(0x00704cd0, 0xff)
bool find_match(t_diff_state const& start, int& old_count, int& new_count)
{
	old_count = 1;
	new_count = 1;

	t_diff_state state = start;

	state.old_position++;
	state.new_position++;
	while (true)
	{
		for (int i = 0; i < k_search_window; i++)
		{
			for (int j = 0; j < k_search_window; j++)
			{
				if (state.old_position + j + k_match_size >= state.old_size)
					return false;
				if (state.new_position + i + k_match_size >= state.new_size)
					return false;
				if (memcmp(state.new_buffer + state.new_position + i, state.old_buffer + state.old_position + j,
				           k_match_size) == 0)
				{
					new_count += i;
					old_count += j;
					return true;
				}
			}
		}
		state.old_position += k_search_window;
		state.new_position += k_search_window;
		old_count += k_search_window;
		new_count += k_search_window;
	}
}

// Retail bug: it reads the byte behind the end before it looks at the size.
//
// Evidence: create_diff has this loop, and has it only from a function: with the loop written there
// the compiler makes other code of it.
int count_equal(t_diff_state const& state)
{
	int count = 0;

	while (state.old_buffer[state.old_position + count] == state.new_buffer[state.new_position + count]
	       && state.old_position + count < state.old_size && state.new_position + count < state.new_size)
		count++;
	return count;
}

VA(0x00704dd0, 0x2c4)
void create_diff(t_memory_buffer& old_buffer, t_memory_buffer& new_buffer, std::streambuf& stream)
{
	t_diff_state state;

	state.old_buffer = old_buffer.get_buffer();
	state.new_buffer = new_buffer.get_buffer();
	state.old_size = old_buffer.size();
	state.new_size = new_buffer.size();
	while (true)
	{
		int count = count_equal(state);

		if (count == 0)
		{
			int old_count = 0;
			int new_count = 0;

			stream << k_diff_changed;
			if (find_match(state, old_count, new_count))
			{
				stream << new_count;
				stream << old_count;
				if (new_count != 0)
					write(stream, state.new_buffer + state.new_position, new_count);
				state.new_position += new_count;
				state.old_position += old_count;
			}
			else
			{
				int size = state.new_size - state.new_position;

				stream << size;
				stream << 0;
				if (size != 0)
					write(stream, state.new_buffer + state.new_position, size);
				stream << k_diff_end;
				return;
			}
		}
		else
		{
			stream << k_diff_same;
			stream << count;
			state.old_position += count;
			state.new_position += count;
		}
	}
}

// Makes the new data out of the old data and the difference, which is a row of parts:
//
//     +---+-------+
//     | 0 | count |                            as many bytes of the old data stay
//     +---+-------+-----------+-------------
//     | 1 | new_count | old_count | bytes      these new_count bytes replace old_count old ones
//     +---+-----------+-----------+---------
//     | 2 |                                    the end
//     +---+
//
// The kind of a part is one byte and each count four.
//
// Evidence: for (;;) and not while (true): the game repeats the first read at the end of the loop,
// which the compiler does only for this form. The Mac version reads the type at the top, too.
VA(0x007050a0, 0x1e0)
void apply_diff(char const* old_buffer, t_memory_buffer& result, std::streambuf& stream)
{
	int                 buffer_size = 0;
	t_owned_array<char> buffer;
	int                 position = 0;

	for (;;)
	{
		unsigned char type = 0;

		stream >> type;
		if (type == k_diff_same)
		{
			int count = 0;

			stream >> count;
			write(result, old_buffer + position, count);
			position += count;
		}
		else if (type == k_diff_changed)
		{
			int new_count = 0;
			int old_count = 0;

			stream >> new_count;
			stream >> old_count;
			if (new_count != 0)
			{
				if (new_count > buffer_size)
				{
					buffer_size = new_count;
					buffer.reset(new char[new_count]);
				}
				read(stream, buffer.get(), new_count);
				write(result, buffer.get(), new_count);
			}
			position += old_count;
		}
		else
			return;
	}
}
