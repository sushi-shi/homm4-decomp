#include "stdafx.h"

#include "temporary_file.h"

#include <stdexcept>

VA(0x0063aa80, 0x17a)
std::string make_temporary_file(std::string const& directory) // throw( std::runtime_error )
{
	char file_name[_MAX_PATH];

	if (GetTempFileName(directory.c_str(), "tmp", 0, file_name) == 0)
		throw std::runtime_error("");
	return file_name;
}
