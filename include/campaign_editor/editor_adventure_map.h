// The map that the editor works on: the ground, the objects, and what the pages of the map's
// properties set. A copy shares everything with the map it was made from until one of them is
// changed, so the editor can keep a whole map for each step that can be undone.
//
// Evidence: the class, its table and its two exceptions are in the type information, and so are
// t_editor_player_info and the class in the source that implements it. The names of the virtual
// functions are the game's (abstract_adventure_map.h). The other names are ours; the functions
// stand in the executable in the order of the alphabet, and the names here keep to that.
#ifndef EDITOR_ADVENTURE_MAP_H
#define EDITOR_ADVENTURE_MAP_H

#include <bitset>
#include <exception>
#include <iosfwd>
#include <memory>
#include <streambuf>
#include <string>
#include <vector>

#include "abstract_adventure_map.h"
#include "ai_importance.h"
#include "artifact_ai_importance_map.h"
#include "artifact_set.h"
#include "bool_array.h"
#include "copy_on_write_ptr.h"
#include "difficulty.h"
#include "edit_script_context_info.h"
#include "editor_global_event.h"
#include "editor_scenario_cut_scene_info.h"
#include "obelisk_color.h"
#include "player_color.h"
#include "skill_set.h"
#include "spell.h"
#include "text_tag.h"
#include "town_type.h"
#include "vector_set.h"

class t_editor_adv_object;
class t_editor_obelisk_data;
class t_editor_team_list;
class t_spell_ai_importance_map;

int const k_no_object = -1; // the id of no object, also behind the last one of a map

// A tile also counts the objects that stand on it with a cell that has to be flat.
class t_editor_adventure_tile : public t_abstract_adventure_tile
{
public:
	t_editor_adventure_tile()
		: m_covering_object_count(0)
	{
	}

	void add_covering_object()
	{
		++m_covering_object_count;
	}
	bool is_blocked() const; // by an object or by its ground
	void remove_covering_object()
	{
		--m_covering_object_count;
	}

private:
	int m_covering_object_count;
}; // SIZE(t_editor_adventure_tile, 0x10)

// A player of the map. The players are there because objects belong to them.
class t_editor_player_info
{
public:
	typedef std::bitset<k_town_type_count> t_alignment_set;

	virtual bool            can_be_human() const = 0;
	virtual void            clear_custom_alignments() = 0;
	virtual void            clear_max_level() = 0;
	virtual t_ai_importance get_ai_importance() const = 0;
	virtual void            get_alignments(t_alignment_set& result) const = 0; // that the player can choose from
	virtual bool            get_alignments_customized() const = 0;
	virtual t_player_color  get_color() const = 0;
	// Those of the towns, or of the other objects if there are none.
	virtual void            get_legal_alignments(t_alignment_set& result) const = 0;
	virtual unsigned short  get_max_level() const = 0; // of the heroes
	virtual bool            has_max_level() const = 0;
	virtual bool            has_objects() const = 0;
	virtual void            set_ai_importance(t_ai_importance importance) = 0;
	virtual void            set_alignments(t_alignment_set const& alignments) = 0;
	virtual void            set_can_be_human(bool can_be_human) = 0;
	virtual void            set_max_level(unsigned short level) = 0;
	virtual ~t_editor_player_info()
	{
	}
}; // SIZE(t_editor_player_info, 0x4)

class t_editor_adventure_map : public t_abstract_adventure_map
{
public:
	class t_load_failure : public std::exception
	{
	};

	// The map needs an addition to the game that is not there.
	class t_unsupported_campaign_version : public std::exception
	{
	public:
		t_unsupported_campaign_version(int version)
			: m_version(version)
		{
		}

		int get_version() const
		{
			return m_version;
		}

	private:
		int m_version;
	}; // SIZE(t_unsupported_campaign_version, 0x10)

	typedef std::vector<t_editor_global_continuous_event>  t_continuous_event_list;
	typedef std::vector<t_editor_global_placed_event>      t_placed_event_list;
	typedef std::vector<t_editor_global_timed_event>       t_timed_event_list;
	typedef std::vector<t_editor_global_triggerable_event> t_triggerable_event_list;
	typedef std::bitset<k_spell_count>                     t_spell_set;
	typedef t_vector_set<int>                              t_object_id_set;

	class t_impl; // only the source knows it

