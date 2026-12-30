#include "editor_adventure_map.h"

#include <algorithm>
#include <map>
#include <memory>
#include <stdlib.h>
#include <typeinfo>
#include <utility>

#include "enum_operators.h"
#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "compute_crc.h"
#include "default_heroes.h"
#include "editor_obelisk_data.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_deletion_marker.h"
#include "editor_hero_holder.h"
#include "editor_ownable_adv_object.h"
#include "editor_script_action.h"
#include "editor_script_action_io.h"
#include "editor_script_variable_enumerator.h"
#include "editor_scriptable_object.h"
#include "editor_team_list.h"
#include "editor_town.h"
#include "external_string.h"
#include "footprint.h"
#include "function_handler.h"
#include "handler.h"
#include "hero_portrait.h"
#include "installed_expansion.h"
#include "isometric_map.h"
#include "map_level.h"
#include "map_size.h"
#include "map_version.h"
#include "owned_ptr.h"
#include "polymorphic_copy_on_write_ptr.h"
#include "shared_ptr.h"
#include "spell_ai_importance_map.h"
#include "spell_properties.h"
#include "static_vector.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "string_import_export.h"
#include "text_tag.h"
#include "tile_size.h"
#include "town_type_set.h"

namespace
{
	// The names are those of the same two texts in map_header.cpp of the game.
	t_external_string const k_default_loss_condition("default_loss_condition");
	t_external_string const k_default_victory_condition("default_victory_condition");

	// The marks in the file with the texts of a map.
	char const k_map_name_tag[] = "map_name";
	char const k_map_description_tag[] = "map_description";
	char const k_carryover_description_tag[] = "carryover_description";
	char const k_timed_event_tag[] = "timed_event";
	char const k_triggerable_event_tag[] = "triggerable_event";
	char const k_continuous_event_tag[] = "continuous_event";
	char const k_placed_event_tag[] = "placed_event";
	char const k_loss_condition_tag[] = "loss_condition";
	char const k_victory_condition_tag[] = "victory_condition";
	char const k_prologue_info_tag[] = "prologue_info";
	char const k_epilogue_info_tag[] = "epilogue_info";

	int const k_bits_per_byte = 8;

	// In version 10 the single script event list has a version for each entry.
	int const k_old_script_event_version = 0;

	// The tiles in blocks of 4 by 4, so that a copy of a map shares all but what has changed.
	class t_tile_map
	{
	public:
		t_tile_map()
		{
		}
		t_tile_map(int size, int num_levels)
		{
			m_blocks->initialize((size + k_block_size - 1) / k_block_size, num_levels, k_adventure_tile_height * k_block_size,
			                     t_block_ptr());
		}

		t_editor_adventure_tile&       get(t_level_map_point_2d const& point);
		t_editor_adventure_tile const& get(t_level_map_point_2d const& point) const;
		void                           set_num_levels(int num_levels);

	private:
		enum
		{
			k_block_size = 4
		};
		typedef t_static_vector<t_static_vector<t_editor_adventure_tile, k_block_size>, k_block_size> t_block;
		typedef t_copy_on_write_ptr<t_block>                                                          t_block_ptr;

		t_copy_on_write_ptr<t_isometric_map<t_block_ptr> > m_blocks;
	};

	t_editor_adventure_tile& t_tile_map::get(t_level_map_point_2d const& point)
	{
		t_block& block = *m_blocks->get(t_level_map_point_2d(point / k_block_size, point.level));

		return block[point.column % k_block_size][point.row % k_block_size];
	}

	t_editor_adventure_tile const& t_tile_map::get(t_level_map_point_2d const& point) const
	{
		t_block const& block = *m_blocks->get(t_level_map_point_2d(point / k_block_size, point.level));

		return block[point.column % k_block_size][point.row % k_block_size];
	}

	// The corners of the tiles in blocks of 12 by 12. There is one more of them than of the
	// tiles in each direction.
	//
	// The numbers of the blocks run down the rows first. With three blocks on a side:
	//
	//     column    0-11   12-23   24-35
	//   row  0-11     0       3       6
	//       12-23     1       4       7       the second level goes on with 9
	//       24-35     2       5       8
	class t_vertex_map
	{
	public:
		t_vertex_map();
		t_vertex_map(int size, int num_levels)
		{
			t_blocks& blocks = *m_blocks;

			// There is one vertex more than tiles in a row.
			int const count_per_row = (size + 1 + k_block_size - 1) / k_block_size;

			blocks.count_per_row = count_per_row;
			blocks.count_per_level = count_per_row * count_per_row;
			blocks.values.resize(blocks.count_per_level * num_levels, t_block_ptr());
		}

		t_abstract_adventure_tile_vertex&       get(t_level_map_point_2d const& point);
		t_abstract_adventure_tile_vertex const& get(t_level_map_point_2d const& point) const;
		void                                    set_num_levels(int num_levels);

	private:
		enum
		{
			k_block_size = 12
		};
		typedef t_static_vector<t_static_vector<t_abstract_adventure_tile_vertex, k_block_size>, k_block_size> t_block;
		typedef t_copy_on_write_ptr<t_block>                                                                   t_block_ptr;

		struct t_blocks
		{
			int                      count_per_row;
			int                      count_per_level;
			std::vector<t_block_ptr> values;
		};

		static t_level_map_point_2d get_block_point(t_level_map_point_2d const& point)
		{
			return t_level_map_point_2d(point.row / k_block_size, point.column / k_block_size, point.level);
		}

		int get_block_index(t_level_map_point_2d const& block_point) const
		{
			t_blocks const& blocks = *m_blocks;

			return block_point.row + block_point.column * blocks.count_per_row + block_point.level * blocks.count_per_level;
		}

		t_copy_on_write_ptr<t_blocks> m_blocks;
	};

	t_vertex_map::t_vertex_map()
	{
		m_blocks->count_per_row = 0;
		m_blocks->count_per_level = 0;
	}

	t_abstract_adventure_tile_vertex& t_vertex_map::get(t_level_map_point_2d const& point)
	{
		t_blocks& blocks = *m_blocks;
		t_block&  block = *blocks.values[get_block_index(get_block_point(point))];

		return block[point.column % k_block_size][point.row % k_block_size];
	}

	t_abstract_adventure_tile_vertex const& t_vertex_map::get(t_level_map_point_2d const& point) const
	{
		t_blocks const& blocks = *m_blocks;
		t_block const&  block = *blocks.values[get_block_index(get_block_point(point))];

		return block[point.column % k_block_size][point.row % k_block_size];
	}

	// The objects copy themselves as what the game knows of them.
	class t_adv_object_cloner
	{
	public:
		std::auto_ptr<t_editor_adv_object> operator()(t_editor_adv_object const* object) const
		{
			return std::auto_ptr<t_editor_adv_object>(dynamic_cast<t_editor_adv_object*>(object->clone().release()));
		}
	};

	typedef t_polymorphic_copy_on_write_ptr<t_editor_adv_object, t_adv_object_cloner> t_adv_object_ptr;

	struct t_object_info
	{
		t_object_info()
			: is_floating(false)
		{
		}

		int                  next_id;
		int                  previous_id;
		bool                 is_floating;
		t_level_map_point_2d pos;
		t_adv_object_ptr     object;
	};

	// The objects in blocks of 16, these in blocks of 16, and so on.
	//
	// The number of an object says where it stands. Each part of it is the index in one list, which
	// leads to the next one, and the last list has the objects themselves:
	//
	//    bit      12 | 11      8 | 7       4 | 3       0
	//   +------------+-----------+-----------+-----------+
	//   |  m_infos   |  level_1  |  level_2  |  level_3  |
	//   +------------+-----------+-----------+-----------+
	//
	// A change after the map was copied copies only the lists on this way.
	class t_object_info_array
	{
	public:
		t_object_info_array()
			: m_count(0)
		{
		}

		t_object_info&       append_new();
		t_object_info&       get(int index);
		t_object_info const& get(int index) const;
		int                  get_count() const
		{
			return m_count;
		}

		t_object_info& operator[](int index)
		{
			return get(index);
		}
		t_object_info const& operator[](int index) const
		{
			return get(index);
		}

	private:
		enum
		{
			k_level_1_shift = 12,
			k_level_1_mask = 0xfff,
			k_level_2_shift = 8,
			k_level_2_mask = 0xff,
			k_level_3_shift = 4,
			k_level_3_mask = 0xf
		};

		class t_obj_info_vector_ptr : public t_copy_on_write_ptr<std::vector<t_object_info> >
		{
		};
		class t_obj_info_vector_ptr_vector_ptr : public t_copy_on_write_ptr<std::vector<t_obj_info_vector_ptr> >
		{
		};
		class t_obj_info_vector_ptr_vector_ptr_vector_ptr : public t_copy_on_write_ptr<std::vector<t_obj_info_vector_ptr_vector_ptr> >
		{
		};
		class t_obj_info_tree_ptr : public t_copy_on_write_ptr<std::vector<t_obj_info_vector_ptr_vector_ptr_vector_ptr> >
		{
		};

		int                 m_count;
		t_obj_info_tree_ptr m_infos;
	};

	t_object_info& t_object_info_array::get(int index)
	{
		t_obj_info_vector_ptr_vector_ptr_vector_ptr& level_1 = (*m_infos)[index >> k_level_1_shift];

		index &= k_level_1_mask;

		t_obj_info_vector_ptr_vector_ptr& level_2 = (*level_1)[index >> k_level_2_shift];

		index &= k_level_2_mask;

		t_obj_info_vector_ptr& level_3 = (*level_2)[index >> k_level_3_shift];

		index &= k_level_3_mask;
		return (*level_3)[index];
	}

	t_object_info const& t_object_info_array::get(int index) const
	{
		t_obj_info_vector_ptr_vector_ptr_vector_ptr const& level_1 = (*m_infos)[index >> k_level_1_shift];

		index &= k_level_1_mask;

		t_obj_info_vector_ptr_vector_ptr const& level_2 = (*level_1)[index >> k_level_2_shift];

		index &= k_level_2_mask;

		t_obj_info_vector_ptr const& level_3 = (*level_2)[index >> k_level_3_shift];

		index &= k_level_3_mask;
		return (*level_3)[index];
	}

	t_object_info& t_object_info_array::append_new()
	{
		std::vector<t_obj_info_vector_ptr_vector_ptr_vector_ptr>& level_1 = *m_infos;
		std::vector<t_object_info>*                               infos;

		if ((m_count & k_level_1_mask) != 0)
		{
			std::vector<t_obj_info_vector_ptr_vector_ptr>& level_2 = *level_1.back();

			if ((m_count & k_level_2_mask) != 0)
			{
				std::vector<t_obj_info_vector_ptr>& level_3 = *level_2.back();

				if ((m_count & k_level_3_mask) == 0)
					level_3.push_back(t_obj_info_vector_ptr());
				infos = level_3.back().get();
			}
			else
			{
				level_2.push_back(t_obj_info_vector_ptr_vector_ptr());

				std::vector<t_obj_info_vector_ptr>& level_3 = *level_2.back();

				level_3.push_back(t_obj_info_vector_ptr());
				infos = level_3.back().get();
			}
		}
		else
		{
			level_1.push_back(t_obj_info_vector_ptr_vector_ptr_vector_ptr());

			std::vector<t_obj_info_vector_ptr_vector_ptr>& level_2 = *level_1.back();

			level_2.push_back(t_obj_info_vector_ptr_vector_ptr());

			std::vector<t_obj_info_vector_ptr>& level_3 = *level_2.back();

			level_3.push_back(t_obj_info_vector_ptr());
			infos = level_3.back().get();
		}
		infos->push_back(t_object_info());
		m_count++;
		return infos->back();
	}

	// The tiles that the user has marked for obstacles.
	class t_obstacle_area
	{
	public:
		t_obstacle_area()
			: m_tile_count(0)
		{
		}
		t_obstacle_area(int size, int num_levels)
			: m_tile_count(0), m_tiles(size, num_levels, 1, t_flag())
		{
		}

		void clear();
		bool empty() const
		{
			return m_tile_count <= 0;
		}
		bool get(t_level_map_point_2d const& point) const
		{
			return m_tiles.get(point);
		}
		void set(t_level_map_point_2d const& point, bool is_in_area)
		{
			bool& tile = m_tiles.get(point);

			if (tile != is_in_area)
			{
				if (tile)
					m_tile_count--;
				else
					m_tile_count++;
				tile = is_in_area;
			}
		}
		void set_num_levels(int num_levels);

	private:
		typedef bool t_flag;

		int                     m_tile_count;
		t_isometric_map<t_flag> m_tiles;
	};

	void t_obstacle_area::clear()
	{
		t_level_map_point_2d point;

		m_tile_count = 0;
		for (point.level = 0; point.level < m_tiles.get_levels(); point.level++)
			for (point.row = 0; point.row < m_tiles.get_size(); point.row++)
			{
				int const row_end = m_tiles.get_row_end(point.row);

				for (point.column = m_tiles.get_row_start(point.row); point.column < row_end; point.column++)
					m_tiles.get(point) = false;
			}
	}

