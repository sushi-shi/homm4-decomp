// A campaign that is a resource of the game: the contents of a campaign file, as
// they stand in the archive.
#ifndef CAMPAIGN_FILE_H
#define CAMPAIGN_FILE_H

#include <streambuf>

#include "counted_ptr.h"
#include "memory_buffer.h"
#include "resource_traits.h"

class t_campaign_file
{
public:
	t_campaign_file();
	virtual ~t_campaign_file();

	t_counted_ptr<t_memory_buffer_counted> get_data_buffer();
	void                                   load_campaign_file(std::string& name);
	void                                   load_campaign_file(std::streambuf& stream); // without the version
	bool                                   read(std::streambuf& stream);
	void                                   save_campaign_file(std::streambuf& stream) const; // without the version
	bool                                   write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_memory_buffer_counted> m_data_buffer;
}; // SIZE(t_campaign_file, 0x8)

template <>
class t_resource_traits<t_campaign_file>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_campaign_file& file)
{
	return file.read(stream);
}

#endif
