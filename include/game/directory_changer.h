// Goes to a folder until the end of the block.
#ifndef DIRECTORY_CHANGER_H
#define DIRECTORY_CHANGER_H

#include <direct.h>
#include <stdlib.h>

#include "constructor_failure.h"

class t_directory_changer
{
public:
	t_directory_changer(char const* path)
	{
		_getcwd(m_old_path, sizeof(m_old_path));
		m_old_path[sizeof(m_old_path) - 1] = 0;
		if (_chdir(path) != 0)
			throw t_constructor_failure<t_directory_changer>();
	}
	~t_directory_changer();

private:
	char m_old_path[_MAX_PATH];
};

inline t_directory_changer::~t_directory_changer()
{
	_chdir(m_old_path);
}

#endif
