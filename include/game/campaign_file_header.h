// What stands in front of the maps of a campaign file.
//
// Evidence: partial, from the constructor (0x005a9520) and the function table (0x0097e5f4) of the campaign with several
// scenarios. The debug map has the names.
#ifndef CAMPAIGN_FILE_HEADER_H
#define CAMPAIGN_FILE_HEADER_H

#include <ios>
#include <streambuf>
#include <string>
#include <vector>

#include "campaign_position_choice.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "string_vector.h"

class t_campaign_file_header_visitor;
class t_campaign_file_ref;
class t_carryover_data;
class t_map_header;
class t_progress_handler;

class t_campaign_file_header : public t_counted_object
{
public:
	virtual void                            accept(t_campaign_file_header_visitor& visitor) = 0;
	virtual void                            accept(t_campaign_file_header_visitor& visitor) const = 0;
	virtual bool                            can_choose_position() const = 0;
	virtual t_counted_ptr<t_carryover_data> create_carryover_data() const = 0;
	virtual int                             get_map_count() const = 0;
	virtual std::streampos                  get_map_data_end(int map) const = 0;
	virtual std::streampos                  get_map_data_start(int map) const = 0;
	virtual t_map_header const&             get_map_header(int map) const = 0;
	virtual std::string const&              get_name() const = 0;
	virtual bool                            has_been_completed() const = 0;
	virtual bool has_required_campaigns(t_string_vector& missing_campaigns) const = 0;
	virtual bool is_multi_scenario() const = 0;
};

class t_multi_scenario_campaign_file_header : public t_campaign_file_header
{
public:
	struct t_map_info;

	t_multi_scenario_campaign_file_header();
	virtual ~t_multi_scenario_campaign_file_header();

	virtual void                            accept(t_campaign_file_header_visitor& visitor);
	virtual void                            accept(t_campaign_file_header_visitor& visitor) const;
	virtual bool                            can_choose_position() const;
	virtual t_counted_ptr<t_carryover_data> create_carryover_data() const;
	std::string const&                      get_description() const;
	virtual int                             get_map_count() const;
	virtual std::streampos                  get_map_data_end(int map) const;
	virtual std::streampos                  get_map_data_start(int map) const;
	virtual t_map_header const&             get_map_header(int map) const;
	virtual std::string const&              get_name() const;
	t_campaign_position_choice const&       get_position_choice() const
	{
		return m_position_choice;
	}
	virtual bool has_been_completed() const;
	virtual bool has_required_campaigns(t_string_vector& missing_campaigns) const;
	virtual bool is_multi_scenario() const;
	bool         read(std::streambuf& stream, t_progress_handler* handler);

private:
	std::string             m_unknown_8;
	std::string             m_unknown_18;
	std::string             m_description;
	bool                    m_unknown_38;
	bool                    m_unknown_39;
	std::vector<t_map_info> m_maps;

	t_campaign_position_choice m_position_choice;
};

// Asks what the campaign gets from the campaigns before it. Returns false if it cannot be played.
bool check_carryin_data(t_campaign_file_header& header);

// The pointer is 0 if there is no such campaign.
t_counted_ptr<t_multi_scenario_campaign_file_header>
create_multi_scenario_campaign_file_header(t_campaign_file_ref const& file, t_progress_handler* handler);

#endif