	void t_obstacle_area::set_num_levels(int num_levels)
	{
		if (num_levels == 1)
		{
			t_level_map_point_2d point;

			point.level = k_map_level_underground;
			for (point.row = 0; point.row < m_tiles.get_size(); point.row++)
			{
				int const row_end = m_tiles.get_row_end(point.row);

				for (point.column = m_tiles.get_row_start(point.row); point.column < row_end; point.column++)
					if (m_tiles.get(point))
						m_tile_count--;
			}
		}
		m_tiles.set_levels(num_levels);
	}

	class t_internal_player_info : public t_editor_player_info
	{
	public:
		t_internal_player_info(t_player_color color);

		void add_object(t_editor_abstract_playable_adv_object const& object);
		void remove_object(t_editor_abstract_playable_adv_object const& object);

		virtual bool            can_be_human() const;
		virtual void            clear_custom_alignments();
		virtual void            clear_max_level();
		virtual t_ai_importance get_ai_importance() const;
		virtual void            get_alignments(t_alignment_set& result) const;
		virtual bool            get_alignments_customized() const;
		virtual t_player_color  get_color() const;
		virtual void            get_legal_alignments(t_alignment_set& result) const;
		virtual unsigned short  get_max_level() const;
		virtual bool            has_max_level() const;
		virtual bool            has_objects() const;
		virtual void            set_ai_importance(t_ai_importance importance);
		virtual void            set_alignments(t_alignment_set const& alignments);
		virtual void            set_can_be_human(bool can_be_human);
		virtual void            set_max_level(unsigned short level);

	private:
		enum
		{
			k_default_max_level = 20
		};

		t_ai_importance m_ai_importance;
		t_alignment_set m_alignments;
		bool            m_can_be_human;
		t_player_color  m_color;
		bool            m_has_custom_alignments;
		bool            m_has_max_level;
		unsigned short  m_max_level;
		int             m_object_count;
		int             m_other_alignment_count[k_town_type_count]; // of the objects that are not towns
		int             m_town_count[k_town_type_count];
	};

	t_internal_player_info::t_internal_player_info(t_player_color color)
		: m_ai_importance(k_ai_importance_normal),
		  m_can_be_human(true),
		  m_color(color),
		  m_has_custom_alignments(false),
		  m_has_max_level(false),
		  m_max_level(k_default_max_level),
		  m_object_count(0)
	{
		for (int i = 0; i < k_town_type_count; i++)
		{
			m_town_count[i] = 0;
			m_other_alignment_count[i] = 0;
		}
	}

	void t_internal_player_info::add_object(t_editor_abstract_playable_adv_object const& object)
	{
		t_alignment_set alignments;

		m_object_count++;
		object.get_alignments(alignments);
		if (dynamic_cast<t_editor_town_base const*>(&object) != NULL)
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_town_count[i]++;
		}
		else
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_other_alignment_count[i]++;
		}
	}

	bool t_internal_player_info::can_be_human() const
	{
		return m_can_be_human;
	}

	void t_internal_player_info::clear_custom_alignments()
	{
		m_has_custom_alignments = false;
	}

	void t_internal_player_info::clear_max_level()
	{
		m_has_max_level = false;
	}

	t_ai_importance t_internal_player_info::get_ai_importance() const
	{
		return m_ai_importance;
	}

	void t_internal_player_info::get_alignments(t_alignment_set& result) const
	{
		t_alignment_set legal_alignments;

		get_legal_alignments(legal_alignments);
		if (m_has_custom_alignments)
			result = m_alignments & legal_alignments;
		else
			result = legal_alignments;
	}

	bool t_internal_player_info::get_alignments_customized() const
	{
		return m_has_custom_alignments;
	}

	t_player_color t_internal_player_info::get_color() const
	{
		return m_color;
	}

	unsigned short t_internal_player_info::get_max_level() const
	{
		return m_max_level;
	}

	bool t_internal_player_info::has_max_level() const
	{
		return m_has_max_level;
	}

	void t_internal_player_info::get_legal_alignments(t_alignment_set& result) const
	{
		int i;

		result.reset();
		for (i = 0; i < result.size(); i++)
			if (m_town_count[i] > 0)
				result.set(i);
		if (result.none())
		{
			for (i = 0; i < result.size(); i++)
				if (m_other_alignment_count[i] > 0)
					result.set(i);
		}
	}

	bool t_internal_player_info::has_objects() const
	{
		return m_object_count > 0;
	}

	void t_internal_player_info::set_ai_importance(t_ai_importance importance)
	{
		m_ai_importance = importance;
	}

	void t_internal_player_info::set_alignments(t_alignment_set const& alignments)
	{
		m_alignments = alignments;
		m_has_custom_alignments = true;
	}

	void t_internal_player_info::set_can_be_human(bool can_be_human)
	{
		m_can_be_human = can_be_human;
	}

	void t_internal_player_info::set_max_level(unsigned short level)
	{
		m_has_max_level = true;
		m_max_level = level;
	}

	void t_internal_player_info::remove_object(t_editor_abstract_playable_adv_object const& object)
	{
		t_alignment_set alignments;

		m_object_count--;
		object.get_alignments(alignments);
		if (dynamic_cast<t_editor_town_base const*>(&object) != NULL)
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_town_count[i]--;
		}
		else
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_other_alignment_count[i]--;
		}
	}

	class t_editor_adventure_map_impl
	{
	public:
		typedef t_editor_adventure_map::t_continuous_event_list  t_continuous_event_list;
		typedef t_editor_adventure_map::t_object_id_set          t_object_id_set;
		typedef t_editor_adventure_map::t_placed_event_list      t_placed_event_list;
		typedef t_editor_adventure_map::t_timed_event_list       t_timed_event_list;
		typedef t_editor_adventure_map::t_triggerable_event_list t_triggerable_event_list;
		typedef t_editor_adventure_map::t_spell_set              t_spell_set;

		struct t_names
		{
			t_copy_on_write_ptr<t_editor_name_set> m_hero_names;
			t_copy_on_write_ptr<t_editor_name_set> m_town_names;
			t_copy_on_write_ptr<t_editor_name_set> m_deletion_marker_names;
			t_copy_on_write_ptr<t_editor_name_set> m_triggerable_event_names;
			t_copy_on_write_ptr<t_editor_name_set> m_placed_event_names;
			t_copy_on_write_ptr<t_editor_name_set> m_numeric_variable_names;
			t_copy_on_write_ptr<t_editor_name_set> m_boolean_variable_names;
		};

		typedef std::map<t_player_color, t_internal_player_info> t_player_map;

		struct t_properties
		{
			t_copy_on_write_ptr<t_player_map>                 m_players;
			t_copy_on_write_ptr<t_editor_obelisk_data>        m_obelisk_data[k_obelisk_color_count];
			t_copy_on_write_ptr<t_timed_event_list>           m_timed_events;
			t_copy_on_write_ptr<t_triggerable_event_list>     m_triggerable_events;
			t_copy_on_write_ptr<t_continuous_event_list>      m_continuous_events;
			t_copy_on_write_ptr<t_placed_event_list>          m_placed_events;
			t_copy_on_write_ptr<t_editor_team_list>           m_teams;
			t_copy_on_write_ptr<t_artifact_set>               m_allowed_artifacts;
			t_copy_on_write_ptr<t_bool_array>                 m_allowed_heroes;
			t_copy_on_write_ptr<t_skill_set>                  m_allowed_skills;
			t_copy_on_write_ptr<t_spell_set>                  m_allowed_spells;
			t_copy_on_write_ptr<std::string>                  m_loss_condition;
			t_copy_on_write_ptr<std::string>                  m_victory_condition;
			t_shared_ptr<t_editor_scenario_cut_scene_info>    m_prologue;
			t_shared_ptr<t_editor_scenario_cut_scene_info>    m_epilogue;
			t_copy_on_write_ptr<t_artifact_set>               m_carryover_in_artifacts;
			t_copy_on_write_ptr<t_artifact_set>               m_carryover_out_artifacts;
			t_copy_on_write_ptr<t_artifact_ai_importance_map> m_artifact_ai_importance_map;
			t_copy_on_write_ptr<t_spell_ai_importance_map>    m_parchment_ai_importance_map;
			t_copy_on_write_ptr<t_spell_ai_importance_map>    m_scroll_ai_importance_map;
			t_copy_on_write_ptr<std::string>                  m_carryover_description;
			bool                                              m_is_map_name_set : 1;
			bool                                              m_allowed_artifacts_customized : 1;
			bool                                              m_allowed_heroes_customized : 1;
			bool                                              m_allowed_skills_customized : 1;
			bool                                              m_allowed_spells_customized : 1;
			bool                                              m_custom_loss_condition_enabled : 1;
			bool                                              m_custom_victory_condition_enabled : 1;
			bool                                              m_standard_victory_condition_enabled : 1;
			bool                                              m_is_multiplayer : 1;
		};

		void add_owner(t_editor_adv_object const& object);
		void add_player(t_player_color color);
		void initialize(int size, int num_levels);
		void move_object_to_end(int id); // of the list
		void on_adding_object(int id);
		void on_removing_object(int id);
		void read_ai_importance_maps(std::streambuf& stream, int version); // these throw t_load_failure
		void read_allowed_artifacts(std::streambuf& stream, int version);
		void read_allowed_heroes(std::streambuf& stream, int version);
		void read_allowed_skills(std::streambuf& stream, int version);
		void read_allowed_spells(std::streambuf& stream, int version);
		void read_carryover_artifacts(std::streambuf& stream, int version);
		void read_carryover_description(std::streambuf& stream, int version);
		void read_conditions(std::streambuf& stream, int version);
		void read_continuous_events(std::streambuf& stream);
		void read_cut_scenes(std::streambuf& stream, int version);
		void read_is_multiplayer(std::streambuf& stream, int version);
		void read_obelisk_data(std::streambuf& stream, int version);
		void read_placed_events(std::streambuf& stream, int version);
		void read_player_data(std::streambuf& stream, int version);
		void read_players(std::streambuf& stream, int version);
		void read_script_events(std::streambuf& stream, int version); // the triggerable and the continuous ones
		void read_teams(std::streambuf& stream, int version);
		void read_tile(std::streambuf& stream, int version, t_level_map_point_2d const& point);
		void read_timed_events(std::streambuf& stream, int version);
		void read_triggerable_events(std::streambuf& stream);
		void remove_player(t_player_color color);
		bool teams_are_valid() const;
		void write_ai_importance_maps(std::streambuf& stream) const; // these throw t_streambuf_write_failure
		void write_allowed_artifacts(std::streambuf& stream) const;
		void write_allowed_heroes(std::streambuf& stream) const;
		void write_allowed_skills(std::streambuf& stream) const;
		void write_allowed_spells(std::streambuf& stream) const;
		void write_carryover_artifacts(std::streambuf& stream) const;
		void write_carryover_description(std::streambuf& stream) const;
		void write_conditions(std::streambuf& stream) const;
		void write_continuous_events(std::streambuf& stream) const;
		void write_cut_scenes(std::streambuf& stream) const;
		void write_obelisk_data(std::streambuf& stream) const;
		void write_placed_events(std::streambuf& stream) const;
		void write_player_data(std::streambuf& stream) const;
		void write_players(std::streambuf& stream) const;
		void write_teams(std::streambuf& stream) const;
		void write_timed_events(std::streambuf& stream) const;
		void write_events(std::streambuf& stream) const;
		void write_triggerable_events(std::streambuf& stream) const;
		bool has_player(t_player_color color) const
		{
			t_player_map const& players = *m_properties->m_players;

			return players.find(color) != players.end();
		}
		t_editor_adv_object const& get_object(int id) const
		{
			return *m_object_infos[id].object;
		}
		t_internal_player_info& get_player_info(t_player_color color)
		{
			return m_properties->m_players->find(color)->second;
		}

		t_tile_map                                m_tiles;
		t_vertex_map                              m_vertices;
		t_object_info_array                       m_object_infos;
		// The objects of the map are a list, and so are the numbers that are free again. The arrows
		// are next_id and previous_id of t_object_info, and -1 is the end:
		//
		//   m_first_object_id --> 2 <--> 0 <--> 4 <-- m_last_object_id
		//   m_free_object_id  --> 3 ---> 1
		//
		// A new object takes the first free number, or the next one behind all others if there is
		// none. It goes to the end of the list, and so does an object that is moved.
		int                                       m_first_object_id;
		int                                       m_last_object_id;
		int                                       m_free_object_id; // the first of a list of the free ones
		t_copy_on_write_ptr<t_names>              m_names;
		t_copy_on_write_ptr<t_properties>         m_properties;
		t_copy_on_write_ptr<t_obstacle_area>      m_obstacle_area;          // marked and not filled yet
		t_copy_on_write_ptr<t_obstacle_area>      m_previous_obstacle_area; // the last one that was filled
		t_copy_on_write_ptr<t_object_id_set>      m_recorded_obstacles;     // that it was filled with
	};

	// An object as the file has it, before its place in the map.
	struct t_object_placement
	{
		t_object_placement(std::auto_ptr<t_editor_adv_object> new_object, t_level_map_point_2d const& new_pos)
			: object(new_object), pos(new_pos)
		{
		}

		t_shared_ptr<t_editor_adv_object> object;
		t_level_map_point_2d              pos;
	};

	typedef std::vector<t_object_placement> t_object_placement_list;

	int get_tile_version(int version)
	{
		if (version >= k_map_version_with_anti_stealth)
			return k_tile_version_with_anti_stealth;
		if (version >= k_map_version_with_tile_visibility)
			return k_tile_version_with_visibility;
		if (version >= k_map_version_with_new_terrain_types)
			return k_tile_version_with_new_terrain_types;
		if (version >= k_map_version_with_rock_terrain)
			return k_tile_version_with_rock_terrain;
		return k_original_tile_version;
	}

	inline int get_object_version(int version)
	{
		if (version >= k_map_version_with_qualified_object_type)
			return k_object_version_with_qualified_type;
		else if (version >= k_map_version_with_army_data)
			return k_object_version_with_army_data;
		else if (version >= k_map_version_with_object_data)
			return k_object_version_with_data;
		else
			return k_original_object_version;
	}

	t_abstract_adventure_map::t_params read_params(std::streambuf& stream, int version)
	{
		try
		{
			t_abstract_adventure_map::t_params result;

			if (version >= k_map_version_with_wide_size)
				result.size = get<unsigned short>(stream);
			else
			{
				// A byte is too small for the size of the largest maps: 304 was stored as 48. No map is
				// smaller than a small one.
				result.size = get<unsigned char>(stream);
				if (result.size < k_small_map_size)
					result.size += 256;
			}
			result.num_levels = get<unsigned char>(stream);
			result.terrain_random_seed = get<long>(stream);
			return result;
		}
		catch (t_streambuf_read_failure const&)
		{
			throw t_editor_adventure_map::t_load_failure();
		}
	}

	void read_objects(std::streambuf& stream, int version, t_object_placement_list& result)
	{
		int const                    object_version = get_object_version(version);
		t_object_placement_list      objects;
		int                          count = get<int>(stream);

		objects.reserve(count);

		t_adv_object_type_change_set accepted_changes;

		while (count > 0)
		{
			t_level_map_point_2d pos;

			stream >> pos;

			std::auto_ptr<t_editor_adv_object> object(
				read_editor_adv_object(stream, k_adv_object_source_file, object_version, accepted_changes));

			if (object.get() == NULL)
				throw t_editor_adventure_map::t_load_failure();
			objects.push_back(t_object_placement(object, pos));
			count--;
		}
		result.swap(objects);
	}
}