	t_editor_adventure_map(t_editor_adventure_map const& other);
	t_editor_adventure_map(int size, int num_levels);
	t_editor_adventure_map(std::streambuf& stream); // throw( t_load_failure, t_unsupported_campaign_version )
	// The files of the first versions have no name for the map.
	t_editor_adventure_map(std::streambuf& stream, int version, std::string const& name); // throw( t_load_failure )
	virtual ~t_editor_adventure_map();

	void add_player(t_player_color color);
	void clear_allowed_artifacts(); // back to what every map allows
	void clear_allowed_heroes();
	void clear_allowed_skills();
	void clear_allowed_spells();
	void clear_custom_loss_condition();
	void clear_custom_victory_condition();
	void enable_standard_victory_condition(bool enabled);
	void erase_obstacle_area();
	void erase_previous_obstacle_area();
	void export_text(std::ostream& stream, t_text_tag tag) const;
	void float_object(int object_id); // takes it off the tiles until it is moved or sinks again

	t_artifact_set const&               get_allowed_artifacts() const;
	bool                                get_allowed_artifacts_customized() const;
	t_bool_array const&                 get_allowed_heroes() const; // by the number of the portrait
	bool                                get_allowed_heroes_customized() const;
	t_skill_set const&                  get_allowed_skills() const;
	bool                                get_allowed_skills_customized() const;
	t_spell_set const&                  get_allowed_spells() const;
	bool                                get_allowed_spells_customized() const;
	t_artifact_ai_importance_map const& get_artifact_ai_importance_map() const;
	t_editor_name_set const&            get_boolean_variable_names() const;
	std::string const&                  get_carryover_description() const;
	t_artifact_set const&               get_carryover_in_artifacts() const;
	t_artifact_set const&               get_carryover_out_artifacts() const;
	t_editor_adventure_tile const&      get_const_tile(t_level_map_point_2d const& point) const;
	t_abstract_adventure_tile_vertex const&         get_const_tile_vertex(t_level_map_point_2d const& point) const;
	t_continuous_event_list const&                  get_continuous_events() const;
	bool                                            get_custom_loss_condition_enabled() const;
	bool                                            get_custom_victory_condition_enabled() const;
	t_editor_name_set const&                        get_deletion_marker_names() const;
	t_editor_adv_object&                            get_editor_object(int object_id);
	t_editor_adv_object const&                      get_editor_object(int object_id) const;
	t_editor_scenario_cut_scene_info const*         get_epilogue() const; // null for none
	virtual int                                     get_first_object_id() const;
	t_editor_name_set const&                        get_hero_names() const;
	bool                                            get_is_multiplayer() const;
	virtual int                                     get_last_object_id() const;
	std::string                                     get_loss_condition() const;
	virtual int                                     get_next_object_id(int object_id) const;
	t_editor_name_set const&                        get_numeric_variable_names() const;
	t_editor_obelisk_data&                          get_obelisk_data(t_obelisk_color color);
	t_editor_obelisk_data const&                    get_obelisk_data(t_obelisk_color color) const;
	t_spell_ai_importance_map const&                get_parchment_ai_importance_map() const;
	t_placed_event_list const&                      get_placed_events() const;
	t_editor_name_set const&                        get_placed_event_names() const;
	int                                             get_player_count() const;
	t_editor_player_info&                           get_player_info(t_player_color color);
	t_editor_player_info const&                     get_player_info(t_player_color color) const;
	t_editor_scenario_cut_scene_info const*         get_prologue() const; // null for none
	virtual t_abstract_adv_object&                  get_object(int object_id);
	virtual t_abstract_adv_object const&            get_object(int object_id) const;
	virtual t_level_map_point_2d                    get_object_pos(int object_id) const;
	virtual int                                     get_prev_object_id(int object_id) const;
	t_object_id_set const&                          get_recorded_obstacles() const;
	t_spell_ai_importance_map const&                get_scroll_ai_importance_map() const;
	virtual t_shroud_transition_map*                get_shroud_transition_map_ptr(int team);
	virtual t_shroud_transition_map const* get_shroud_transition_map_ptr(int team) const;
	t_editor_team_list const&                               get_teams() const;
	virtual t_abstract_adventure_tile const&                get_tile(t_level_map_point_2d point) const;
	virtual t_abstract_adventure_tile&                      get_tile(t_level_map_point_2d point);
	virtual t_abstract_adventure_tile_vertex const&         get_tile_vertex(t_level_map_point_2d point) const;
	virtual t_abstract_adventure_tile_vertex&               get_tile_vertex(t_level_map_point_2d point);
	virtual t_quad<t_abstract_adventure_tile_vertex const&> get_tile_vertex_quad(t_level_map_point_2d point) const;
	virtual t_quad<t_abstract_adventure_tile_vertex&>       get_tile_vertex_quad(t_level_map_point_2d point);
	t_timed_event_list const&                               get_timed_events() const;
	t_editor_name_set const&                                get_town_names() const;
	t_triggerable_event_list const&                         get_triggerable_events() const;
	t_editor_name_set const&                                get_triggerable_event_names() const;
	std::string                                             get_victory_condition() const;

