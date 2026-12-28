// A text in one line: the characters that a line cannot hold stand in it as a backslash and a
// letter, as in C.
//
// Evidence: 0x005bf7a0 and 0x005bfa50, which only export_text and import_text call. The names are
// ours; the object stands between eraser_tool_options_dialog and expansion_version_visitor.
#ifndef ESCAPE_SEQUENCES_H
#define ESCAPE_SEQUENCES_H

#include <string>

std::string add_escape_sequences(std::string const& text);
std::string remove_escape_sequences(std::string const& text);

#endif
