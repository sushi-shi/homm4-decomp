// An .h4r archive that is open for reading.
#ifndef RESOURCE_FILE_H
#define RESOURCE_FILE_H

#include "fixed_ints.h"
#include "abstract_resource_file.h"
#include "counted_ptr.h"

class t_shared_file;

class t_resource_file : public t_abstract_resource_file
{
public:
	t_resource_file(t_counted_ptr<t_shared_file> file);
	virtual ~t_resource_file();

	virtual t_shared_ptr<std::streambuf> get_stream(i32 offset);
	virtual std::string                  get_filename();

protected:
	t_counted_ptr<t_shared_file> m_file;
};

#endif