class t_editor_adventure_map::t_impl : public t_editor_adventure_map_impl
{
};

namespace
{
	class t_hero_name_inserter
	{
	public:
		t_hero_name_inserter(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_hero_name(std::string const& name)
		{
			m_impl.m_names->m_hero_names->insert(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_hero_name_eraser
	{
	public:
		t_hero_name_eraser(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_hero_name(std::string const& name)
		{
			m_impl.m_names->m_hero_names->erase(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_script_variable_name_inserter
	{
	public:
		t_script_variable_name_inserter(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_boolean_variable_name(std::string const& name)
		{
			m_impl.m_names->m_boolean_variable_names->insert(name);
		}
		void receive_numeric_variable_name(std::string const& name)
		{
			m_impl.m_names->m_numeric_variable_names->insert(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_script_variable_name_eraser
	{
	public:
		t_script_variable_name_eraser(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_boolean_variable_name(std::string const& name)
		{
			m_impl.m_names->m_boolean_variable_names->erase(name);
		}
		void receive_numeric_variable_name(std::string const& name)
		{
			m_impl.m_names->m_numeric_variable_names->erase(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_placed_event_name_inserter
	{
	public:
		t_placed_event_name_inserter(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_event_name(std::string const& name)
		{
			m_impl.m_names->m_placed_event_names->insert(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_placed_event_name_eraser
	{
	public:
		t_placed_event_name_eraser(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_event_name(std::string const& name)
		{
			m_impl.m_names->m_placed_event_names->erase(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_triggerable_event_name_inserter
	{
	public:
		t_triggerable_event_name_inserter(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_event_name(std::string const& name)
		{
			m_impl.m_names->m_triggerable_event_names->insert(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	class t_triggerable_event_name_eraser
	{
	public:
		t_triggerable_event_name_eraser(t_editor_adventure_map_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_event_name(std::string const& name)
		{
			m_impl.m_names->m_triggerable_event_names->erase(name);
		}

	private:
		t_editor_adventure_map_impl& m_impl;
	};

	template <class t_client>
	class t_hero_name_enumerator : private t_editor_hero_name_enumeration_client
	{
	public:
		t_hero_name_enumerator(t_client client);

		void enumerate(t_editor_hero_holder const& holder)
		{
			holder.enumerate_hero_names(*this);
		}

		virtual void receive(std::string const& name);

	private:
		t_client m_client;
	};

	template <class t_client>
	t_hero_name_enumerator<t_client>::t_hero_name_enumerator(t_client client)
		: m_client(client)
	{
	}

	template <class t_client>
	void t_hero_name_enumerator<t_client>::receive(std::string const& name)
	{
		m_client.receive_hero_name(name);
	}

	template <class t_client>
	class t_triggerable_event_name_enumerator : private t_editor_triggerable_event_name_enumeration_client
	{
	public:
		t_triggerable_event_name_enumerator(t_client client);

		void enumerate(t_editor_scriptable_object const& object)
		{
			object.enumerate_triggerable_event_names(*this);
		}

		virtual void receive(std::string const& name);

	private:
		t_client m_client;
	};

	template <class t_client>
	t_triggerable_event_name_enumerator<t_client>::t_triggerable_event_name_enumerator(t_client client)
		: m_client(client)
	{
	}

	template <class t_client>
	void t_triggerable_event_name_enumerator<t_client>::receive(std::string const& name)
	{
		m_client.receive_event_name(name);
	}

	template <class t_client>
	class t_object_script_variable_enumerator : private t_editor_script_variable_enumerator<t_client>,
												private t_editor_script_action_enumeration_client,
												private t_editor_script_expression_enumeration_client
	{
	public:
		t_object_script_variable_enumerator(t_client client);

		void enumerate(t_editor_scriptable_object const& object)
		{
			object.enumerate_script_actions(*this);
			object.enumerate_script_expressions(*this);
		}

		virtual void receive(t_editor_script_boolean_expression const& expression, t_script_context context);
		virtual void receive(t_editor_script_numeric_expression const& expression, t_script_context context);
		virtual void receive(t_editor_script_action const& action, t_script_context context);
	};

	template <class t_client>
	t_object_script_variable_enumerator<t_client>::t_object_script_variable_enumerator(t_client client)
		: t_editor_script_variable_enumerator<t_client>(client)
	{
	}

	template <class t_client>
	void t_object_script_variable_enumerator<t_client>::receive(t_editor_script_boolean_expression const& expression, t_script_context context)
	{
		t_editor_script_variable_enumerator<t_client>::enumerate(expression);
	}

	template <class t_client>
	void t_object_script_variable_enumerator<t_client>::receive(t_editor_script_numeric_expression const& expression, t_script_context context)
	{
		t_editor_script_variable_enumerator<t_client>::enumerate(expression);
	}

	template <class t_client>
	void t_object_script_variable_enumerator<t_client>::receive(t_editor_script_action const& action, t_script_context context)
	{
		t_editor_script_variable_enumerator<t_client>::enumerate(action);
	}

	template <class t_event, class t_client>
	void enumerate_script_variables(std::vector<t_event> const& events, t_client client)
	{
		t_editor_script_variable_enumerator<t_client> enumerator = client;
		std::vector<t_event>::const_iterator       event;
		std::vector<t_event>::const_iterator end = events.end();

		for (event = events.begin(); event != end; ++event)
			enumerator.enumerate(event->get_script());
	}

	template <class t_event>
	void read_events(t_editor_adventure_map_impl& impl, std::streambuf& stream, std::vector<t_event>& events)
	{
		int count = get<unsigned short>(stream);

		events.reserve(count);
		try
		{
			while (count > 0)
			{
				events.push_back(t_event(stream));
				count--;
			}
		}
		catch (t_editor_script_event::t_read_failure const&)
		{
			throw t_editor_adventure_map::t_load_failure();
		}
		enumerate_script_variables(events, t_script_variable_name_inserter(impl));
	}

	template <class t_event, class t_client>
	void enumerate_event_names(std::vector<t_event> const& events, t_client client)
	{
		std::vector<t_event>::const_iterator       event;
		std::vector<t_event>::const_iterator end = events.end();

		for (event = events.begin(); event != end; ++event)
			client.receive_event_name(event->get_name());
	}
}

// Who owns something plays, although the list of the players may lack them.
inline void t_editor_adventure_map_impl::add_owner(t_editor_adv_object const& object)
{
	t_editor_abstract_playable_adv_object const* playable = dynamic_cast<t_editor_abstract_playable_adv_object const*>(&object);

	if (playable != NULL && playable->is_playable())
	{
		t_player_color const owner = playable->get_owner();

		if (owner != k_player_gray && !has_player(owner))
			add_player(owner);
	}
}

void t_editor_adventure_map_impl::add_player(t_player_color color)
{
	t_properties& properties = *m_properties;

	properties.m_players->insert(std::make_pair(color, t_internal_player_info(color)));
	properties.m_teams->push_back(t_editor_team(color));
}

void t_editor_adventure_map_impl::initialize(int size, int num_levels)
{
	m_tiles = t_tile_map(size, num_levels);
	m_vertices = t_vertex_map(size, num_levels);
	m_first_object_id = k_no_object;
	m_last_object_id = k_no_object;
	m_free_object_id = k_no_object;

	t_properties& properties = *m_properties;

	for (t_obelisk_color color = t_obelisk_color(0); color < k_obelisk_color_count; enum_incr(color))
		properties.m_obelisk_data[color] = t_copy_on_write_ptr<t_editor_obelisk_data>(t_editor_obelisk_data(color));
	properties.m_is_map_name_set = false;
	properties.m_allowed_artifacts_customized = false;
	properties.m_allowed_heroes_customized = false;
	properties.m_allowed_skills_customized = false;
	properties.m_allowed_spells_customized = false;
	properties.m_custom_loss_condition_enabled = false;
	properties.m_custom_victory_condition_enabled = false;
	properties.m_standard_victory_condition_enabled = true;
	properties.m_is_multiplayer = false;
	properties.m_carryover_in_artifacts->set();
	properties.m_carryover_out_artifacts->reset();
	properties.m_artifact_ai_importance_map->clear();
	properties.m_parchment_ai_importance_map->clear();
	properties.m_scroll_ai_importance_map->clear();
	m_obstacle_area.reset(t_obstacle_area(size, num_levels));
	m_previous_obstacle_area = m_obstacle_area;
}

void t_editor_adventure_map_impl::move_object_to_end(int id)
{
	if (m_last_object_id == id)
		return;

	t_object_info& info = m_object_infos[id];

	m_object_infos[info.next_id].previous_id = info.previous_id;
	if (info.previous_id != k_no_object)
		m_object_infos[info.previous_id].next_id = info.next_id;
	else
		m_first_object_id = info.next_id;
	info.next_id = k_no_object;
	info.previous_id = m_last_object_id;
	if (m_last_object_id != k_no_object)
		m_object_infos[m_last_object_id].next_id = id;
	else
		m_first_object_id = id;
	m_last_object_id = id;
}

void t_editor_adventure_map_impl::on_adding_object(int id)
{
	t_editor_adv_object const& object = get_object(id);

	t_editor_abstract_playable_adv_object const* playable = dynamic_cast<t_editor_abstract_playable_adv_object const*>(&object);

	if (playable != NULL && playable->get_owner() != k_player_gray && playable->is_playable())
		get_player_info(playable->get_owner()).add_object(*playable);

	t_editor_hero_holder const* hero_holder = dynamic_cast<t_editor_hero_holder const*>(&object);

	if (hero_holder != NULL)
		t_hero_name_enumerator<t_hero_name_inserter>(*this).enumerate(*hero_holder);

	t_editor_town_base const* town = dynamic_cast<t_editor_town_base const*>(&object);

	if (town != NULL && !town->get_given_name().empty())
		m_names->m_town_names->insert(town->get_given_name());

	t_editor_scriptable_object const* scriptable = dynamic_cast<t_editor_scriptable_object const*>(&object);

	if (scriptable != NULL)
	{
		t_object_script_variable_enumerator<t_script_variable_name_inserter>(*this).enumerate(*scriptable);
		t_triggerable_event_name_enumerator<t_triggerable_event_name_inserter>(*this).enumerate(*scriptable);
	}

	t_editor_deletion_marker const* marker = dynamic_cast<t_editor_deletion_marker const*>(&object);

	if (marker != NULL && !marker->get_marker_name().empty())
		m_names->m_deletion_marker_names->insert(marker->get_marker_name());
}

void t_editor_adventure_map_impl::on_removing_object(int id)
{
	t_editor_adv_object const& object = get_object(id);

	t_editor_deletion_marker const* marker = dynamic_cast<t_editor_deletion_marker const*>(&object);

	if (marker != NULL && !marker->get_marker_name().empty())
		m_names->m_deletion_marker_names->erase(marker->get_marker_name());

	t_editor_scriptable_object const* scriptable = dynamic_cast<t_editor_scriptable_object const*>(&object);

	if (scriptable != NULL)
	{
		t_triggerable_event_name_enumerator<t_triggerable_event_name_eraser>(*this).enumerate(*scriptable);
		t_object_script_variable_enumerator<t_script_variable_name_eraser>(*this).enumerate(*scriptable);
	}

	t_editor_town_base const* town = dynamic_cast<t_editor_town_base const*>(&object);

	if (town != NULL && !town->get_given_name().empty())
		m_names->m_town_names->erase(town->get_given_name());

	t_editor_hero_holder const* hero_holder = dynamic_cast<t_editor_hero_holder const*>(&object);

	if (hero_holder != NULL)
		t_hero_name_enumerator<t_hero_name_eraser>(*this).enumerate(*hero_holder);

	t_editor_abstract_playable_adv_object const* playable = dynamic_cast<t_editor_abstract_playable_adv_object const*>(&object);

	if (playable != NULL && playable->get_owner() != k_player_gray && playable->is_playable())
		m_properties->m_players->find(playable->get_owner())->second.remove_object(*playable);
}

namespace
{
	// Ours, not proven: read_cut_scenes alone has the shape of such a helper.
	inline bool get_flag(std::streambuf& stream)
	{
		bool result;

		stream >> result;
		return result;
	}

	void handle_allowed_artifacts(t_artifact_type artifact, bool& is_allowed)
	{
		is_allowed = allowed_by_default(artifact);
	}
}

inline void t_editor_adventure_map_impl::read_allowed_artifacts(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < k_map_version_with_custom_lists)
	{
		properties.m_allowed_artifacts_customized = false;
		return;
	}
	properties.m_allowed_artifacts_customized = get<unsigned char>(stream) != 0;
	if (properties.m_allowed_artifacts_customized)
	{
		if (!properties.m_allowed_artifacts->read(stream, function_2_handler(handle_allowed_artifacts)))
			throw t_editor_adventure_map::t_load_failure();
	}
}

void t_editor_adventure_map_impl::read_allowed_heroes(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < k_map_version_with_custom_lists)
	{
		properties.m_allowed_heroes_customized = false;
		return;
	}
	properties.m_allowed_heroes_customized = get<unsigned char>(stream) != 0;
	if (properties.m_allowed_heroes_customized)
	{
		if (!properties.m_allowed_heroes->read(stream))
			throw t_editor_adventure_map::t_load_failure();
		if (properties.m_allowed_heroes->size() < get_hero_portrait_count())
		{
			properties.m_allowed_heroes->reserve(get_hero_portrait_count());
			while (properties.m_allowed_heroes->size() < get_hero_portrait_count())
				properties.m_allowed_heroes->push_back(hero_allowed_by_default(properties.m_allowed_heroes->size()));
		}
		else if (properties.m_allowed_heroes->size() > get_hero_portrait_count())
			throw t_editor_adventure_map::t_load_failure();
	}
}

inline void t_editor_adventure_map_impl::read_allowed_skills(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < k_map_version_with_custom_lists)
	{
		properties.m_allowed_skills_customized = false;
		return;
	}
	properties.m_allowed_skills_customized = get<unsigned char>(stream) != 0;
	if (properties.m_allowed_skills_customized)
	{
		if (!properties.m_allowed_skills->read(stream))
			throw t_editor_adventure_map::t_load_failure();
	}
}

void t_editor_adventure_map_impl::read_allowed_spells(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < k_map_version_with_custom_lists)
	{
		properties.m_allowed_spells_customized = false;
		return;
	}
	properties.m_allowed_spells_customized = get<unsigned char>(stream) != 0;
	if (properties.m_allowed_spells_customized)
	{
		int            i;
		unsigned short bit_count = get<unsigned short>(stream);

		if (bit_count > properties.m_allowed_spells->size())
			throw t_editor_adventure_map::t_load_failure();

		unsigned short               byte_count = (bit_count + k_bits_per_byte - 1) / k_bits_per_byte;
		t_owned_array<unsigned char> buffer(new unsigned char[byte_count]);

		if (::read(stream, buffer.get(), byte_count) == 0)
			throw t_editor_adventure_map::t_load_failure();
		for (i = 0; i < bit_count; i++)
			properties.m_allowed_spells->set(i, (buffer[i / k_bits_per_byte] >> i % k_bits_per_byte) & 1);
		for (; i < properties.m_allowed_spells->size(); i++)
			properties.m_allowed_spells->set(i, is_teachable(static_cast<t_spell>(i)));
	}
}

void t_editor_adventure_map_impl::read_ai_importance_maps(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < k_map_version_with_ai_importance)
	{
		properties.m_artifact_ai_importance_map->clear();
		properties.m_parchment_ai_importance_map->clear();
		properties.m_scroll_ai_importance_map->clear();
	}
	else
	{
		if (!properties.m_artifact_ai_importance_map->read(stream) || !properties.m_parchment_ai_importance_map->read(stream)
		    || !properties.m_scroll_ai_importance_map->read(stream))
			throw t_editor_adventure_map::t_load_failure();
	}
}

inline void t_editor_adventure_map_impl::read_carryover_artifacts(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_carryover_artifacts)
		return;

	t_properties& properties = *m_properties;

	if (!properties.m_carryover_in_artifacts->read(stream, true) || !properties.m_carryover_out_artifacts->read(stream, false))
		throw t_editor_adventure_map::t_load_failure();
}

inline void t_editor_adventure_map_impl::read_carryover_description(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_carryover_description)
		return;
	if (!read_string16(stream, *m_properties->m_carryover_description))
		throw t_editor_adventure_map::t_load_failure();
}

inline void t_editor_adventure_map_impl::read_continuous_events(std::streambuf& stream)
{
	read_events(*this, stream, *m_properties->m_continuous_events);
}

// The scenes had no place of their own in the file at first.
void t_editor_adventure_map_impl::read_cut_scenes(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_cut_scenes)
		return;

	t_properties& properties = *m_properties;

	try
	{
		if (get_flag(stream))
			properties.m_prologue = new t_editor_scenario_cut_scene_info(stream);
		if (get_flag(stream))
			properties.m_epilogue = new t_editor_scenario_cut_scene_info(stream);
	}
	catch (t_editor_scenario_cut_scene_info::t_read_failure const&)
	{
		throw t_editor_adventure_map::t_load_failure();
	}
}

inline void t_editor_adventure_map_impl::read_is_multiplayer(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_multiplayer)
		m_properties->m_is_multiplayer = false;
	else
		m_properties->m_is_multiplayer = get<unsigned char>(stream) != 0;
}

inline void t_editor_adventure_map_impl::read_obelisk_data(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_obelisk_data)
		return;

	t_properties& properties = *m_properties;

	// Retail bug: nobody looks whether this could be read.
	for (t_obelisk_color color = t_obelisk_color(0); color < k_obelisk_color_count; enum_incr(color))
		properties.m_obelisk_data[color]->read(color, stream);
}

inline void t_editor_adventure_map_impl::read_placed_events(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_placed_events)
		return;

	t_placed_event_list& events = *m_properties->m_placed_events;

	read_events(*this, stream, events);
	enumerate_event_names(events, t_placed_event_name_inserter(*this));
}

void t_editor_adventure_map_impl::read_players(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_player_list)
		return;

	t_player_map& players = *m_properties->m_players;
	int           count = get<unsigned char>(stream);

	if (count < 0 || count > k_max_players)
		throw t_editor_adventure_map::t_load_failure();
	while (count > 0)
	{
		t_player_color color = static_cast<t_player_color>(get<unsigned char>(stream));

		if (color < 0 || color >= k_max_players)
			throw t_editor_adventure_map::t_load_failure();

		t_player_map::iterator iterator = players.insert(std::make_pair(color, t_internal_player_info(color))).first;

		if (version >= k_map_version_with_player_options)
		{
			t_internal_player_info& player = iterator->second;

			player.set_can_be_human(get<unsigned char>(stream) != 0);

			bool is_customized;

			stream >> is_customized;

			t_town_type_set alignments;

			if (!alignments.read(stream))
				throw t_editor_adventure_map::t_load_failure();
			if (is_customized)
				player.set_alignments(alignments);
			else
				player.clear_custom_alignments();
		}
		count--;
	}
}

void t_editor_adventure_map_impl::read_player_data(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_player_options)
		return;

	t_player_map& players = *m_properties->m_players;
	int           count = players.size();

	while (count != 0)
	{
		t_player_color color = static_cast<t_player_color>(get<unsigned char>(stream));

		if (color < 0 || color >= k_max_players)
			throw t_editor_adventure_map::t_load_failure();

		t_internal_player_info& player = players.find(color)->second;

		if (get<unsigned char>(stream))
			player.set_max_level(get<unsigned short>(stream));
		else
			player.clear_max_level();
		if (version < k_map_version_with_ai_importance)
			player.set_ai_importance(k_ai_importance_normal);
		else
			player.set_ai_importance(static_cast<t_ai_importance>(get<unsigned char>(stream)));
		count--;
	}
}

void t_editor_adventure_map_impl::read_timed_events(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_timed_events)
		return;

	t_timed_event_list& events = *m_properties->m_timed_events;

	events.resize(get<unsigned short>(stream));

	t_timed_event_list::iterator const end = events.end();

	for (t_timed_event_list::iterator event = events.begin(); event != end; ++event)
	{
		bool is_read;

		if (version < k_map_version_with_separate_event_lists)
			is_read = read_old_timed_event(stream, *event);
		else
			is_read = event->read(stream);
		if (!is_read)
			throw t_editor_adventure_map::t_load_failure();
	}
	enumerate_script_variables(events, t_script_variable_name_inserter(*this));
}

inline void t_editor_adventure_map_impl::read_triggerable_events(std::streambuf& stream)
{
	t_triggerable_event_list& events = *m_properties->m_triggerable_events;

	read_events(*this, stream, events);
	enumerate_event_names(events, t_triggerable_event_name_inserter(*this));
}

// Version 10 had one list for both kinds of events.
void t_editor_adventure_map_impl::read_script_events(std::streambuf& stream, int version)
{
	if (version < k_map_version_with_script_events)
		return;
	if (version >= k_map_version_with_separate_event_lists)
	{
		read_triggerable_events(stream);
		read_continuous_events(stream);
	}
	else
	{
		t_properties& properties = *m_properties;
		int           count = get<unsigned short>(stream);

		while (count > 0)
		{
			int event_version = get<unsigned short>(stream);

			if (event_version != k_old_script_event_version)
				throw t_editor_adventure_map::t_load_failure();

			std::string name;

			if (!read_string16(stream, name))
				throw t_editor_adventure_map::t_load_failure();

			bool                                  is_continuous = get<unsigned char>(stream) != 0;
			std::auto_ptr<t_editor_script_action> script(read_script_action(stream));

			if (script.get() == NULL)
				throw t_editor_adventure_map::t_load_failure();
			if (is_continuous)
			{
				if (!is_valid_event_name(name))
					name = k_default_continuous_event_name_str;

				t_continuous_event_list& events = *properties.m_continuous_events;

				events.push_back(t_editor_global_continuous_event());

				t_editor_global_continuous_event& event = events.back();

				event.set_name(name);
				event.set_script(script);
			}
			else
			{
				if (!is_valid_event_name(name))
					name = k_default_triggerable_event_name_str;

				t_triggerable_event_list& events = *properties.m_triggerable_events;

				events.push_back(t_editor_global_triggerable_event());

				t_editor_global_triggerable_event& event = events.back();

				event.set_name(name);
				event.set_script(script);
			}
			count--;
		}

		t_triggerable_event_list const& triggerable_events = *properties.m_triggerable_events.get_const();

		enumerate_script_variables(triggerable_events, t_script_variable_name_inserter(*this));
		enumerate_event_names(triggerable_events, t_triggerable_event_name_inserter(*this));
		enumerate_script_variables(*properties.m_continuous_events.get_const(), t_script_variable_name_inserter(*this));
	}
}

void t_editor_adventure_map_impl::read_teams(std::streambuf& stream, int version)
{
	t_editor_team_list& teams = *m_properties->m_teams;

	if (version < k_map_version_with_teams)
	{
		t_editor_team_list new_teams; // each player alone

		for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
			if (has_player(color))
				new_teams.push_back(t_editor_team(color));
		teams.swap(new_teams);
	}
	else if (!teams.read(stream))
		throw t_editor_adventure_map::t_load_failure();
	if (!teams_are_valid())
		throw t_editor_adventure_map::t_load_failure();
}

inline void t_editor_adventure_map_impl::read_tile(std::streambuf& stream, int version, t_level_map_point_2d const& point)
{
	if (!m_tiles.get(point).read(stream, get_tile_version(version)))
		throw t_editor_adventure_map::t_load_failure();
}

void t_editor_adventure_map_impl::read_conditions(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < k_map_version_with_custom_conditions)
	{
		properties.m_custom_loss_condition_enabled = false;
		properties.m_custom_victory_condition_enabled = false;
	}
	else
	{
		properties.m_custom_loss_condition_enabled = get<unsigned char>(stream) != 0;
		if (properties.m_custom_loss_condition_enabled && !read_string16(stream, *properties.m_loss_condition))
			throw t_editor_adventure_map::t_load_failure();
		properties.m_custom_victory_condition_enabled = get<unsigned char>(stream) != 0;
		if (properties.m_custom_victory_condition_enabled && !read_string16(stream, *properties.m_victory_condition))
			throw t_editor_adventure_map::t_load_failure();
	}
}

void t_editor_adventure_map_impl::remove_player(t_player_color color)
{
	t_properties& properties = *m_properties;

	properties.m_players->erase(color);

	t_editor_team_list const& teams = *properties.m_teams.get_const();

	for (int i = 0; i < teams.size(); i++)
		if (teams[i].test(color))
		{
			t_editor_team_list& new_teams = *properties.m_teams;

			std::bitset<k_max_players>& team = new_teams[i];

			team.reset(color);
			if (team.none())
				new_teams.erase(new_teams.begin() + i);
			return;
		}
}

// Each player belongs to one team, and only players belong to them.
bool t_editor_adventure_map_impl::teams_are_valid() const
{
	t_player_color                     color;
	bool                               has_team[k_max_players];
	t_editor_team_list const&          teams = *m_properties->m_teams;
	t_editor_team_list::const_iterator team;

	memset(has_team, 0, sizeof(has_team));
	for (team = teams.begin(); team != teams.end(); ++team)
		for (color = k_player_red; color < k_max_players; enum_incr(color))
			if (team->test(color))
			{
				if (has_team[color] || !has_player(color))
					return false;
				has_team[color] = true;
			}
	for (color = k_player_red; color < k_max_players; enum_incr(color))
		if (has_player(color) && !has_team[color])
			return false;
	return true;
}

namespace
{
	template <class t_event>
	void write_event_list(std::streambuf& stream, std::vector<t_event> const& events)
	{
		put<unsigned short>(stream, events.size());

		std::vector<t_event>::const_iterator event;
		std::vector<t_event>::const_iterator end = events.end();

		for (event = events.begin(); event != end; ++event)
			if (!event->write(stream))
				throw t_streambuf_write_failure();
	}
}

inline void t_editor_adventure_map_impl::write_allowed_artifacts(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_allowed_artifacts_customized);
	if (properties.m_allowed_artifacts_customized && !properties.m_allowed_artifacts->write(stream))
		throw t_streambuf_write_failure();
}

inline void t_editor_adventure_map_impl::write_allowed_heroes(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_allowed_heroes_customized);
	if (properties.m_allowed_heroes_customized && !properties.m_allowed_heroes->write(stream))
		throw t_streambuf_write_failure();
}

inline void t_editor_adventure_map_impl::write_allowed_skills(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_allowed_skills_customized);
	if (properties.m_allowed_skills_customized && !properties.m_allowed_skills->write(stream))
		throw t_streambuf_write_failure();
}

void t_editor_adventure_map_impl::write_allowed_spells(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_allowed_spells_customized);
	if (properties.m_allowed_spells_customized)
	{
		unsigned short bit_count = properties.m_allowed_spells->size();

		put<unsigned short>(stream, bit_count);

		unsigned short               byte_count = (bit_count + k_bits_per_byte - 1) / k_bits_per_byte;
		t_owned_array<unsigned char> buffer(new unsigned char[byte_count]);

		memset(buffer.get(), 0, byte_count);
		for (int i = 0; i < bit_count; i++)
			if (properties.m_allowed_spells->test(i))
				buffer[i / k_bits_per_byte] |= 1 << i % k_bits_per_byte;
		if (::write(stream, buffer.get(), byte_count) == 0)
			throw t_streambuf_write_failure();
	}
}

inline void t_editor_adventure_map_impl::write_ai_importance_maps(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	if (!properties.m_artifact_ai_importance_map->write(stream) || !properties.m_parchment_ai_importance_map->write(stream)
	    || !properties.m_scroll_ai_importance_map->write(stream))
		throw t_streambuf_write_failure();
}

inline void t_editor_adventure_map_impl::write_carryover_artifacts(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	if (!properties.m_carryover_in_artifacts->write(stream) || !properties.m_carryover_out_artifacts->write(stream))
		throw t_streambuf_write_failure();
}

inline void t_editor_adventure_map_impl::write_carryover_description(std::streambuf& stream) const
{
	if (!write_string16(stream, *m_properties->m_carryover_description))
		throw t_streambuf_write_failure();
}

inline void t_editor_adventure_map_impl::write_continuous_events(std::streambuf& stream) const
{
	write_event_list(stream, *m_properties->m_continuous_events);
}

void t_editor_adventure_map_impl::write_cut_scenes(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	if (properties.m_prologue.get() != NULL)
	{
		put<bool>(stream, true);
		if (!properties.m_prologue->write(stream))
			throw t_streambuf_write_failure();
	}
	else
		put<bool>(stream, false);
	if (properties.m_epilogue.get() != NULL)
	{
		put<bool>(stream, true);
		if (!properties.m_epilogue->write(stream))
			throw t_streambuf_write_failure();
	}
	else
		put<bool>(stream, false);
}

// Retail bug: nobody looks whether this could be written.
inline void t_editor_adventure_map_impl::write_obelisk_data(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	for (t_obelisk_color color = t_obelisk_color(0); color < k_obelisk_color_count; enum_incr(color))
	{
		properties.m_obelisk_data[color]->write(stream);
	}
}

inline void t_editor_adventure_map_impl::write_placed_events(std::streambuf& stream) const
{
	write_event_list(stream, *m_properties->m_placed_events);
}

void t_editor_adventure_map_impl::write_players(std::streambuf& stream) const
{
	t_player_map const& players = *m_properties->m_players;

	put<unsigned char>(stream, players.size());

	t_player_map::const_iterator const end = players.end();

	for (t_player_map::const_iterator player = players.begin(); player != end; ++player)
	{
		put<unsigned char>(stream, player->first);

		t_internal_player_info const& info = player->second;

		put<unsigned char>(stream, info.can_be_human());
		put<unsigned char>(stream, info.get_alignments_customized());

		t_town_type_set alignments;

		info.get_alignments(alignments);
		if (!alignments.write(stream))
			throw t_streambuf_write_failure();
	}
}

void t_editor_adventure_map_impl::write_player_data(std::streambuf& stream) const
{
	t_player_map const&                players = *m_properties->m_players;
	t_player_map::const_iterator const end = players.end();

	for (t_player_map::const_iterator player = players.begin(); player != end; ++player)
	{
		put<unsigned char>(stream, player->first);

		t_internal_player_info const& info = player->second;

		put<unsigned char>(stream, info.has_max_level());
		if (info.has_max_level())
			put<unsigned short>(stream, info.get_max_level());
		put<unsigned char>(stream, info.get_ai_importance());
	}
}

inline void t_editor_adventure_map_impl::write_teams(std::streambuf& stream) const
{
	if (!m_properties->m_teams->write(stream))
		throw t_streambuf_write_failure();
}

inline void t_editor_adventure_map_impl::write_timed_events(std::streambuf& stream) const
{
	write_event_list(stream, *m_properties->m_timed_events);
}

inline void t_editor_adventure_map_impl::write_triggerable_events(std::streambuf& stream) const
{
	write_event_list(stream, *m_properties->m_triggerable_events);
}

// Not understood: this does not call the four functions above, whose cost the inliner would
// have no room for in write().
inline void t_editor_adventure_map_impl::write_events(std::streambuf& stream) const
{
	write_event_list(stream, *m_properties->m_timed_events);
	write_event_list(stream, *m_properties->m_triggerable_events);
	write_event_list(stream, *m_properties->m_continuous_events);
	write_event_list(stream, *m_properties->m_placed_events);
}

void t_editor_adventure_map_impl::write_conditions(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_custom_loss_condition_enabled);
	if (properties.m_custom_loss_condition_enabled)
	{
		if (!write_string16(stream, *properties.m_loss_condition))
			throw t_streambuf_write_failure();
	}
	put<unsigned char>(stream, properties.m_custom_victory_condition_enabled);
	if (properties.m_custom_victory_condition_enabled)
	{
		if (!write_string16(stream, *properties.m_victory_condition))
			throw t_streambuf_write_failure();
	}
}

bool t_editor_adventure_tile::is_blocked() const
{
	return m_covering_object_count > 0 || get_rock_terrain_type() != k_rock_none || get_terrain() == k_terrain_water
	    || get_terrain() == k_terrain_swamp;
}

t_editor_adventure_map::t_editor_adventure_map(t_editor_adventure_map const& other)
	: t_abstract_adventure_map(other), m_impl(other.m_impl)
{
}

namespace
{
	t_abstract_adventure_map::t_params make_params(int size, int num_levels)
	{
		t_abstract_adventure_map::t_params result;

		result.size = size;
		result.num_levels = num_levels;
		result.terrain_random_seed = rand();
		return result;
	}

}

t_editor_adventure_map::t_editor_adventure_map(int size, int num_levels)
	: t_abstract_adventure_map(make_params(size, num_levels))
{
	int const level_count = get_num_levels();

	m_impl->initialize(get_size(), level_count);

	t_level_map_point_2d point;

	for (point.level = 0; point.level < level_count; point.level++)
	{
		t_terrain_type const terrain = point.level == k_map_level_surface ? k_terrain_grass : k_terrain_subterranean;
		int const            map_size = get_size();

		for (point.row = 0; point.row < map_size; point.row++)
		{
			int row_start = get_row_start(point.row);
			int row_end = get_row_end(point.row);

			for (point.column = row_start; point.column < row_end; point.column++)
				t_editor_adventure_map::get_tile(point).set_terrain(terrain);
		}
	}
}

t_editor_adventure_map::t_editor_adventure_map(std::streambuf& stream)
{
	int version;

	try
	{
		version = get<unsigned short>(stream);
		if (version < k_oldest_map_header_version || version > k_current_map_version)
			throw t_load_failure();
		if (version >= k_map_version_with_expansion)
		{
			int expansion = get<unsigned short>(stream);

			if (expansion > get_installed_expansion())
				throw t_unsupported_campaign_version(expansion);
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_load_failure();
	}
	init(read_params(stream, version));
	m_impl->initialize(get_size(), get_num_levels());
	read(stream, version, std::string());
}

t_editor_adventure_map::t_editor_adventure_map(std::streambuf& stream, int version, std::string const& name)
	: t_abstract_adventure_map(read_params(stream, version))
{
	m_impl->initialize(get_size(), get_num_levels());
	read(stream, version, name);
}

t_editor_adventure_map::~t_editor_adventure_map()
{
}

void t_editor_adventure_map::add_player(t_player_color color)
{
	m_impl->add_player(color);
}

void t_editor_adventure_map::clear_allowed_artifacts()
{
	m_impl->m_properties->m_allowed_artifacts_customized = false;
}

void t_editor_adventure_map::clear_allowed_heroes()
{
	m_impl->m_properties->m_allowed_heroes_customized = false;
}

void t_editor_adventure_map::clear_allowed_skills()
{
	m_impl->m_properties->m_allowed_skills_customized = false;
}

void t_editor_adventure_map::clear_allowed_spells()
{
	m_impl->m_properties->m_allowed_spells_customized = false;
}

void t_editor_adventure_map::clear_custom_loss_condition()
{
	m_impl->m_properties->m_custom_loss_condition_enabled = false;
}

void t_editor_adventure_map::clear_custom_victory_condition()
{
	m_impl->m_properties->m_custom_victory_condition_enabled = false;
}

void t_editor_adventure_map::enable_standard_victory_condition(bool enabled)
{
	m_impl->m_properties->m_standard_victory_condition_enabled = enabled;
}

void t_editor_adventure_map::erase_obstacle_area()
{
	m_impl->m_obstacle_area->clear();
}

void t_editor_adventure_map::erase_previous_obstacle_area()
{
	m_impl->m_previous_obstacle_area->clear();
}

namespace
{
	inline void write_object_text_tag(std::ostream& stream, t_editor_adv_object const& object, t_level_map_point_2d const& pos, t_text_tag parent)
	{
		t_text_tag tag = make_text_tag(typeid(object).name(), parent);
		int        number = pos.row;

		tag = compute_crc(tag, &number, sizeof(number));
		number = pos.column;
		tag = compute_crc(tag, &number, sizeof(number));
		number = pos.level;
		tag = compute_crc(tag, &number, sizeof(number));
		write_text_tag(stream, tag);
	}

	template <class t_event>
	inline void export_events(std::ostream& stream, t_text_tag tag, std::vector<t_event> const& events)
	{
		std::vector<t_event>::const_iterator const end = events.end();

		for (std::vector<t_event>::const_iterator event = events.begin(); event != end; ++event)
			if (event->has_text())
			{
				write_text_tag(stream, make_text_tag(event->get_name(), tag));
				event->export_text(stream);
			}
	}
}

void t_editor_adventure_map::export_text(std::ostream& stream, t_text_tag tag) const
{
	std::string const& map_name = get_map_name();

	if (!map_name.empty())
	{
		write_text_tag(stream, make_text_tag(k_map_name_tag, tag));
		::export_text(stream, map_name);
	}
	std::string const& map_description = get_map_description();

	if (!map_description.empty())
	{
		write_text_tag(stream, make_text_tag(k_map_description_tag, tag));
		::export_text(stream, map_description);
	}
	std::string const& carryover_description = get_carryover_description();

	if (!carryover_description.empty())
	{
		write_text_tag(stream, make_text_tag(k_carryover_description_tag, tag));
		::export_text(stream, carryover_description);
	}

	t_impl::t_properties const& properties = *m_impl->m_properties;

	export_events(stream, make_text_tag(k_timed_event_tag, tag), *properties.m_timed_events);
	export_events(stream, make_text_tag(k_triggerable_event_tag, tag), *properties.m_triggerable_events);
	export_events(stream, make_text_tag(k_continuous_event_tag, tag), *properties.m_continuous_events);
	export_events(stream, make_text_tag(k_placed_event_tag, tag), *properties.m_placed_events);
	std::string const& loss_condition = *properties.m_loss_condition;

	if (!loss_condition.empty())
	{
		write_text_tag(stream, make_text_tag(k_loss_condition_tag, tag));
		::export_text(stream, loss_condition);
	}
	std::string const& victory_condition = *properties.m_victory_condition;

	if (!victory_condition.empty())
	{
		write_text_tag(stream, make_text_tag(k_victory_condition_tag, tag));
		::export_text(stream, victory_condition);
	}
	if (properties.m_prologue.get() != NULL && properties.m_prologue->has_text())
	{
		write_text_tag(stream, make_text_tag(k_prologue_info_tag, tag));
		properties.m_prologue->export_text(stream);
	}
	if (properties.m_epilogue.get() != NULL && properties.m_epilogue->has_text())
	{
		write_text_tag(stream, make_text_tag(k_epilogue_info_tag, tag));
		properties.m_epilogue->export_text(stream);
	}
	for (int id = get_first_object_id(); id != k_no_object; id = get_next_object_id(id))
	{
		t_editor_adv_object const& object = *m_impl->m_object_infos[id].object;

		if (object.has_text())
		{
			write_object_text_tag(stream, object, get_object_pos(id), tag);
			object.export_text(stream);
		}
	}
}

void t_editor_adventure_map::float_object(int object_id)
{
	on_floating_object(object_id);
	m_impl->m_object_infos[object_id].is_floating = true;
}

t_artifact_set const& t_editor_adventure_map::get_allowed_artifacts() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	if (properties.m_allowed_artifacts_customized)
		return *properties.m_allowed_artifacts;

	static t_artifact_set default_artifacts;
	static bool           is_initialized = false;

	if (!is_initialized)
	{
		is_initialized = true;
		for (t_artifact_type artifact = t_artifact_type(0); artifact < k_artifact_type_count; enum_incr(artifact))
			default_artifacts.set(artifact, !is_cut(artifact) && allowed_by_default(artifact));
	}
	return default_artifacts;
}

bool t_editor_adventure_map::get_allowed_artifacts_customized() const
{
	return m_impl->m_properties->m_allowed_artifacts_customized;
}

t_bool_array const& t_editor_adventure_map::get_allowed_heroes() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	if (properties.m_allowed_heroes_customized)
		return *properties.m_allowed_heroes;

	static t_bool_array default_heroes;
	static bool         is_initialized = false;

	if (!is_initialized)
	{
		is_initialized = true;
		default_heroes.resize(get_hero_portrait_count());
		for (int i = 0; i < default_heroes.size(); i++)
			default_heroes[i] = hero_allowed_by_default(i);
	}
	return default_heroes;
}

bool t_editor_adventure_map::get_allowed_heroes_customized() const
{
	return m_impl->m_properties->m_allowed_heroes_customized;
}

t_skill_set const& t_editor_adventure_map::get_allowed_skills() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	if (properties.m_allowed_skills_customized)
		return *properties.m_allowed_skills;

	static t_skill_set const allowed_skills = ~t_skill_set();

	return allowed_skills;
}

bool t_editor_adventure_map::get_allowed_skills_customized() const
{
	return m_impl->m_properties->m_allowed_skills_customized;
}

t_editor_adventure_map::t_spell_set const& t_editor_adventure_map::get_allowed_spells() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	if (properties.m_allowed_spells_customized)
		return *properties.m_allowed_spells;

	static t_spell_set const all_spells = ~t_spell_set();

	return all_spells;
}

bool t_editor_adventure_map::get_allowed_spells_customized() const
{
	return m_impl->m_properties->m_allowed_spells_customized;
}

t_artifact_ai_importance_map const& t_editor_adventure_map::get_artifact_ai_importance_map() const
{
	return *m_impl->m_properties->m_artifact_ai_importance_map;
}

t_editor_name_set const& t_editor_adventure_map::get_boolean_variable_names() const
{
	return *m_impl->m_names->m_boolean_variable_names;
}

std::string const& t_editor_adventure_map::get_carryover_description() const
{
	return *m_impl->m_properties->m_carryover_description;
}

t_artifact_set const& t_editor_adventure_map::get_carryover_in_artifacts() const
{
	return *m_impl->m_properties->m_carryover_in_artifacts;
}

t_artifact_set const& t_editor_adventure_map::get_carryover_out_artifacts() const
{
	return *m_impl->m_properties->m_carryover_out_artifacts;
}

t_editor_adventure_tile const& t_editor_adventure_map::get_const_tile(t_level_map_point_2d const& point) const
{
	return m_impl->m_tiles.get(point);
}

t_abstract_adventure_tile_vertex const& t_editor_adventure_map::get_const_tile_vertex(t_level_map_point_2d const& point) const
{
	return m_impl->m_vertices.get(point);
}

t_editor_adventure_map::t_continuous_event_list const& t_editor_adventure_map::get_continuous_events() const
{
	return *m_impl->m_properties->m_continuous_events;
}

bool t_editor_adventure_map::get_custom_loss_condition_enabled() const
{
	return m_impl->m_properties->m_custom_loss_condition_enabled;
}

bool t_editor_adventure_map::get_custom_victory_condition_enabled() const
{
	return m_impl->m_properties->m_custom_victory_condition_enabled;
}

t_editor_name_set const& t_editor_adventure_map::get_deletion_marker_names() const
{
	return *m_impl->m_names->m_deletion_marker_names;
}

t_editor_adv_object& t_editor_adventure_map::get_editor_object(int object_id)
{
	return *m_impl->m_object_infos[object_id].object;
}

t_editor_adv_object const& t_editor_adventure_map::get_editor_object(int object_id) const
{
	return *m_impl->m_object_infos[object_id].object;
}

t_editor_scenario_cut_scene_info const* t_editor_adventure_map::get_epilogue() const
{
	return m_impl->m_properties->m_epilogue.get();
}

int t_editor_adventure_map::get_first_object_id() const
{
	return m_impl->m_first_object_id;
}

t_editor_name_set const& t_editor_adventure_map::get_hero_names() const
{
	return *m_impl->m_names->m_hero_names;
}

bool t_editor_adventure_map::get_is_multiplayer() const
{
	return m_impl->m_properties->m_is_multiplayer;
}

int t_editor_adventure_map::get_last_object_id() const
{
	return m_impl->m_last_object_id;
}

std::string t_editor_adventure_map::get_loss_condition() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	if (properties.m_custom_loss_condition_enabled)
		return *properties.m_loss_condition;
	return k_default_loss_condition;
}

int t_editor_adventure_map::get_next_object_id(int object_id) const
{
	return m_impl->m_object_infos[object_id].next_id;
}

t_editor_name_set const& t_editor_adventure_map::get_numeric_variable_names() const
{
	return *m_impl->m_names->m_numeric_variable_names;
}

t_editor_obelisk_data& t_editor_adventure_map::get_obelisk_data(t_obelisk_color color)
{
	return *m_impl->m_properties->m_obelisk_data[color];
}

t_editor_obelisk_data const& t_editor_adventure_map::get_obelisk_data(t_obelisk_color color) const
{
	return *m_impl->m_properties->m_obelisk_data[color];
}

t_spell_ai_importance_map const& t_editor_adventure_map::get_parchment_ai_importance_map() const
{
	return *m_impl->m_properties->m_parchment_ai_importance_map;
}

t_editor_adventure_map::t_placed_event_list const& t_editor_adventure_map::get_placed_events() const
{
	return *m_impl->m_properties->m_placed_events;
}

t_editor_name_set const& t_editor_adventure_map::get_placed_event_names() const
{
	return *m_impl->m_names->m_placed_event_names;
}

int t_editor_adventure_map::get_player_count() const
{
	return m_impl->m_properties->m_players->size();
}

t_editor_player_info& t_editor_adventure_map::get_player_info(t_player_color color)
{
	return m_impl->m_properties->m_players->find(color)->second;
}

t_editor_player_info const& t_editor_adventure_map::get_player_info(t_player_color color) const
{
	return m_impl->m_properties->m_players->find(color)->second;
}

t_editor_scenario_cut_scene_info const* t_editor_adventure_map::get_prologue() const
{
	return m_impl->m_properties->m_prologue.get();
}

t_abstract_adv_object& t_editor_adventure_map::get_object(int object_id)
{
	return *m_impl->m_object_infos[object_id].object;
}

t_abstract_adv_object const& t_editor_adventure_map::get_object(int object_id) const
{
	return *m_impl->m_object_infos[object_id].object;
}

t_level_map_point_2d t_editor_adventure_map::get_object_pos(int object_id) const
{
	return m_impl->m_object_infos[object_id].pos;
}

int t_editor_adventure_map::get_prev_object_id(int object_id) const
{
	return m_impl->m_object_infos[object_id].previous_id;
}

t_editor_adventure_map::t_object_id_set const& t_editor_adventure_map::get_recorded_obstacles() const
{
	return *m_impl->m_recorded_obstacles;
}

t_spell_ai_importance_map const& t_editor_adventure_map::get_scroll_ai_importance_map() const
{
	return *m_impl->m_properties->m_scroll_ai_importance_map;
}

t_shroud_transition_map* t_editor_adventure_map::get_shroud_transition_map_ptr(int team)
{
	return NULL;
}

t_shroud_transition_map const* t_editor_adventure_map::get_shroud_transition_map_ptr(int team) const
{
	return NULL;
}

t_editor_team_list const& t_editor_adventure_map::get_teams() const
{
	return *m_impl->m_properties->m_teams;
}

t_abstract_adventure_tile& t_editor_adventure_map::get_tile(t_level_map_point_2d point)
{
	return m_impl->m_tiles.get(point);
}

t_abstract_adventure_tile const& t_editor_adventure_map::get_tile(t_level_map_point_2d point) const
{
	return m_impl->m_tiles.get(point);
}

t_abstract_adventure_tile_vertex& t_editor_adventure_map::get_tile_vertex(t_level_map_point_2d point)
{
	return m_impl->m_vertices.get(point);
}

t_abstract_adventure_tile_vertex const& t_editor_adventure_map::get_tile_vertex(t_level_map_point_2d point) const
{
	return m_impl->m_vertices.get(point);
}

// The corners of a tile, as what to add to its row and column. The next row lies down to the left,
// the next column down to the right:
//
//               top
//               0,0
//     left  1,0     0,1  right
//               1,1
//             bottom
t_quad<t_abstract_adventure_tile_vertex&> t_editor_adventure_map::get_tile_vertex_quad(t_level_map_point_2d point)
{
	t_impl&                           impl = *m_impl;
	t_abstract_adventure_tile_vertex& left = impl.m_vertices.get(t_level_map_point_2d(point.row + 1, point.column, point.level));
	t_abstract_adventure_tile_vertex& top = impl.m_vertices.get(point);
	t_abstract_adventure_tile_vertex& right = impl.m_vertices.get(t_level_map_point_2d(point.row, point.column + 1, point.level));
	t_abstract_adventure_tile_vertex& bottom
	    = impl.m_vertices.get(t_level_map_point_2d(point.row + 1, point.column + 1, point.level));

	return t_quad<t_abstract_adventure_tile_vertex&>(left, top, right, bottom);
}

t_quad<t_abstract_adventure_tile_vertex const&> t_editor_adventure_map::get_tile_vertex_quad(t_level_map_point_2d point) const
{
	t_impl const&                           impl = *m_impl;
	t_abstract_adventure_tile_vertex const& left
	    = impl.m_vertices.get(t_level_map_point_2d(point.row + 1, point.column, point.level));
	t_abstract_adventure_tile_vertex const& top = impl.m_vertices.get(point);
	t_abstract_adventure_tile_vertex const& right
	    = impl.m_vertices.get(t_level_map_point_2d(point.row, point.column + 1, point.level));
	t_abstract_adventure_tile_vertex const& bottom
	    = impl.m_vertices.get(t_level_map_point_2d(point.row + 1, point.column + 1, point.level));

	return t_quad<t_abstract_adventure_tile_vertex const&>(left, top, right, bottom);
}

t_editor_adventure_map::t_timed_event_list const& t_editor_adventure_map::get_timed_events() const
{
	return *m_impl->m_properties->m_timed_events;
}

t_editor_name_set const& t_editor_adventure_map::get_town_names() const
{
	return *m_impl->m_names->m_town_names;
}

t_editor_adventure_map::t_triggerable_event_list const& t_editor_adventure_map::get_triggerable_events() const
{
	return *m_impl->m_properties->m_triggerable_events;
}

t_editor_name_set const& t_editor_adventure_map::get_triggerable_event_names() const
{
	return *m_impl->m_names->m_triggerable_event_names;
}

std::string t_editor_adventure_map::get_victory_condition() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	if (properties.m_custom_victory_condition_enabled)
		return *properties.m_victory_condition;
	return k_default_victory_condition;
}

bool t_editor_adventure_map::has_obstacle_area() const
{
	return !m_impl->m_obstacle_area->empty();
}

bool t_editor_adventure_map::has_player_teams() const
{
	t_impl::t_properties const& properties = *m_impl->m_properties;

	return properties.m_teams->size() < properties.m_players->size();
}

bool t_editor_adventure_map::has_previous_obstacle_area() const
{
	return !m_impl->m_previous_obstacle_area->empty();
}

namespace
{
	template <class t_event>
	inline void import_events(std::istream& stream, t_text_tag tag, std::vector<t_event>& events)
	{
		std::vector<t_event>::iterator const end = events.end();

		for (std::vector<t_event>::iterator event = events.begin(); event != end; ++event)
			if (event->has_text())
			{
				read_text_tag(stream, make_text_tag(event->get_name(), tag));
				event->import_text(stream);
			}
	}

	inline void read_object_text_tag(std::istream& stream, t_editor_adv_object const& object, t_level_map_point_2d const& pos, t_text_tag parent)
	{
		t_text_tag tag = make_text_tag(typeid(object).name(), parent);
		int        number = pos.row;

		tag = compute_crc(tag, &number, sizeof(number));
		number = pos.column;
		tag = compute_crc(tag, &number, sizeof(number));
		number = pos.level;
		tag = compute_crc(tag, &number, sizeof(number));
		read_text_tag(stream, tag);
	}
}

void t_editor_adventure_map::import_text(std::istream& stream, t_text_tag tag)
{
	try
	{
		std::string const& map_name = get_map_name();

		if (!map_name.empty())
		{
			read_text_tag(stream, make_text_tag(k_map_name_tag, tag));

			std::string text;

			::import_text(stream).swap(text);
			if (text != map_name)
				set_map_name(text);
		}

		std::string const& map_description = get_map_description();

		if (!map_description.empty())
		{
			read_text_tag(stream, make_text_tag(k_map_description_tag, tag));

			std::string text;

			::import_text(stream).swap(text);
			if (text != map_description)
				set_map_description(text);
		}

		std::string const& carryover_description = get_carryover_description();

		if (!carryover_description.empty())
		{
			read_text_tag(stream, make_text_tag(k_carryover_description_tag, tag));

			std::string text;

			::import_text(stream).swap(text);
			if (text != carryover_description)
				set_carryover_description(text);
		}

		t_impl::t_properties& properties = *m_impl->m_properties;

		{
			t_timed_event_list events(*properties.m_timed_events);

			import_events(stream, make_text_tag(k_timed_event_tag, tag), events);
			swap_timed_events(events);
		}
		{
			t_triggerable_event_list events(*properties.m_triggerable_events);

			import_events(stream, make_text_tag(k_triggerable_event_tag, tag), events);
			swap_triggerable_events(events);
		}
		{
			t_continuous_event_list events(*properties.m_continuous_events);

			import_events(stream, make_text_tag(k_continuous_event_tag, tag), events);
			swap_continuous_events(events);
		}
		{
			t_placed_event_list events(*properties.m_placed_events);

			import_events(stream, make_text_tag(k_placed_event_tag, tag), events);
			swap_placed_events(events);
		}
		if (!properties.m_loss_condition.get_const()->empty())
		{
			read_text_tag(stream, make_text_tag(k_loss_condition_tag, tag));
			::import_text(stream).swap(*properties.m_loss_condition);
		}
		if (!properties.m_victory_condition.get_const()->empty())
		{
			read_text_tag(stream, make_text_tag(k_victory_condition_tag, tag));
			::import_text(stream).swap(*properties.m_victory_condition);
		}
		if (properties.m_prologue.get() != NULL && properties.m_prologue->has_text())
		{
			read_text_tag(stream, make_text_tag(k_prologue_info_tag, tag));

			std::auto_ptr<t_editor_scenario_cut_scene_info> info(new t_editor_scenario_cut_scene_info(*properties.m_prologue));

			info->import_text(stream);
			properties.m_prologue = info;
		}
		if (properties.m_epilogue.get() != NULL && properties.m_epilogue->has_text())
		{
			read_text_tag(stream, make_text_tag(k_epilogue_info_tag, tag));

			std::auto_ptr<t_editor_scenario_cut_scene_info> info(new t_editor_scenario_cut_scene_info(*properties.m_epilogue));

			info->import_text(stream);
			properties.m_epilogue = info;
		}
		for (int id = get_first_object_id(); id != k_no_object; id = get_next_object_id(id))
		{
			t_editor_adv_object const& object = get_editor_object(id);

			if (object.has_text())
			{
				read_object_text_tag(stream, object, get_object_pos(id), tag);

				std::auto_ptr<t_editor_adv_object> copy(dynamic_cast<t_editor_adv_object*>(object.clone().release()));

				copy->import_text(stream);
				replace_object(id, copy);
			}
		}
	}
	catch (t_import_text_error const&)
	{
		throw t_typed_import_text_error<t_editor_adventure_map, t_import_text_error>();
	}
}

bool t_editor_adventure_map::is_floating(int object_id) const
{
	return m_impl->m_object_infos[object_id].is_floating;
}

bool t_editor_adventure_map::is_in_obstacle_area(t_level_map_point_2d const& point) const
{
	return m_impl->m_obstacle_area->get(point);
}

bool t_editor_adventure_map::is_map_name_set() const
{
	return m_impl->m_properties->m_is_map_name_set;
}

bool t_editor_adventure_map::is_player_present(t_player_color color) const
{
	return m_impl->has_player(color);
}

bool t_editor_adventure_map::is_previous_obstacle_area(t_level_map_point_2d const& point) const
{
	return m_impl->m_previous_obstacle_area->get(point);
}

bool t_editor_adventure_map::is_standard_victory_condition_enabled() const
{
	return m_impl->m_properties->m_standard_victory_condition_enabled;
}

void t_editor_adventure_map::keep_obstacle_area()
{
	t_impl& impl = *m_impl;

	impl.m_previous_obstacle_area = impl.m_obstacle_area;
	impl.m_obstacle_area->clear();
}

void t_editor_adventure_map::move_object(int object_id, t_level_map_point_2d const& pos)
{
	on_moving_object(object_id);

	t_impl& impl = *m_impl;

	impl.move_object_to_end(object_id);
	impl.m_object_infos[object_id].pos = pos;
	on_object_moved(object_id);
}

int t_editor_adventure_map::place_object(std::auto_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos)
{
	t_impl&        impl = *m_impl;
	int            id = impl.m_free_object_id;
	t_object_info* info;

	if (id == k_no_object)
	{
		id = impl.m_object_infos.get_count();
		info = &impl.m_object_infos.append_new();
	}
	else
	{
		info = &impl.m_object_infos[id];
		impl.m_free_object_id = info->next_id;
	}
	info->next_id = k_no_object;
	info->previous_id = impl.m_last_object_id;
	if (impl.m_last_object_id != k_no_object)
		impl.m_object_infos[impl.m_last_object_id].next_id = id;
	else
		impl.m_first_object_id = id;
	impl.m_last_object_id = id;
	info->pos = pos;
	info->object = t_adv_object_ptr(object);
	on_object_placed(id);
	impl.on_adding_object(id);
	return id;
}

void t_editor_adventure_map::record_obstacles(t_object_id_set const& object_ids)
{
	m_impl->m_recorded_obstacles.reset(object_ids);
}

std::auto_ptr<t_editor_adv_object> t_editor_adventure_map::remove_object(int object_id)
{
	t_impl& impl = *m_impl;

	impl.on_removing_object(object_id);
	on_removing_object(object_id);

	t_object_info& info = impl.m_object_infos[object_id];

	if (info.next_id != k_no_object)
		impl.m_object_infos[info.next_id].previous_id = info.previous_id;
	else
		impl.m_last_object_id = info.previous_id;
	if (info.previous_id != k_no_object)
		impl.m_object_infos[info.previous_id].next_id = info.next_id;
	else
		impl.m_first_object_id = info.next_id;
	info.next_id = impl.m_free_object_id;
	impl.m_free_object_id = object_id;
	return info.object.release();
}

void t_editor_adventure_map::remove_player(t_player_color color)
{
	m_impl->remove_player(color);
}

std::auto_ptr<t_editor_adv_object> t_editor_adventure_map::replace_object(int                                object_id,
                                                                          std::auto_ptr<t_editor_adv_object> object)
{
	t_impl& impl = *m_impl;

	impl.on_removing_object(object_id);
	on_removing_object(object_id);

	t_object_info&                     info = impl.m_object_infos[object_id];
	std::auto_ptr<t_editor_adv_object> old_object = info.object.release();

	info.object.reset(object);
	on_object_placed(object_id);
	impl.on_adding_object(object_id);
	return old_object;
}

void t_editor_adventure_map::reset_carryover_artifacts()
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_carryover_in_artifacts->set();
	properties.m_carryover_out_artifacts->reset();
}

void t_editor_adventure_map::set_allowed_artifacts(t_artifact_set const& artifacts)
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_allowed_artifacts_customized = true;
	*properties.m_allowed_artifacts = artifacts;
}

void t_editor_adventure_map::set_allowed_heroes(t_bool_array const& heroes)
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_allowed_heroes_customized = true;
	*properties.m_allowed_heroes = heroes;
}

void t_editor_adventure_map::set_allowed_skills(t_skill_set const& skills)
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_allowed_skills_customized = true;
	*properties.m_allowed_skills = skills;
}