	bool         has_obstacle_area() const;
	bool         has_player_teams() const; // two players are allies
	bool         has_previous_obstacle_area() const;
	void         import_text(std::istream& stream, t_text_tag tag); // throw( t_import_text_error )
	virtual bool is_floating(int object_id) const;
	bool         is_in_obstacle_area(t_level_map_point_2d const& point) const;
	bool         is_map_name_set() const;
	bool         is_player_present(t_player_color color) const;
	bool         is_previous_obstacle_area(t_level_map_point_2d const& point) const;
	bool         is_standard_victory_condition_enabled() const;
	void         keep_obstacle_area(); // as the previous one, for another try at filling it
	void         move_object(int object_id, t_level_map_point_2d const& pos);
	int          place_object(std::auto_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos);
	void         record_obstacles(t_object_id_set const& object_ids);
	std::auto_ptr<t_editor_adv_object> remove_object(int object_id);
	void                               remove_player(t_player_color color);
	std::auto_ptr<t_editor_adv_object> replace_object(int object_id, std::auto_ptr<t_editor_adv_object> object);
	void                               reset_carryover_artifacts();

	void         set_allowed_artifacts(t_artifact_set const& artifacts);
	void         set_allowed_heroes(t_bool_array const& heroes);
	void         set_allowed_skills(t_skill_set const& skills);
	void         set_allowed_spells(t_spell_set const& spells);
	void         set_artifact_ai_importance_map(t_artifact_ai_importance_map const& importance_map);
	void         set_carryover_description(std::string const& description);
	void         set_carryover_in_artifacts(t_artifact_set const& artifacts);
	void         set_carryover_out_artifacts(t_artifact_set const& artifacts);
	void         set_epilogue(std::auto_ptr<t_editor_scenario_cut_scene_info> epilogue);
	void         set_in_obstacle_area(t_level_map_point_2d const& point, bool is_in_area);
	void         set_is_multiplayer(bool is_multiplayer);
	virtual void set_num_levels(int num_levels);
	void         set_loss_condition(std::string const& loss_condition);
	void         set_map_name(std::string const& name);
	void         set_parchment_ai_importance_map(t_spell_ai_importance_map const& importance_map);
	void         set_prologue(std::auto_ptr<t_editor_scenario_cut_scene_info> prologue);
	void         set_scroll_ai_importance_map(t_spell_ai_importance_map const& importance_map);
	void         set_teams(t_editor_team_list const& teams);
	void         set_victory_condition(std::string const& victory_condition);
	void         sink_object(int object_id); // puts it on the tiles where it is

	// The events in the argument become those of the map, and the argument gets the old ones.
	void swap_continuous_events(t_continuous_event_list& events);
	void swap_placed_events(t_placed_event_list& events);
	void swap_timed_events(t_timed_event_list& events);
	void swap_triggerable_events(t_triggerable_event_list& events);
	bool write(std::streambuf& stream) const;

	t_editor_adventure_map& operator=(t_editor_adventure_map const& other);

	using t_abstract_adventure_map::set_map_description;
	using t_abstract_adventure_map::set_map_difficulty;

protected:
	virtual void stamp_object(int object_id);
	virtual void unstamp_object(int object_id);

private:
	t_editor_adventure_tile& get_editor_tile(t_level_map_point_2d const& point);
	void                     read(std::streambuf& stream, int version, std::string const& name);

	t_copy_on_write_ptr<t_impl> m_impl;
}; // SIZE(t_editor_adventure_map, 0xc)

#endif
