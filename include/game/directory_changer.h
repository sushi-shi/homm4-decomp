// Goes to a folder until the end of the block.
#ifndef DIRECTORY_CHANGER_H
#define DIRECTORY_CHANGER_H

#include <string>

#include "constructor_failure.h"
#include "platform/file.h"

class t_directory_changer
{
public:
	t_directory_changer(char const* path)
	{
		m_old_path = platform::current_folder();
		if (!platform::change_folder(path))
			throw t_constructor_failure<t_directory_changer>();
	}
	~t_directory_changer();

private:
	std::string m_old_path;
};

inline t_directory_changer::~t_directory_changer()
{
	platform::change_folder(m_old_path.c_str());
}

#endif