void t_editor_adventure_map::set_allowed_spells(t_spell_set const& spells)
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_allowed_spells_customized = true;
	*properties.m_allowed_spells = spells;
}

void t_editor_adventure_map::set_artifact_ai_importance_map(t_artifact_ai_importance_map const& importance_map)
{
	*m_impl->m_properties->m_artifact_ai_importance_map = importance_map;
}

void t_editor_adventure_map::set_carryover_description(std::string const& description)
{
	*m_impl->m_properties->m_carryover_description = description;
}

void t_editor_adventure_map::set_carryover_in_artifacts(t_artifact_set const& artifacts)
{
	*m_impl->m_properties->m_carryover_in_artifacts = artifacts;
}

void t_editor_adventure_map::set_carryover_out_artifacts(t_artifact_set const& artifacts)
{
	*m_impl->m_properties->m_carryover_out_artifacts = artifacts;
}

void t_editor_adventure_map::set_epilogue(std::auto_ptr<t_editor_scenario_cut_scene_info> epilogue)
{
	m_impl->m_properties->m_epilogue = epilogue;
}

void t_editor_adventure_map::set_in_obstacle_area(t_level_map_point_2d const& point, bool is_in_area)
{
	m_impl->m_obstacle_area->set(point, is_in_area);
}

void t_editor_adventure_map::set_is_multiplayer(bool is_multiplayer)
{
	m_impl->m_properties->m_is_multiplayer = is_multiplayer;
}

