// What a finished campaign keeps for other campaigns: a resource of data/carryover.dat with
// the name of the campaign.
#ifndef CROSS_CAMPAIGN_CARRYOVER_H
#define CROSS_CAMPAIGN_CARRYOVER_H

#include <streambuf>

#include "counted_ptr.h"
#include "memory_buffer.h"
#include "resource_traits.h"

// How the data is packed in carryover.dat, see compression.h.
extern long const k_carryover_compression;

class t_cross_campaign_carryover
{
public:
	t_cross_campaign_carryover(bool has_data = true);
	virtual ~t_cross_campaign_carryover();

	t_counted_ptr<t_memory_buffer_counted> get_data_buffer();
	bool                                   has_data() const
	{
		return m_has_data;
	}
	void load_carryover_file(std::string& name);
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;

private:
	t_counted_ptr<t_memory_buffer_counted> m_data_buffer; // a t_carryover_data
	bool                                   m_has_data;    // else it says only that the campaign was won
}; // SIZE(t_cross_campaign_carryover, 0xc)

template <>
class t_resource_traits<t_cross_campaign_carryover>
{
public:
	static char const prefix[];
	static char const extension[];
};

inline bool read(std::streambuf& stream, t_cross_campaign_carryover& carryover)
{
	return carryover.read(stream);
}

#endif
