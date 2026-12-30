// What the campaign editor works on: a single map or a campaign of several maps.
#ifndef EDITOR_CAMPAIGN_H
#define EDITOR_CAMPAIGN_H

#include <exception>
#include <streambuf>
#include <string>

#include "campaign_position_choice.h"
#include "editor_adventure_map.h"
#include "owned_ptr.h"
#include "string_vector.h"
#include "uncopyable.h"

class t_editor_campaign;
class t_editor_multi_scenario_campaign;
class t_editor_single_scenario_campaign;

class t_editor_campaign_visitor
{
public:
	virtual void visit(t_editor_multi_scenario_campaign& campaign);
	virtual void visit(t_editor_multi_scenario_campaign const& campaign);
	virtual void visit(t_editor_single_scenario_campaign& campaign);
	virtual void visit(t_editor_single_scenario_campaign const& campaign);

protected:
	~t_editor_campaign_visitor()
	{
	}
};

// The numbers of no map and of the only map of a single scenario.
int const k_no_map = -1;
int const k_only_map = 0;

// A map keeps its number for as long as it is in the campaign; its position is its place in the
// order in which the maps are played.
class t_editor_campaign : private t_uncopyable
{
public:
	virtual ~t_editor_campaign();

	virtual void                          accept(t_editor_campaign_visitor& visitor) = 0;
	virtual void                          accept(t_editor_campaign_visitor& visitor) const = 0;
	virtual t_editor_adventure_map&       get_map(int map_id) = 0;
	virtual t_editor_adventure_map const& get_map(int map_id) const = 0;
	virtual int                           get_map_count() const = 0;
	virtual int                           get_map_id(int position) const = 0;
	virtual int                           get_map_position(int map_id) const = 0;
};

class t_editor_single_scenario_campaign : public t_editor_campaign
{
public:
	class t_load_failure : public std::exception
	{
	};

	t_editor_single_scenario_campaign(t_editor_adventure_map const& map);
	t_editor_single_scenario_campaign(int size, int num_levels);
	t_editor_single_scenario_campaign(std::streambuf& stream); // throw( t_load_failure )
	virtual ~t_editor_single_scenario_campaign();

	virtual void                          accept(t_editor_campaign_visitor& visitor);
	virtual void                          accept(t_editor_campaign_visitor& visitor) const;
	virtual t_editor_adventure_map&       get_map(int map_id);
	virtual t_editor_adventure_map const& get_map(int map_id) const;
	virtual int                           get_map_count() const;
	virtual int                           get_map_id(int position) const;
	virtual int                           get_map_position(int map_id) const;

	t_editor_adventure_map& get_map()
	{
		return *m_map;
	}
	t_editor_adventure_map const& get_map() const
	{
		return *m_map;
	}
	bool write(std::streambuf& stream) const;

private:
	t_owned_ptr<t_editor_adventure_map> m_map;
};

class t_editor_multi_scenario_campaign : public t_editor_campaign
{
public:
	class t_load_failure : public std::exception
	{
	};

	t_editor_multi_scenario_campaign(int size, int num_levels);
	t_editor_multi_scenario_campaign(std::streambuf& stream); // throw( t_load_failure )
	virtual ~t_editor_multi_scenario_campaign();

	virtual void                          accept(t_editor_campaign_visitor& visitor);
	virtual void                          accept(t_editor_campaign_visitor& visitor) const;
	virtual t_editor_adventure_map&       get_map(int map_id);
	virtual t_editor_adventure_map const& get_map(int map_id) const;
	virtual int                           get_map_count() const;
	virtual int                           get_map_id(int position) const;
	virtual int                           get_map_position(int map_id) const;

	int                               allocate_map_id(); // the number of a map that insert_map is to add
	void                              clear_carryin();
	void                              clear_carryout();
	t_string_vector const&            get_carryin_campaigns() const; // whose heroes and artifacts this campaign takes
	t_campaign_position_choice const& get_choice() const;
	std::string const&                get_description() const;
	std::string const&                get_name() const;
	bool                              has_carryin() const;
	bool                              has_carryout() const; // other campaigns can take its heroes and artifacts
	void                              insert_map(t_editor_adventure_map const& map, int position, int map_id);
	bool                              is_name_set() const;
	void                              move_map(int map_id, int new_position);
	void                              remove_map(int map_id);
	void                              set_carryin(t_string_vector const& campaigns);
	void                              set_carryout();
	void                              set_choice(t_campaign_position_choice const& choice);
	void                              set_description(std::string const& description);
	void                              set_name(std::string const& name, bool is_set);
	bool                              write(std::streambuf& stream) const;

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

#endif