void t_editor_adventure_map::set_num_levels(int num_levels)
{
	if (get_num_levels() == num_levels)
		return;
	t_abstract_adventure_map::set_num_levels(num_levels);
	// Redundant: the number is the same by now, so the base class does nothing.
	t_abstract_adventure_map::set_num_levels(num_levels);
	m_impl->m_tiles.set_num_levels(num_levels);
	m_impl->m_vertices.set_num_levels(num_levels);
	m_impl->m_obstacle_area->set_num_levels(num_levels);
	m_impl->m_previous_obstacle_area->set_num_levels(num_levels);
	if (num_levels == 2)
	{
		t_level_map_point_2d point;
		int const            size = get_size();

		point.level = k_map_level_underground;
		for (point.row = 0; point.row < size; point.row++)
		{
			int row_start = get_row_start(point.row);
			int row_end = get_row_end(point.row);

			for (point.column = row_start; point.column < row_end; point.column++)
				t_editor_adventure_map::get_tile(point).set_terrain(k_terrain_subterranean);
		}
	}
}

namespace
{
	void t_tile_map::set_num_levels(int num_levels)
	{
		m_blocks->set_levels(num_levels);
	}

	void t_vertex_map::set_num_levels(int num_levels)
	{
		m_blocks->values.resize(m_blocks->count_per_level * num_levels);
	}
}

