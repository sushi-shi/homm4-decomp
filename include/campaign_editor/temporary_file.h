// Writes a file under another name first, so that the old one is lost only when the new one is
// complete.
//
// Evidence: all names are ours. The object stands at 0x0063aa80, between table and terrain, where
// the alphabet puts it. main_frame and obstacle_brush_customize_page have the class.
#ifndef TEMPORARY_FILE_H
#define TEMPORARY_FILE_H

#include <string>

// Makes an empty file with a name that no other has in the folder.
std::string make_temporary_file(std::string const& directory); // throw( std::runtime_error )

// Deletes the file at the end of the block, unless it has been moved to its place.
class t_temporary_file
{
public:
	t_temporary_file(std::string const& name)
		: m_name(name), m_is_moved(false)
	{
	}
	~t_temporary_file()
	{
		if (!m_is_moved)
			DeleteFile(m_name.c_str());
	}

	void set_moved()
	{
		m_is_moved = true;
	}

private:
	std::string m_name;
	bool        m_is_moved;
}; // SIZE(t_temporary_file, 0x14)

#endif
