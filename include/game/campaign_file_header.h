// What stands in front of the maps of a campaign file. A single map is a campaign
// file too, with one scenario.
#ifndef CAMPAIGN_FILE_HEADER_H
#define CAMPAIGN_FILE_HEADER_H

#include <memory>
#include <streambuf>
#include <string>
#include <vector>

#include "campaign_file_ref.h"
#include "campaign_position_choice.h"
#include "carryover_data.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "map_header.h"
#include "owned_ptr.h"
#include "shared_ptr.h"
#include "string_vector.h"
#include "uncopyable.h"

// Evidence for the first name: the type information follows the order in which classes are first
// named. In six of seven editions the base class comes before the class for a single scenario.
class t_campaign_file_header;
class t_multi_scenario_campaign_file_header;
class t_progress_handler;
class t_single_scenario_campaign_file_header;

class t_campaign_file_header_visitor
{
public:
	virtual void visit(t_multi_scenario_campaign_file_header& header);
	virtual void visit(t_multi_scenario_campaign_file_header const& header);
	virtual void visit(t_single_scenario_campaign_file_header& header);
	virtual void visit(t_single_scenario_campaign_file_header const& header);
};

// Evidence: the functions stand in the table of virtual functions in the order of the alphabet. The
// four about other campaigns and the choice of a position are not in the debug build.
class t_campaign_file_header : public t_counted_object, private t_uncopyable
{
public:
	virtual void                            accept(t_campaign_file_header_visitor& visitor) = 0;
	virtual void                            accept(t_campaign_file_header_visitor& visitor) const = 0;
	virtual bool                            can_choose_position() const = 0;
	virtual t_counted_ptr<t_carryover_data> create_carryover_data() const = 0;
	virtual int                             get_map_count() const = 0;
	virtual std::streampos                  get_map_data_end(int map_num) const = 0;
	virtual std::streampos                  get_map_data_start(int map_num) const = 0;
	virtual t_map_header const&             get_map_header(int map_num) const = 0;
	virtual std::string const&              get_name() const = 0;
	virtual bool                            has_been_completed() const = 0;
	virtual bool                            has_required_campaigns(t_string_vector& missing) const = 0;
	virtual bool                            is_multi_scenario() const = 0;
}; // SIZE(t_campaign_file_header, 0x8)

class t_single_scenario_campaign_file_header : public t_campaign_file_header
{
public:
	t_single_scenario_campaign_file_header();
	virtual ~t_single_scenario_campaign_file_header();

	virtual void                            accept(t_campaign_file_header_visitor& visitor);
	virtual void                            accept(t_campaign_file_header_visitor& visitor) const;
	virtual bool                            can_choose_position() const;
	virtual t_counted_ptr<t_carryover_data> create_carryover_data() const;
	virtual int                             get_map_count() const;
	virtual std::streampos                  get_map_data_end(int map_num) const;
	virtual std::streampos                  get_map_data_start(int map_num) const;
	virtual t_map_header const&             get_map_header(int map_num) const;
	virtual std::string const&              get_name() const;
	virtual bool                            has_been_completed() const;
	virtual bool                            has_required_campaigns(t_string_vector& missing) const;
	virtual bool                            is_multi_scenario() const;

	bool read(std::streambuf& stream, t_progress_handler* handler);
	void set_map_header(t_map_header const& header);

private:
	t_owned_ptr<t_map_header> m_map_header;
	std::streampos            m_map_data_start;
	std::streampos            m_map_data_end;
}; // SIZE(t_single_scenario_campaign_file_header, 0x40)

class t_multi_scenario_campaign_file_header : public t_campaign_file_header
{
public:
	t_multi_scenario_campaign_file_header();
	virtual ~t_multi_scenario_campaign_file_header();

	virtual void                            accept(t_campaign_file_header_visitor& visitor);
	virtual void                            accept(t_campaign_file_header_visitor& visitor) const;
	virtual bool                            can_choose_position() const;
	virtual t_counted_ptr<t_carryover_data> create_carryover_data() const;
	virtual int                             get_map_count() const;
	virtual std::streampos                  get_map_data_end(int map_num) const;
	virtual std::streampos                  get_map_data_start(int map_num) const;
	virtual t_map_header const&             get_map_header(int map_num) const;
	virtual std::string const&              get_name() const;
	virtual bool                            has_been_completed() const;
	virtual bool                            has_required_campaigns(t_string_vector& missing) const;
	virtual bool                            is_multi_scenario() const;

	std::string const&                get_description() const;
	t_campaign_position_choice const& get_position_choice() const
	{
		return m_position_choice;
	}
	bool               read(std::streambuf& stream, t_progress_handler* handler);
	void               save_carryover_data(t_counted_ptr<t_carryover_data> data) const;

private:
	struct t_map_info
	{
		t_map_info()
			: start(0), end(0)
		{
		}

		std::streampos             start;
		std::streampos             end;
		t_shared_ptr<t_map_header> header;
	};

	t_string_vector            m_carry_in_campaigns; // from version 2: the campaigns whose heroes and artifacts it takes
	std::string                m_name;
	std::string                m_description;        // from version 1
	bool                       m_has_carry_in;       // from version 2
	bool                       m_can_carry_out;      // from version 2: other campaigns can take its heroes and artifacts
	std::vector<t_map_info>    m_map_info;
	t_campaign_position_choice m_position_choice;    // from version 3
}; // SIZE(t_multi_scenario_campaign_file_header, 0x154)

// Unset if there is no such file, or if it is not of the kind that is asked for.
t_counted_ptr<t_campaign_file_header> create_campaign_file_header(t_campaign_file_ref const& ref,
                                                                  t_progress_handler*        handler);
t_counted_ptr<t_single_scenario_campaign_file_header>
create_single_scenario_campaign_file_header(t_campaign_file_ref const& ref, t_progress_handler* handler);
t_counted_ptr<t_multi_scenario_campaign_file_header>
create_multi_scenario_campaign_file_header(t_campaign_file_ref const& ref, t_progress_handler* handler);
std::auto_ptr<std::streambuf> open_campaign_file(t_campaign_file_ref const& ref);

// Asks what the campaign gets from the campaigns before it. Returns false if it cannot be played.
bool check_carryin_data(t_campaign_file_header& header);

#endif