void t_editor_adventure_map::set_loss_condition(std::string const& loss_condition)
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_custom_loss_condition_enabled = true;
	*properties.m_loss_condition = loss_condition;
}

void t_editor_adventure_map::set_map_name(std::string const& name)
{
	t_abstract_adventure_map::set_map_name(name);
	m_impl->m_properties->m_is_map_name_set = true;
}

void t_editor_adventure_map::set_parchment_ai_importance_map(t_spell_ai_importance_map const& importance_map)
{
	*m_impl->m_properties->m_parchment_ai_importance_map = importance_map;
}

void t_editor_adventure_map::set_prologue(std::auto_ptr<t_editor_scenario_cut_scene_info> prologue)
{
	m_impl->m_properties->m_prologue = prologue;
}

void t_editor_adventure_map::set_scroll_ai_importance_map(t_spell_ai_importance_map const& importance_map)
{
	*m_impl->m_properties->m_scroll_ai_importance_map = importance_map;
}

void t_editor_adventure_map::set_teams(t_editor_team_list const& teams)
{
	*m_impl->m_properties->m_teams = teams;
}

void t_editor_adventure_map::set_victory_condition(std::string const& victory_condition)
{
	t_impl::t_properties& properties = *m_impl->m_properties;

	properties.m_custom_victory_condition_enabled = true;
	*properties.m_victory_condition = victory_condition;
}

