// A cache of an object that can read itself from the resource with its name.
#ifndef POINTER_CACHE_H
#define POINTER_CACHE_H

#include <streambuf>
#include <string>

#include "abstract_resource_cache.h"
#include "owned_ptr.h"
#include "resource_traits.h"

template <class t_type>
class t_ptr_cache_data : public t_abstract_resource_cache_data<t_type>
{
public:
	t_ptr_cache_data(std::string const& name);
	t_ptr_cache_data(std::string const& name, t_resource_directory const& directory);

private:
	virtual char const* get_prefix() const;
	virtual t_type* do_read(std::streambuf& stream, t_progress_handler* handler);
};

template <class t_type>
t_ptr_cache_data<t_type>::t_ptr_cache_data(std::string const& name)
	: t_abstract_resource_cache_data<t_type>(name)
{
}

template <class t_type>
t_ptr_cache_data<t_type>::t_ptr_cache_data(std::string const& name, t_resource_directory const& directory)
	: t_abstract_resource_cache_data<t_type>(name)
{
	find_resource(&directory);
}

template <class t_type>
char const* t_ptr_cache_data<t_type>::get_prefix() const
{
	return t_resource_traits<t_type>::prefix;
}

template <class t_type>
t_type* t_ptr_cache_data<t_type>::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_owned_ptr<t_type> result(new t_type);

	if (!::read(stream, *result))
		result.reset();
	return result.release();
}

template <class t_type>
class t_pointer_cache : public t_abstract_cache<t_type>
{
public:
	t_pointer_cache();
	t_pointer_cache(std::string const& name);
	t_pointer_cache(std::string const& name, t_resource_directory const& directory);
};

template <class t_type>
t_pointer_cache<t_type>::t_pointer_cache()
	: t_abstract_cache<t_type>(0)
{
}

template <class t_type>
t_pointer_cache<t_type>::t_pointer_cache(std::string const& name)
	: t_abstract_cache<t_type>(new t_ptr_cache_data<t_type>(name))
{
}

template <class t_type>
t_pointer_cache<t_type>::t_pointer_cache(std::string const& name, t_resource_directory const& directory)
	: t_abstract_cache<t_type>(new t_ptr_cache_data<t_type>(name, directory))
{
}

#endif
