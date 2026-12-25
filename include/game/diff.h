// What differs between two states of a game, for saving a replay: the parts that stayed, by their
// length, and the parts that are new.
#ifndef DIFF_H
#define DIFF_H

#include <streambuf>

class t_memory_buffer;

void apply_diff(char const* old_buffer, t_memory_buffer& result, std::streambuf& stream);
void create_diff(t_memory_buffer& old_buffer, t_memory_buffer& new_buffer, std::streambuf& stream);

#endif