void t_editor_adventure_map::sink_object(int object_id)
{
	t_impl& impl = *m_impl;

	impl.move_object_to_end(object_id);
	impl.m_object_infos[object_id].is_floating = false;
	on_object_placed(object_id);
}

void t_editor_adventure_map::swap_continuous_events(t_continuous_event_list& events)
{
	t_impl& impl = *m_impl;

	enumerate_script_variables(get_continuous_events(), t_script_variable_name_eraser(impl));

	t_copy_on_write_ptr<t_continuous_event_list> new_events;

	new_events->swap(events);
	impl.m_properties->m_continuous_events = new_events;
	enumerate_script_variables(get_continuous_events(), t_script_variable_name_inserter(impl));
}

void t_editor_adventure_map::swap_placed_events(t_placed_event_list& events)
{
	t_impl&                         impl = *m_impl;
	t_placed_event_list const& old_events = get_placed_events();

	enumerate_event_names(old_events, t_placed_event_name_eraser(impl));
	enumerate_script_variables(old_events, t_script_variable_name_eraser(impl));

	t_copy_on_write_ptr<t_placed_event_list> new_events;

	new_events->swap(events);
	impl.m_properties->m_placed_events = new_events;

	t_placed_event_list const& current_events = get_placed_events();

	enumerate_script_variables(current_events, t_script_variable_name_inserter(impl));
	enumerate_event_names(current_events, t_placed_event_name_inserter(impl));
}

