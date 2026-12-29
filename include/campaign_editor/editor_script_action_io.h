// Reads and writes the scripts of a map. In front of each stands a version of its own.
#ifndef EDITOR_SCRIPT_ACTION_IO_H
#define EDITOR_SCRIPT_ACTION_IO_H

#include <memory>
#include <streambuf>

class t_editor_script_action;
class t_editor_script_boolean_expression;

// Without an object if the stream ends or holds no script.
std::unique_ptr<t_editor_script_action> read_script_action(std::streambuf& stream);
bool                                  write_script_action(std::streambuf& stream, t_editor_script_action const& action);

std::unique_ptr<t_editor_script_boolean_expression> read_script_boolean_expression(std::streambuf& stream);
bool write_script_boolean_expression(std::streambuf& stream, t_editor_script_boolean_expression const& expression);

#endif
