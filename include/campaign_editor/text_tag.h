// The numbers that stand in front of each text in the file for translators. The number is made of
// the names of everything that the text belongs to, so a file that belongs to another map or that
// has lost a line is noticed.
//
// Evidence: 0x006415f0 to 0x00641690 and their callers. The name of the file is ours: its object
// stands between terrain_tool_options_dialog and timed_event_list_dialog.
#ifndef TEXT_TAG_H
#define TEXT_TAG_H

#include <iosfwd>
#include <string>

#include "compute_crc.h"

typedef unsigned long t_text_tag;

t_text_tag make_text_tag(char const* name);
t_text_tag make_text_tag(char const* name, t_text_tag parent);
t_text_tag make_text_tag(std::string const& name, t_text_tag parent);
inline t_text_tag make_text_tag(int number, t_text_tag parent)
{
	return compute_crc(parent, &number, sizeof(number));
}
void write_text_tag(std::ostream& stream, t_text_tag tag);
void read_text_tag(std::istream& stream, t_text_tag tag); // throw( t_import_text_error ) if it is another

#endif