void t_editor_adventure_map::swap_timed_events(t_timed_event_list& events)
{
	t_impl& impl = *m_impl;

	enumerate_script_variables(get_timed_events(), t_script_variable_name_eraser(impl));

	t_copy_on_write_ptr<t_timed_event_list> new_events;

	new_events->swap(events);
	impl.m_properties->m_timed_events = new_events;
	enumerate_script_variables(get_timed_events(), t_script_variable_name_inserter(impl));
}

void t_editor_adventure_map::swap_triggerable_events(t_triggerable_event_list& events)
{
	t_impl&                         impl = *m_impl;
	t_triggerable_event_list const& old_events = get_triggerable_events();

	enumerate_event_names(old_events, t_triggerable_event_name_eraser(impl));
	enumerate_script_variables(old_events, t_script_variable_name_eraser(impl));

	t_copy_on_write_ptr<t_triggerable_event_list> new_events;

	new_events->swap(events);
	impl.m_properties->m_triggerable_events = new_events;

	t_triggerable_event_list const& current_events = get_triggerable_events();

	enumerate_script_variables(current_events, t_script_variable_name_inserter(impl));
	enumerate_event_names(current_events, t_triggerable_event_name_inserter(impl));
}

namespace
{
	inline int get_object_count(t_editor_adventure_map const& map)
	{
		int result = 0;

		for (int id = map.get_first_object_id(); id != k_no_object; id = map.get_next_object_id(id))
			result++;
		return result;
	}
}

// A map in the file:
//
//   0         2           4      6        7      11
//   +---------+-----------+------+--------+------+------
//   | version | expansion | size | levels | seed | ...
//   +---------+-----------+------+--------+------+------
//
// What follows has parts of any length, in this order:
//
//   players, name, difficulty, description, teams
//   custom conditions, standard victory, cut scenes, carryover description, multiplayer
//   events of the map: timed, triggerable, continuous, placed
//   obelisks, more data of the players
//   what is allowed: artifacts, heroes, skills, spells
//   carryover artifacts, AI importance of artifacts, parchments and scrolls
//   count of the objects, and each object behind its row, column and level
//   tiles
//   heights of the corners, a byte each
//
// Tiles and corners stand level by level and row by row, and a row has only what belongs to the map
// (get_row_start).
//
// Ours, not proven: the asserts, which the game's t_adventure_map::write() has at the same places,
// the braces and the two references of the last loops.
bool t_editor_adventure_map::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_current_map_version);
		put<unsigned short>(stream, get_installed_expansion());
		put<unsigned short>(stream, get_size());
		put<unsigned char>(stream, get_num_levels());
		put<long>(stream, get_terrain_random_seed());

		t_impl const& impl = *m_impl;

		impl.write_players(stream);
		if (!write_string16(stream, get_map_name()))
		{
			assert(false);
			return false;
		}
		put<unsigned char>(stream, get_map_difficulty());
		if (!write_string16(stream, get_map_description()))
		{
			assert(false);
			return false;
		}
		impl.write_teams(stream);
		impl.write_conditions(stream);
		put<unsigned char>(stream, impl.m_properties->m_standard_victory_condition_enabled);
		impl.write_cut_scenes(stream);
		impl.write_carryover_description(stream);
		put<unsigned char>(stream, impl.m_properties->m_is_multiplayer);
		impl.write_events(stream);
		impl.write_obelisk_data(stream);
		impl.write_player_data(stream);
		impl.write_allowed_artifacts(stream);
		impl.write_allowed_heroes(stream);
		impl.write_allowed_skills(stream);
		impl.write_allowed_spells(stream);
		impl.write_carryover_artifacts(stream);
		impl.write_ai_importance_maps(stream);

		put<int>(stream, get_object_count(*this));
		for (int id = get_first_object_id(); id != k_no_object; id = get_next_object_id(id))
		{
			stream << get_object_pos(id);
			if (!write_editor_adv_object(stream, get_editor_object(id)))
			{
				assert(false);
				return false;
			}
		}

		int const            level_count = get_num_levels();
		int const            size = get_size();
		t_level_map_point_2d point;

		for (point.level = 0; point.level < level_count; point.level++)
		{
			for (point.row = 0; point.row < size; point.row++)
			{
				int const row_start = get_row_start(point.row);
				int const row_end = get_row_end(point.row);

				for (point.column = row_start; point.column < row_end; point.column++)
				{
					t_editor_adventure_tile const& tile = get_const_tile(point);

					if (!tile.write(stream))
					{
						assert(false);
						return false;
					}
				}
			}
		}
		for (point.level = 0; point.level < level_count; point.level++)
		{
			for (point.row = 0; point.row < size + 1; point.row++)
			{
				int const row_start = get_vertex_row_start(point.row);
				int const row_end = get_vertex_row_end(point.row);

				for (point.column = row_start; point.column < row_end; point.column++)
				{
					t_abstract_adventure_tile_vertex const& vertex = get_const_tile_vertex(point);

					put<unsigned char>(stream, vertex.get_height());
				}
			}
		}
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
	return true;
}

t_editor_adventure_map& t_editor_adventure_map::operator=(t_editor_adventure_map const& other)
{
	t_abstract_adventure_map::operator=(other);
	m_impl = other.m_impl;
	return *this;
}

inline t_editor_adventure_tile& t_editor_adventure_map::get_editor_tile(t_level_map_point_2d const& point)
{
	t_impl& impl = *m_impl;

	return impl.m_tiles.get(point);
}

void t_editor_adventure_map::stamp_object(int object_id)
{
	t_abstract_adventure_map::stamp_object(object_id);

	t_editor_adv_object const& object = static_cast<t_editor_adventure_map const*>(this)->get_editor_object(object_id);
	t_footprint const&         footprint = object.get_footprint();

	if (footprint.are_any_cells_flat())
	{
		t_level_map_point_2d pos = get_object_pos(object_id);
		t_map_point_2d       size = footprint.get_size();
		t_map_point_2d       offset;

		for (offset.column = 0; offset.column < size.column; offset.column++)
			for (offset.row = 0; offset.row < size.row; offset.row++)
			{
				t_level_map_point_2d point = pos + offset;

				if (is_valid(point) && footprint.is_cell_flat(offset))
					get_editor_tile(point).add_covering_object();
			}
	}
}

void t_editor_adventure_map::unstamp_object(int object_id)
{
	t_editor_adv_object const& object = static_cast<t_editor_adventure_map const*>(this)->get_editor_object(object_id);
	t_footprint const&         footprint = object.get_footprint();

	if (footprint.are_any_cells_flat())
	{
		t_level_map_point_2d pos = get_object_pos(object_id);
		t_map_point_2d       size = footprint.get_size();
		t_map_point_2d       offset;

		for (offset.column = 0; offset.column < size.column; offset.column++)
			for (offset.row = 0; offset.row < size.row; offset.row++)
			{
				t_level_map_point_2d point = pos + offset;

				if (is_valid(point) && footprint.is_cell_flat(offset))
					get_editor_tile(point).remove_covering_object();
			}
	}
	t_abstract_adventure_map::unstamp_object(object_id);
}

// The files of the first versions have no name for the map.
void t_editor_adventure_map::read(std::streambuf& stream, int version, std::string const& name)
{
	t_impl& impl = *m_impl;

	try
	{
		impl.read_players(stream, version);

		std::string  map_name;
		std::string  description;
		t_difficulty difficulty;

		if (version < k_map_version_with_description)
		{
			map_name = name;
			difficulty = k_difficulty_intermediate;
		}
		else
		{
			if (!read_string16(stream, map_name))
				throw t_load_failure();
			difficulty = static_cast<t_difficulty>(get<unsigned char>(stream));
			if (difficulty < 0 || difficulty >= k_difficulty_count)
				throw t_load_failure();
			if (!read_string16(stream, description))
				throw t_load_failure();
		}
		set_map_name(map_name);
		set_map_difficulty(difficulty);
		set_map_description(description);
		impl.read_teams(stream, version);
		impl.read_conditions(stream, version);
		if (version >= k_map_version_with_standard_victory_option)
			impl.m_properties->m_standard_victory_condition_enabled = get<unsigned char>(stream) != 0;
		else
			impl.m_properties->m_standard_victory_condition_enabled = true;
		if (version >= k_map_version_with_cut_scenes_in_header)
			impl.read_cut_scenes(stream, version);
		impl.read_carryover_description(stream, version);
		impl.read_is_multiplayer(stream, version);
		impl.read_timed_events(stream, version);
		impl.read_script_events(stream, version);
		impl.read_placed_events(stream, version);
		impl.read_obelisk_data(stream, version);
		impl.read_player_data(stream, version);
		impl.read_allowed_artifacts(stream, version);
		impl.read_allowed_heroes(stream, version);
		impl.read_allowed_skills(stream, version);
		impl.read_allowed_spells(stream, version);
		if (version < k_map_version_with_cut_scenes_in_header)
			impl.read_cut_scenes(stream, version);
		impl.read_carryover_artifacts(stream, version);
		impl.read_ai_importance_maps(stream, version);

		t_object_placement_list objects;

		read_objects(stream, version, objects);

		int const            level_count = get_num_levels();
		int const            size = get_size();
		t_level_map_point_2d point;

		for (point.level = 0; point.level < level_count; point.level++)
		{
			for (point.row = 0; point.row < size; point.row++)
			{
				int const row_start = get_row_start(point.row);
				int const row_end = get_row_end(point.row);

				for (point.column = row_start; point.column < row_end; point.column++)
					impl.read_tile(stream, version, point);
			}
		}
		if (version >= k_map_version_with_vertex_heights)
		{
			t_isometric_vertex_map<int> heights(size, level_count, k_adventure_tile_height, 0);

			for (point.level = 0; point.level < level_count; point.level++)
			{
				for (point.row = 0; point.row < size + 1; point.row++)
				{
					int const row_start = get_vertex_row_start(point.row);
					int const row_end = get_vertex_row_end(point.row);

					for (point.column = row_start; point.column < row_end; point.column++)
						heights.get(point) = get<unsigned char>(stream);
				}
			}
			apply_height_map(heights);
		}

		t_object_placement_list::iterator const end = objects.end();

		for (t_object_placement_list::iterator object = objects.begin(); object != end; ++object)
		{
			impl.add_owner(*object->object);
			place_object(object->object.release(), object->pos);
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		throw t_load_failure();
	}
}
