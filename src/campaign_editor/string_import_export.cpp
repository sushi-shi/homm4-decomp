#include "stdafx.h"

#include "string_import_export.h"

#include <iostream>

#include "escape_sequences.h"

VA(0x00637bd0, 0x8f)
void export_text(std::ostream& stream, std::string const& text)
{
	stream << add_escape_sequences(text) << "\r\n";
}

// The line may still have the carriage return of Windows at its end.
VA(0x00637c60, 0x1fc)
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
