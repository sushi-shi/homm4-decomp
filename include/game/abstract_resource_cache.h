// Caches of data that come from the resource files.
//
// t_abstract_resource_cache_base finds a resource by its name and opens it.
// t_abstract_resource_cache_data adds the object that is made of it. t_conversion_cache_data
// reads one type and makes another of it, for example the images as they are on the disk and
// the layers of a scrollbar.
#ifndef ABSTRACT_RESOURCE_CACHE_H
#define ABSTRACT_RESOURCE_CACHE_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "abstract_resource_file.h"
#include "cache_base.h"
#include "counted_ptr.h"
#include "resource_traits.h"

#include <streambuf>
#include <string>

class t_progress_handler;
struct t_resource_directory;

// read(stream, data) of the type that a cache holds. The caches below have a read of their own, and the
// global ones are declared after this header, so a call from there finds them here: by the type of the data,
// where the cache is used.
template <class t_type>
inline bool read_resource(std::streambuf& stream, t_type& data)
{
	return read(stream, data);
}

class t_abstract_resource_cache_base : public t_cache_base
{
public:
	std::string get_name();

protected:
	t_abstract_resource_cache_base(std::string const& name);

	// Opens the resource and lets read take its data.
	bool                create(t_progress_handler* handler);
	virtual i32         get_size();
	virtual char const* get_prefix() const = 0;
	virtual bool        read(std::streambuf& stream, t_progress_handler* handler) = 0;

	bool                find_resource(t_resource_directory* directory);

	t_counted_ptr<t_abstract_resource_file> m_file; // NULL until the resource is looked for
	i32                                     m_offset;
	std::string                             m_name; // with prefix and extension once the resource was looked for
	i32                                     m_data_size;
	bool                                    m_is_valid; // false once the resource was missing or could not be read
};

template <class t_type>
class t_abstract_resource_cache_data : public t_abstract_cache_data<t_type>, public t_abstract_resource_cache_base
{
public:
	t_abstract_resource_cache_data(std::string const& name);
	virtual ~t_abstract_resource_cache_data();

	virtual i32 get_load_cost();

protected:
	virtual void    add_reference();
	virtual t_type* do_get(t_progress_handler* handler);
	virtual t_type* do_read(std::streambuf& stream, t_progress_handler* handler) = 0;
	virtual void    release_memory();
	virtual void    remove_reference();
	virtual bool    read(std::streambuf& stream, t_progress_handler* handler);

	t_type* m_data;
};

template <class t_type>
t_abstract_resource_cache_data<t_type>::t_abstract_resource_cache_data(std::string const& name)
	: t_abstract_resource_cache_base(name), m_data(NULL)
{
}

template <class t_type>
t_abstract_resource_cache_data<t_type>::~t_abstract_resource_cache_data()
{
	delete m_data;
}

template <class t_type>
i32 t_abstract_resource_cache_data<t_type>::get_load_cost()
{
	if (m_data != NULL)
		return 0;
	return get_size();
}

template <class t_type>
void t_abstract_resource_cache_data<t_type>::add_reference()
{
	t_abstract_resource_cache_base::add_reference();
}

template <class t_type>
t_type* t_abstract_resource_cache_data<t_type>::do_get(t_progress_handler* handler)
{
	if (m_data == NULL && !create(handler))
		return NULL;
	return m_data;
}

template <class t_type>
void t_abstract_resource_cache_data<t_type>::release_memory()
{
	delete m_data;
	m_data = NULL;
}

template <class t_type>
void t_abstract_resource_cache_data<t_type>::remove_reference()
{
	t_abstract_resource_cache_base::remove_reference();
}

template <class t_type>
bool t_abstract_resource_cache_data<t_type>::read(std::streambuf& stream, t_progress_handler* handler)
{
	m_data = do_read(stream, handler);
	return m_data != NULL;
}

template <class t_type>
class t_resource_cache : public t_abstract_cache<t_type>
{
public:
	t_resource_cache();

	std::string get_name() const;

protected:
	void set(t_abstract_resource_cache_data<t_type>* data);

	t_abstract_resource_cache_data<t_type>* m_resource_data;
};

template <class t_type>
t_resource_cache<t_type>::t_resource_cache()
{
	m_resource_data = NULL;
}

template <class t_type>
std::string t_resource_cache<t_type>::get_name() const
{
	return m_resource_data->get_name();
}

template <class t_type>
void t_resource_cache<t_type>::set(t_abstract_resource_cache_data<t_type>* data)
{
	t_abstract_cache<t_type>::set(data);
	m_resource_data = data;
}

template <class t_file_type, class t_type>
class t_conversion_cache_data : public t_abstract_resource_cache_data<t_type>
{
public:
	t_conversion_cache_data(std::string const& name);

private:
	virtual char const* get_prefix() const;
	virtual t_type*     do_read(std::streambuf& stream, t_progress_handler* handler);
};

template <class t_file_type, class t_type>
t_conversion_cache_data<t_file_type, t_type>::t_conversion_cache_data(std::string const& name)
	: t_abstract_resource_cache_data<t_type>(name)
{
}

template <class t_file_type, class t_type>
char const* t_conversion_cache_data<t_file_type, t_type>::get_prefix() const
{
	return t_resource_traits<t_file_type>::prefix;
}

template <class t_file_type, class t_type>
t_type* t_conversion_cache_data<t_file_type, t_type>::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_type*     result = NULL;
	t_file_type data;

	if (read_resource(stream, data))
		result = new t_type(data);
	return result;
}

template <class t_file_type, class t_type>
class t_conversion_cache : public t_resource_cache<t_type>
{
public:
	t_conversion_cache(std::string const& name);

protected:
	// The cache has nothing to give as long as it has no data.
	t_conversion_cache(t_conversion_cache_data<t_file_type, t_type>* data = NULL);
};

template <class t_file_type, class t_type>
t_conversion_cache<t_file_type, t_type>::t_conversion_cache(std::string const& name)
{
	this->set(new t_conversion_cache_data<t_file_type, t_type>(name));
}

template <class t_file_type, class t_type>
t_conversion_cache<t_file_type, t_type>::t_conversion_cache(t_conversion_cache_data<t_file_type, t_type>* data)
{
	this->set(data);
}

#endif
