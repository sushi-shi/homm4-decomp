// Evidence: 0x006415f0 to 0x00641690. The names of the functions are ours.
#include "va.h"

#include "text_tag.h"

#include <iostream>
#include <sstream>

#include "string_import_export.h"

// In the file with the texts of a campaign a mark stands in front of the texts of each place:
//
//   (tab)1234567890      the mark, a checksum as a number
//   First line\nSecond   a text, on one line of the file (escape_sequences.h)
//
// The checksum of a place goes on from that of the place around it:
//
//   single --+--> begin
//            +--> map_name
//            +--> timed_event --> name of the event
//            +--> class of an object, then its row, column and level
//            +--> end
//
// The import compares every mark, so the campaign must still have the same places with texts, in
// the same order.
VA(0x006415f0, 0x22)
t_text_tag make_text_tag(char const* name)
{
	return compute_crc(compute_crc(), name, strlen(name));
}

VA(0x00641620, 0x1d)
t_text_tag make_text_tag(char const* name, t_text_tag parent)
{
	return compute_crc(parent, name, strlen(name));
}

VA(0x00641640, 0x1c)
t_text_tag make_text_tag(std::string const& name, t_text_tag parent)
{
	return compute_crc(parent, name.c_str(), name.length());
}

VA(0x00641660, 0x22)
void write_text_tag(std::ostream& stream, t_text_tag tag)
{
	stream << '\t' << tag << "\r\n";
}

// The tag has a line of its own, with a tab in front of it. The line may still have the carriage
// return of Windows at its end.
VA(0x00641690, 0x2c3)
void read_text_tag(std::istream& stream, t_text_tag tag)
{
	std::string line;

	std::getline(stream, line);
	if (!stream || line.empty() || *line.begin() != '\t')
		throw t_import_text_error(std::string());
	line.erase(line.begin());
	if (!line.empty())
	{
		std::string::iterator last = line.end() - 1;

		if (*last == '\r')
			line.erase(last);
	}

	std::istringstream line_stream(line);
	t_text_tag         line_tag;

	line_stream >> line_tag;
	if (!line_stream || line_tag != tag)
		throw t_import_text_error(std::string());
}
