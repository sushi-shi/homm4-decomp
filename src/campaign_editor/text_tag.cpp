#include "precompiled.h"

#include <cstring>

#include "text_tag.h"

#include <iostream>
#include <sstream>

#include "string_import_export.h"

t_text_tag make_text_tag(char const* name)
{
	return compute_crc(compute_crc(), name, std::strlen(name));
}

t_text_tag make_text_tag(char const* name, t_text_tag parent)
{
	return compute_crc(parent, name, std::strlen(name));
}

t_text_tag make_text_tag(std::string const& name, t_text_tag parent)
{
	return compute_crc(parent, name.c_str(), name.length());
}

void write_text_tag(std::ostream& stream, t_text_tag tag)
{
	stream << '\t' << tag << "\r\n";
}

// The tag has a line of its own, with a tab in front of it. The line may still have the carriage
// return of Windows at its end.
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
