// A file that holds resources: one of the .h4r archives, or a single resource outside of them.
#ifndef ABSTRACT_RESOURCE_FILE_H
#define ABSTRACT_RESOURCE_FILE_H

#include <streambuf>
#include <string>

#include "counted_object.h"
#include "shared_ptr.h"

class t_abstract_resource_file : public t_counted_object
{
public:
	virtual ~t_abstract_resource_file() = 0;

	virtual t_shared_ptr<std::streambuf> get_stream(int offset) = 0;
	virtual std::string                  get_filename() = 0;
}; // SIZE(t_abstract_resource_file, 0x8)

inline t_abstract_resource_file::~t_abstract_resource_file()
{
}

#endif
