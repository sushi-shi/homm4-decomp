// An open file that several streams read, each from its own position.
#ifndef SHARED_FILE_H
#define SHARED_FILE_H

#include <streambuf>
#include <string>

#include "abstract_file.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "data_lock.h"
#include "owned_ptr.h"

enum t_derived_file_systems
{
	k_standard_c_file_system = 0,
	k_os_file_system = 1
};

class t_shared_file : public t_counted_object
{
public:
	t_shared_file();
	t_shared_file(std::string name, std::string mode, t_derived_file_systems file_system);
	virtual ~t_shared_file();

	t_abstract_file* get_abstract_file() const
	{
		return m_file.get();
	}
	t_data_lock& get_data_lock()
	{
		return m_data_lock;
	}
	std::string get_filename() const
	{
		return m_filename;
	}
	void lock()
	{
		m_data_lock.lock();
	}
	void unlock()
	{
		m_data_lock.unlock();
	}

protected:
	std::string                  m_filename;
	t_data_lock                  m_data_lock;
	t_owned_ptr<t_abstract_file> m_file;
	t_derived_file_systems       m_file_system;
}; // SIZE(t_shared_file, 0x24)

// A shared file that is opened later, not by its constructor.
//
// Evidence: the debug map has the class. The game has no type information of it: nothing makes one.
class t_resource_shared_file : public t_shared_file
{
public:
	t_resource_shared_file();
	t_resource_shared_file(std::string name, std::string mode, t_derived_file_systems file_system);

	bool open(char const* name, char const* mode, t_derived_file_systems file_system);
	bool close();
	bool is_open();
};

class t_shared_file_buffer : public std::streambuf
{
public:
	t_shared_file_buffer(t_shared_file* file);

protected:
	virtual std::streampos seekoff(std::streamoff offset, std::ios_base::seekdir direction,
	                               std::ios_base::openmode mode);
	virtual std::streampos seekpos(std::streampos position, std::ios_base::openmode mode);
	virtual int            underflow();

private:
	t_counted_ptr<t_shared_file> m_shared_file;
	unsigned int                 m_position;        // of the end of the buffer in the file
	unsigned int                 m_size;
	t_owned_ptr<char>            m_buffer;
	int                          m_unknown_48;      // Dead in retail (never used); the size of the class is 0x4c
}; // SIZE(t_shared_file_buffer, 0x4c)

#endif
