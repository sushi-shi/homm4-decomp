// A resource that is a file of its own.
#ifndef EXTERNAL_RESOURCE_H
#define EXTERNAL_RESOURCE_H

#include "fixed_ints.h"
#include "abstract_resource_file.h"

class t_external_resource : public t_abstract_resource_file
{
public:
	t_external_resource(char const* directory, char const* name);
	virtual ~t_external_resource();

	virtual t_shared_ptr<std::streambuf> get_stream(i32 offset);
	virtual std::string                  get_filename();

protected:
	std::string m_filename;
};

#endif
