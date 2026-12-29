#include "precompiled.h"

#include "string_import_export.h"

#include <iostream>

#include "escape_sequences.h"

// Ours, not proven: that this is a function.
static void write_line(std::ostream& stream, std::string const& line)
{
	stream << line.c_str();
	stream << "\r\n";
}

void export_text(std::ostream& stream, std::string const& text)
{
	write_line(stream, add_escape_sequences(text));
}

// The line may still have the carriage return of Windows at its end.
std::string import_text(std::istream& stream)
{
	std::string line;

	std::getline(stream, line);
	if (!stream)
		throw t_import_text_error(std::string());
	if (!line.empty())
	{
		std::string::iterator last = line.end() - 1;

		if (*last == '\r')
			line.erase(last);
	}
	line = remove_escape_sequences(line);
	if (!line.empty())
	{
		std::string::iterator last = line.end() - 1;

		if (*last == '\t')
			line.erase(last);
	}
	return line;
}
