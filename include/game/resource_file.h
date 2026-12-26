// An .h4r archive that is open for reading.
#ifndef RESOURCE_FILE_H
#define RESOURCE_FILE_H

#include "abstract_resource_file.h"
#include "counted_ptr.h"

// Evidence: this header only names it. In the resource_dir of the debug build the functions of
// t_counted_ptr<t_shared_file> stand in front of those of the pointer that t_shared_file holds, and
// those of resource_file_dir.h in front of those of shared_file.h.
class t_shared_file;

class t_resource_file : public t_abstract_resource_file
{
public:
	t_resource_file(t_counted_ptr<t_shared_file> file);
	virtual ~t_resource_file();

	virtual t_shared_ptr<std::streambuf> get_stream(int offset);
	virtual std::string                  get_filename();

protected:
	t_counted_ptr<t_shared_file> m_file;
}; // SIZE(t_resource_file, 0xc)

#endif
