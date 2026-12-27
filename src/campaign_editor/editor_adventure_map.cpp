#include "stdafx.h"

#include "editor_adventure_map.h"

#include <algorithm>
#include <map>
#include <memory>
#include <utility>

#include "enum_operators.h"
#include "artifact_properties.h"
#include "campaign_editor_strings.h"
#include "default_heroes.h"
#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_deletion_marker.h"
#include "editor_event_lists.h"
#include "editor_hero_holder.h"
#include "editor_ownable_adv_object.h"
#include "editor_script_action.h"
#include "editor_script_action_io.h"
#include "editor_script_variable_enumerator.h"
#include "editor_scriptable_object.h"
#include "editor_town.h"
#include "external_string.h"
#include "handler.h"
#include "hero_portrait.h"
#include "isometric_map.h"
#include "owned_ptr.h"
#include "polymorphic_copy_on_write_ptr.h"
#include "shared_ptr.h"
#include "spell_properties.h"
#include "static_vector.h"
#include "streambuf_adv_map_point.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "town_type_set.h"

DATA_AT(0x0083a2b8)
static t_external_string const k_default_loss_condition("default_loss_condition");
DATA_AT(0x0083a2a0)
static t_external_string const k_default_victory_condition("default_victory_condition");

namespace
{
	int const k_no_object = -1;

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

		static t_level_map_point_2d get_block_point(t_level_map_point_2d const& point)
		{
			return t_level_map_point_2d(point / k_block_size, point.level);
		}

		t_copy_on_write_ptr<t_isometric_map<t_block_ptr> > m_blocks;
	};

	VA(0x00545190, 0xaa)
	t_editor_adventure_tile& t_tile_map::get(t_level_map_point_2d const& point)
	{
		return (*m_blocks->get(get_block_point(point)))[point.column % k_block_size][point.row % k_block_size];
	}

	VA(0x00545240, 0x77)
	t_editor_adventure_tile const& t_tile_map::get(t_level_map_point_2d const& point) const
	{
		return (*m_blocks->get(get_block_point(point)))[point.column % k_block_size][point.row % k_block_size];
	}

	// The corners of the tiles in blocks of 12 by 12. There is one more of them than of the
	// tiles in each direction.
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

		int get_block_index(t_level_map_point_2d const& block_point) const
		{
			return block_point.row + block_point.column * m_blocks->count_per_row + block_point.level * m_blocks->count_per_level;
		}

		t_copy_on_write_ptr<t_blocks> m_blocks;
	};

	VA(0x005452c0, 0x199)
	t_vertex_map::t_vertex_map()
	{
		m_blocks->count_per_row = 0;
		m_blocks->count_per_level = 0;
	}

	t_abstract_adventure_tile_vertex& t_vertex_map::get(t_level_map_point_2d const& point)
	{
		return (*m_blocks->values[get_block_index(t_level_map_point_2d(
			point.row / k_block_size, point.column / k_block_size, point.level))])[point.column % k_block_size][point.row % k_block_size];
	}

	VA(0x00545460, 0x79)
	t_abstract_adventure_tile_vertex const& t_vertex_map::get(t_level_map_point_2d const& point) const
	{
		return (*m_blocks->values[get_block_index(t_level_map_point_2d(
			point.row / k_block_size, point.column / k_block_size, point.level))])[point.column % k_block_size][point.row % k_block_size];
	}

	struct t_object_info
	{
		t_object_info()
			: is_floating(false)
		{
		}

		int                                                  next_id;
		int                                                  previous_id;
		bool                                                 is_floating;
		t_level_map_point_2d                                 pos;
		t_polymorphic_copy_on_write_ptr<t_editor_adv_object> object;
	}; // SIZE(t_object_info, 0x1c)

	// The objects in blocks of 16, these in blocks of 16, and so on.
	class t_object_info_array
	{
	public:
		t_object_info_array();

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

		// Evidence: as in abstract_adventure_map.cpp, where the debug map has the names.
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
	}; // SIZE(t_object_info_array, 0x8)

	VA(0x005454e0, 0x91)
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

	VA(0x00545580, 0x4b)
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

	VA(0x005455d0, 0x2be)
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
		void set(t_level_map_point_2d const& point, bool value);
		void set_num_levels(int num_levels);

	private:
		typedef bool t_flag;

		int                     m_tile_count;
		t_isometric_map<t_flag> m_tiles;
	}; // SIZE(t_obstacle_area, 0x30)

	VA(0x005459f0, 0x7e)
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

	VA(0x00545a70, 0x22a)
	void t_obstacle_area::set_num_levels(int num_levels)
	{
		if (num_levels == 1)
		{
			t_level_map_point_2d point;

			point.level = 1;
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
		t_alignment_set m_custom_alignments;
		bool            m_can_be_human;
		t_player_color  m_color;
		bool            m_has_custom_alignments;
		bool            m_has_max_level;
		unsigned short  m_max_level;
		int             m_object_count;
		int             m_alignment_count[k_town_type_count]; // of the objects that are not towns
		int             m_town_count[k_town_type_count];
	}; // SIZE(t_internal_player_info, 0x4c)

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
			m_alignment_count[i] = 0;
		}
	}

	VA(0x00545cf0, 0xb4)
	void t_internal_player_info::add_object(t_editor_abstract_playable_adv_object const& object)
	{
		t_alignment_set alignments;

		m_object_count++;
		object.get_alignments(alignments);
		if (dynamic_cast<t_editor_town_base const*>(&object) != 0)
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_town_count[i]++;
		}
		else
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_alignment_count[i]++;
		}
	}

	VA(0x00545db0, 0x4)
	bool t_internal_player_info::can_be_human() const
	{
		return m_can_be_human;
	}

	VA(0x00545dc0, 0x5)
	void t_internal_player_info::clear_custom_alignments()
	{
		m_has_custom_alignments = false;
	}

	VA(0x00545dd0, 0x5)
	void t_internal_player_info::clear_max_level()
	{
		m_has_max_level = false;
	}

	VA(0x00545de0, 0x4)
	t_ai_importance t_internal_player_info::get_ai_importance() const
	{
		return m_ai_importance;
	}

	VA(0x00545df0, 0x42)
	void t_internal_player_info::get_alignments(t_alignment_set& result) const
	{
		t_alignment_set legal_alignments;

		get_legal_alignments(legal_alignments);
		if (m_has_custom_alignments)
			result = m_custom_alignments & legal_alignments;
		else
			result = legal_alignments;
	}

	VA(0x00545e40, 0x4)
	bool t_internal_player_info::get_alignments_customized() const
	{
		return m_has_custom_alignments;
	}

	VA(0x00545e50, 0x4)
	t_player_color t_internal_player_info::get_color() const
	{
		return m_color;
	}

	VA(0x00545e60, 0x5)
	unsigned short t_internal_player_info::get_max_level() const
	{
		return m_max_level;
	}

	VA(0x00545e70, 0x4)
	bool t_internal_player_info::has_max_level() const
	{
		return m_has_max_level;
	}

	VA(0x00545e80, 0x92)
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
				if (m_alignment_count[i] > 0)
					result.set(i);
		}
	}

	VA(0x00545f20, 0xb)
	bool t_internal_player_info::has_objects() const
	{
		return m_object_count > 0;
	}

	VA(0x00545f30, 0xa)
	void t_internal_player_info::set_ai_importance(t_ai_importance importance)
	{
		m_ai_importance = importance;
	}

	VA(0x00545f40, 0x10)
	void t_internal_player_info::set_alignments(t_alignment_set const& alignments)
	{
		m_custom_alignments = alignments;
		m_has_custom_alignments = true;
	}

	VA(0x00545f50, 0xa)
	void t_internal_player_info::set_can_be_human(bool can_be_human)
	{
		m_can_be_human = can_be_human;
	}

	VA(0x00545f60, 0x10)
	void t_internal_player_info::set_max_level(unsigned short level)
	{
		m_has_max_level = true;
		m_max_level = level;
	}

	VA(0x00545f70, 0xb4)
	void t_internal_player_info::remove_object(t_editor_abstract_playable_adv_object const& object)
	{
		t_alignment_set alignments;

		m_object_count--;
		object.get_alignments(alignments);
		if (dynamic_cast<t_editor_town_base const*>(&object) != 0)
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_town_count[i]--;
		}
		else
		{
			for (int i = 0; i < alignments.size(); i++)
				if (alignments.test(i))
					m_alignment_count[i]--;
		}
	}

	// An object as the file has it, before its place in the map.
	struct t_object_placement
	{
		t_object_placement(std::auto_ptr<t_editor_adv_object> new_object, t_level_map_point_2d const& new_pos)
			: object(new_object), pos(new_pos)
		{
		}

		t_shared_ptr<t_editor_adv_object> object;
		t_level_map_point_2d              pos;
	}; // SIZE(t_object_placement, 0x18)

	typedef std::vector<t_object_placement> t_object_placement_list;

	VA(0x00546030, 0x2a)
	int get_tile_version(int version)
	{
		if (version >= 26)
			return 4;
		if (version >= 19)
			return 3;
		if (version >= 8)
			return 2;
		if (version >= 6)
			return 1;
		return 0;
	}

	inline int get_object_version(int version)
	{
		if (version >= 14)
			return 3;
		else if (version >= 5)
			return 2;
		else if (version >= 4)
			return 1;
		else
			return 0;
	}

	VA(0x00546060, 0x151)
	t_abstract_adventure_map::t_params read_params(std::streambuf& stream, int version)
	{
		try
		{
			t_abstract_adventure_map::t_params result;

			if (version >= 1)
				result.size = get<unsigned short>(stream);
			else
			{
				result.size = get<unsigned char>(stream);
				if (result.size < 76)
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

	VA(0x005461e0, 0x2da)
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

			if (object.get() == 0)
				throw t_editor_adventure_map::t_load_failure();
			objects.push_back(t_object_placement(object, pos));
			count--;
		}
		result.swap(objects);
	}
}

class t_editor_adventure_map::t_impl
{
public:
	struct t_names
	{
		t_copy_on_write_ptr<t_editor_name_set> m_hero_names;
		t_copy_on_write_ptr<t_editor_name_set> m_town_names;
		t_copy_on_write_ptr<t_editor_name_set> m_deletion_marker_names;
		t_copy_on_write_ptr<t_editor_name_set> m_triggerable_event_names;
		t_copy_on_write_ptr<t_editor_name_set> m_placed_event_names;
		t_copy_on_write_ptr<t_editor_name_set> m_numeric_variable_names;
		t_copy_on_write_ptr<t_editor_name_set> m_boolean_variable_names;
	}; // SIZE(t_names, 0x1c)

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
		t_copy_on_write_ptr<t_artifact_ai_importance_map> m_artifact_importance;
		t_copy_on_write_ptr<t_spell_ai_importance_map>    m_parchment_importance;
		t_copy_on_write_ptr<t_spell_ai_importance_map>    m_scroll_importance;
		t_copy_on_write_ptr<std::string>                  m_carryover_description;
		bool                                              m_is_map_name_set : 1;
		bool                                              m_has_custom_artifacts : 1;
		bool                                              m_has_custom_heroes : 1;
		bool                                              m_has_custom_skills : 1;
		bool                                              m_has_custom_spells : 1;
		bool                                              m_has_custom_loss_condition : 1;
		bool                                              m_has_custom_victory_condition : 1;
		bool                                              m_standard_victory_enabled : 1;
		bool                                              m_is_multiplayer : 1;
	}; // SIZE(t_properties, 0x94)

	void add_player(t_player_color color);
	void initialize(int size, int num_levels);
	void move_object_to_end(int id); // of the list
	void on_adding_object(int id);
	void on_removing_object(int id);
	void read_ai_importance_maps(std::streambuf& stream, int version); // these throw t_load_failure
	void read_allowed_heroes(std::streambuf& stream, int version);
	void read_allowed_spells(std::streambuf& stream, int version);
	void read_conditions(std::streambuf& stream, int version);
	void read_continuous_events(std::streambuf& stream);
	void read_cut_scenes(std::streambuf& stream, int version);
	void read_player_data(std::streambuf& stream, int version);
	void read_players(std::streambuf& stream, int version);
	void read_script_events(std::streambuf& stream, int version); // the triggerable and the continuous ones
	void read_teams(std::streambuf& stream, int version);
	void read_timed_events(std::streambuf& stream, int version);
	void read_triggerable_events(std::streambuf& stream);
	void remove_player(t_player_color color);
	bool teams_are_valid() const;
	void write_allowed_spells(std::streambuf& stream) const; // these throw t_streambuf_write_failure
	void write_conditions(std::streambuf& stream) const;
	void write_cut_scenes(std::streambuf& stream) const;
	void write_player_data(std::streambuf& stream) const;
	void write_players(std::streambuf& stream) const;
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
	int                                       m_first_object_id;
	int                                       m_last_object_id;
	int                                       m_free_object_id; // the first of a list of the unused ones
	t_copy_on_write_ptr<t_names>              m_names;
	t_copy_on_write_ptr<t_properties>         m_properties;
	t_copy_on_write_ptr<t_obstacle_area>      m_obstacle_area;          // marked and not filled yet
	t_copy_on_write_ptr<t_obstacle_area>      m_previous_obstacle_area; // the last one that was filled
	t_copy_on_write_ptr<std::vector<int> >    m_recorded_obstacles;     // that it was filled with
}; // SIZE(t_editor_adventure_map::t_impl, 0x30)

namespace
{
	class t_hero_name_inserter
	{
	public:
		t_hero_name_inserter(t_editor_adventure_map::t_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_hero_name(std::string const& name)
		{
			m_impl.m_names->m_hero_names->insert(name);
		}

	private:
		t_editor_adventure_map::t_impl& m_impl;
	};

	class t_hero_name_eraser
	{
	public:
		t_hero_name_eraser(t_editor_adventure_map::t_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_hero_name(std::string const& name)
		{
			m_impl.m_names->m_hero_names->erase(name);
		}

	private:
		t_editor_adventure_map::t_impl& m_impl;
	};

	class t_script_variable_name_inserter
	{
	public:
		t_script_variable_name_inserter(t_editor_adventure_map::t_impl& impl)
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
		t_editor_adventure_map::t_impl& m_impl;
	};

	class t_script_variable_name_eraser
	{
	public:
		t_script_variable_name_eraser(t_editor_adventure_map::t_impl& impl)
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
		t_editor_adventure_map::t_impl& m_impl;
	};

	class t_triggerable_event_name_inserter
	{
	public:
		t_triggerable_event_name_inserter(t_editor_adventure_map::t_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_event_name(std::string const& name)
		{
			m_impl.m_names->m_triggerable_event_names->insert(name);
		}

	private:
		t_editor_adventure_map::t_impl& m_impl;
	};

	class t_triggerable_event_name_eraser
	{
	public:
		t_triggerable_event_name_eraser(t_editor_adventure_map::t_impl& impl)
			: m_impl(impl)
		{
		}

		void receive_event_name(std::string const& name)
		{
			m_impl.m_names->m_triggerable_event_names->erase(name);
		}

	private:
		t_editor_adventure_map::t_impl& m_impl;
	};

	template <class t_client>
	class t_hero_name_enumerator : public t_editor_hero_name_enumeration_client
	{
	public:
		t_hero_name_enumerator(t_client client)
			: m_client(client)
		{
		}

		virtual void receive(std::string const& name)
		{
			m_client.receive_hero_name(name);
		}

	private:
		t_client m_client;
	};

	template <class t_client>
	class t_triggerable_event_name_enumerator : public t_editor_triggerable_event_name_enumeration_client
	{
	public:
		t_triggerable_event_name_enumerator(t_client client)
			: m_client(client)
		{
		}

		virtual void receive(std::string const& name)
		{
			m_client.receive_event_name(name);
		}

	private:
		t_client m_client;
	};

	template <class t_client>
	class t_object_script_variable_enumerator : public t_editor_script_variable_enumerator<t_client>,
												public t_editor_script_action_enumeration_client,
												public t_editor_script_expression_enumeration_client
	{
	public:
		t_object_script_variable_enumerator(t_client client)
			: t_editor_script_variable_enumerator<t_client>(client)
		{
		}

		virtual void receive(t_editor_script_action const& action, t_script_context context)
		{
			t_editor_script_crawler& visitor = *this;

			action.accept(visitor);
		}
		virtual void receive(t_editor_script_boolean_expression const& expression, t_script_context context)
		{
			t_editor_script_crawler& visitor = *this;

			expression.accept(visitor);
		}
		virtual void receive(t_editor_script_numeric_expression const& expression, t_script_context context)
		{
			t_editor_script_crawler& visitor = *this;

			expression.accept(visitor);
		}
	};

	template <class t_client>
	inline void enumerate_hero_names(t_hero_name_enumerator<t_client>& enumerator, t_editor_hero_holder const& holder)
	{
		holder.enumerate_hero_names(enumerator);
	}

	template <class t_client>
	inline void enumerate_triggerable_event_names(t_triggerable_event_name_enumerator<t_client>& enumerator,
	                                              t_editor_scriptable_object const&              object)
	{
		object.enumerate_triggerable_event_names(enumerator);
	}

	template <class t_client>
	inline void enumerate_script_variables(t_object_script_variable_enumerator<t_client>& enumerator,
	                                       t_editor_scriptable_object const&              object)
	{
		object.enumerate_script_actions(enumerator);
		object.enumerate_script_expressions(enumerator);
	}

	template <class t_event, class t_client>
	void enumerate_script_variables(std::vector<t_event> const& events, t_client client)
	{
		t_editor_script_variable_enumerator<t_client> enumerator(client);
		std::vector<t_event>::const_iterator const    end = events.end();

		for (std::vector<t_event>::const_iterator event = events.begin(); event != end; ++event)
			event->get_script().accept(enumerator);
	}

	template <class t_event>
	void read_events(t_editor_adventure_map::t_impl& impl, std::streambuf& stream, std::vector<t_event>& events)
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
		std::vector<t_event>::const_iterator const end = events.end();

		for (std::vector<t_event>::const_iterator event = events.begin(); event != end; ++event)
			client.receive_event_name(event->get_name());
	}
}

VA(0x00546530, 0x19f)
void t_editor_adventure_map::t_impl::add_player(t_player_color color)
{
	t_properties& properties = *m_properties;

	properties.m_players->insert(std::make_pair(color, t_internal_player_info(color)));
	properties.m_teams->push_back(t_editor_team(color));
}

VA(0x005466e0, 0x39b)
void t_editor_adventure_map::t_impl::initialize(int size, int num_levels)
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
	properties.m_has_custom_artifacts = false;
	properties.m_has_custom_heroes = false;
	properties.m_has_custom_skills = false;
	properties.m_has_custom_spells = false;
	properties.m_has_custom_loss_condition = false;
	properties.m_has_custom_victory_condition = false;
	properties.m_standard_victory_enabled = true;
	properties.m_is_multiplayer = false;
	properties.m_carryover_in_artifacts->set();
	properties.m_carryover_out_artifacts->reset();
	properties.m_artifact_importance->clear();
	properties.m_parchment_importance->clear();
	properties.m_scroll_importance->clear();
	m_obstacle_area.reset(t_obstacle_area(size, num_levels));
	m_previous_obstacle_area = m_obstacle_area;
}

VA(0x00546c70, 0x223)
void t_editor_adventure_map::t_impl::move_object_to_end(int id)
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

VA(0x00546ea0, 0x30e)
void t_editor_adventure_map::t_impl::on_adding_object(int id)
{
	t_editor_adv_object const& object = get_object(id);

	t_editor_abstract_playable_adv_object const* playable = dynamic_cast<t_editor_abstract_playable_adv_object const*>(&object);

	if (playable != 0 && playable->get_owner() != k_player_gray && playable->is_playable())
		get_player_info(playable->get_owner()).add_object(*playable);

	t_editor_hero_holder const* hero_holder = dynamic_cast<t_editor_hero_holder const*>(&object);

	if (hero_holder != 0)
		enumerate_hero_names(t_hero_name_enumerator<t_hero_name_inserter>(*this), *hero_holder);

	t_editor_town_base const* town = dynamic_cast<t_editor_town_base const*>(&object);

	if (town != 0 && !town->get_given_name().empty())
		m_names->m_town_names->insert(town->get_given_name());

	t_editor_scriptable_object const* scriptable = dynamic_cast<t_editor_scriptable_object const*>(&object);

	if (scriptable != 0)
	{
		enumerate_script_variables(t_object_script_variable_enumerator<t_script_variable_name_inserter>(*this), *scriptable);
		enumerate_triggerable_event_names(t_triggerable_event_name_enumerator<t_triggerable_event_name_inserter>(*this), *scriptable);
	}

	t_editor_deletion_marker const* marker = dynamic_cast<t_editor_deletion_marker const*>(&object);

	if (marker != 0 && !marker->get_marker_name().empty())
		m_names->m_deletion_marker_names->insert(marker->get_marker_name());
}

VA(0x005471f0, 0x322)
void t_editor_adventure_map::t_impl::on_removing_object(int id)
{
	t_editor_adv_object const& object = get_object(id);

	t_editor_deletion_marker const* marker = dynamic_cast<t_editor_deletion_marker const*>(&object);

	if (marker != 0 && !marker->get_marker_name().empty())
		m_names->m_deletion_marker_names->erase(marker->get_marker_name());

	t_editor_scriptable_object const* scriptable = dynamic_cast<t_editor_scriptable_object const*>(&object);

	if (scriptable != 0)
	{
		enumerate_triggerable_event_names(t_triggerable_event_name_enumerator<t_triggerable_event_name_eraser>(*this), *scriptable);
		enumerate_script_variables(t_object_script_variable_enumerator<t_script_variable_name_eraser>(*this), *scriptable);
	}

	t_editor_town_base const* town = dynamic_cast<t_editor_town_base const*>(&object);

	if (town != 0 && !town->get_given_name().empty())
		m_names->m_town_names->erase(town->get_given_name());

	t_editor_hero_holder const* hero_holder = dynamic_cast<t_editor_hero_holder const*>(&object);

	if (hero_holder != 0)
		enumerate_hero_names(t_hero_name_enumerator<t_hero_name_eraser>(*this), *hero_holder);

	t_editor_abstract_playable_adv_object const* playable = dynamic_cast<t_editor_abstract_playable_adv_object const*>(&object);

	if (playable != 0 && playable->get_owner() != k_player_gray && playable->is_playable())
		m_properties->m_players->find(playable->get_owner())->second.remove_object(*playable);
}

namespace
{
	// Chosen for the match, not proven: read_cut_scenes alone has the shape of such a helper.
	inline bool get_flag(std::streambuf& stream)
	{
		bool result;

		stream >> result;
		return result;
	}

	VA(0x00547540, 0xc)
	void handle_allowed_artifacts(t_artifact_type artifact, bool& is_allowed)
	{
		is_allowed = allowed_by_default(artifact);
	}
}

VA(0x00547550, 0x26a)
void t_editor_adventure_map::t_impl::read_allowed_heroes(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < 18)
	{
		properties.m_has_custom_heroes = false;
		return;
	}
	properties.m_has_custom_heroes = get<unsigned char>(stream) != 0;
	if (properties.m_has_custom_heroes)
	{
		if (!properties.m_allowed_heroes->read(stream))
			throw t_load_failure();
		if (properties.m_allowed_heroes->size() < get_hero_portrait_count())
		{
			properties.m_allowed_heroes->reserve(get_hero_portrait_count());
			while (properties.m_allowed_heroes->size() < get_hero_portrait_count())
				properties.m_allowed_heroes->push_back(hero_allowed_by_default(properties.m_allowed_heroes->size()));
		}
		else if (properties.m_allowed_heroes->size() > get_hero_portrait_count())
			throw t_load_failure();
	}
}

VA(0x005477e0, 0x33d)
void t_editor_adventure_map::t_impl::read_allowed_spells(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < 18)
	{
		properties.m_has_custom_spells = false;
		return;
	}
	properties.m_has_custom_spells = get<unsigned char>(stream) != 0;
	if (properties.m_has_custom_spells)
	{
		int            i;
		unsigned short bit_count = get<unsigned short>(stream);

		if (bit_count > properties.m_allowed_spells->size())
			throw t_load_failure();

		unsigned short               byte_count = (bit_count + 7) / 8;
		t_owned_array<unsigned char> buffer(new unsigned char[byte_count]);

		if (::read(stream, buffer.get(), byte_count) == 0)
			throw t_load_failure();
		for (i = 0; i < bit_count; i++)
			properties.m_allowed_spells->set(i, (buffer[i / 8] >> i % 8) & 1);
		for (; i < properties.m_allowed_spells->size(); i++)
			properties.m_allowed_spells->set(i, is_teachable(static_cast<t_spell>(i)));
	}
}

VA(0x00547b20, 0x142)
void t_editor_adventure_map::t_impl::read_ai_importance_maps(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < 23)
	{
		properties.m_artifact_importance->clear();
		properties.m_parchment_importance->clear();
		properties.m_scroll_importance->clear();
	}
	else if (!properties.m_artifact_importance->read(stream) || !properties.m_parchment_importance->read(stream)
	         || !properties.m_scroll_importance->read(stream))
		throw t_load_failure();
}

// The scenes had no place of their own in the file at first.
VA(0x00547c70, 0x20d)
void t_editor_adventure_map::t_impl::read_cut_scenes(std::streambuf& stream, int version)
{
	if (version < 21)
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
		throw t_load_failure();
	}
}

VA(0x00547e80, 0x332)
void t_editor_adventure_map::t_impl::read_players(std::streambuf& stream, int version)
{
	if (version < 7)
		return;

	t_player_map& players = *m_properties->m_players;
	int           count = get<unsigned char>(stream);

	if (count < 0 || count > k_max_players)
		throw t_load_failure();
	while (count > 0)
	{
		t_player_color color = static_cast<t_player_color>(get<unsigned char>(stream));

		if (color < 0 || color >= k_max_players)
			throw t_load_failure();

		t_player_map::iterator iterator = players.insert(std::make_pair(color, t_internal_player_info(color))).first;

		if (version >= 16)
		{
			t_internal_player_info& player = iterator->second;

			player.set_can_be_human(get<unsigned char>(stream) != 0);

			bool is_customized;

			stream >> is_customized;

			t_town_type_set alignments;

			if (!alignments.read(stream))
				throw t_load_failure();
			if (is_customized)
				player.set_alignments(alignments);
			else
				player.clear_custom_alignments();
		}
		count--;
	}
}

VA(0x005481c0, 0x1bf)
void t_editor_adventure_map::t_impl::read_player_data(std::streambuf& stream, int version)
{
	if (version < 16)
		return;

	t_player_map& players = *m_properties->m_players;
	int           count = players.size();

	while (count != 0)
	{
		t_player_color color = static_cast<t_player_color>(get<unsigned char>(stream));

		if (color < 0 || color >= k_max_players)
			throw t_load_failure();

		t_internal_player_info& player = players.find(color)->second;

		if (get<unsigned char>(stream))
			player.set_max_level(get<unsigned short>(stream));
		else
			player.clear_max_level();
		if (version < 23)
			player.set_ai_importance(k_ai_importance_normal);
		else
			player.set_ai_importance(static_cast<t_ai_importance>(get<unsigned char>(stream)));
		count--;
	}
}

VA(0x00548380, 0x22b)
void t_editor_adventure_map::t_impl::read_timed_events(std::streambuf& stream, int version)
{
	if (version < 9)
		return;

	t_timed_event_list& events = *m_properties->m_timed_events;

	events.resize(get<unsigned short>(stream));

	t_timed_event_list::iterator const end = events.end();

	for (t_timed_event_list::iterator event = events.begin(); event != end; ++event)
	{
		bool is_read;

		if (version < 11)
			is_read = read_old_timed_event(stream, *event);
		else
			is_read = event->read(stream);
		if (!is_read)
			throw t_load_failure();
	}
	enumerate_script_variables(events, t_script_variable_name_inserter(*this));
}

inline void t_editor_adventure_map::t_impl::read_continuous_events(std::streambuf& stream)
{
	read_events(*this, stream, *m_properties->m_continuous_events);
}

inline void t_editor_adventure_map::t_impl::read_triggerable_events(std::streambuf& stream)
{
	t_triggerable_event_list& events = *m_properties->m_triggerable_events;

	read_events(*this, stream, events);
	enumerate_event_names(events, t_triggerable_event_name_inserter(*this));
}

// Version 10 had one list for both kinds of events.
VA(0x005485b0, 0x4d4)
void t_editor_adventure_map::t_impl::read_script_events(std::streambuf& stream, int version)
{
	if (version < 10)
		return;
	if (version >= 11)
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

			if (event_version != 0)
				throw t_load_failure();

			std::string name;

			if (!read_string16(stream, name))
				throw t_load_failure();

			bool                                  is_continuous = get<unsigned char>(stream) != 0;
			std::auto_ptr<t_editor_script_action> script(read_script_action(stream));

			if (script.get() == 0)
				throw t_load_failure();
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

		t_properties const&             const_properties = properties;
		t_triggerable_event_list const& triggerable_events = *const_properties.m_triggerable_events;

		enumerate_script_variables(triggerable_events, t_script_variable_name_inserter(*this));
		enumerate_event_names(triggerable_events, t_triggerable_event_name_inserter(*this));
		enumerate_script_variables(*const_properties.m_continuous_events, t_script_variable_name_inserter(*this));
	}
}

VA(0x00548a90, 0x1a6)
void t_editor_adventure_map::t_impl::read_teams(std::streambuf& stream, int version)
{
	t_editor_team_list& teams = *m_properties->m_teams;

	if (version < 17)
	{
		t_editor_team_list new_teams; // each player alone

		for (t_player_color color = t_player_color(0); color < k_max_players; enum_incr(color))
			if (has_player(color))
				new_teams.push_back(t_editor_team(color));
		teams.swap(new_teams);
	}
	else if (!teams.read(stream))
		throw t_load_failure();
	if (!teams_are_valid())
		throw t_load_failure();
}

VA(0x00548c40, 0x154)
void t_editor_adventure_map::t_impl::read_conditions(std::streambuf& stream, int version)
{
	t_properties& properties = *m_properties;

	if (version < 20)
	{
		properties.m_has_custom_loss_condition = false;
		properties.m_has_custom_victory_condition = false;
	}
	else
	{
		properties.m_has_custom_loss_condition = get<unsigned char>(stream) != 0;
		if (properties.m_has_custom_loss_condition && !read_string16(stream, *properties.m_loss_condition))
			throw t_load_failure();
		properties.m_has_custom_victory_condition = get<unsigned char>(stream) != 0;
		if (properties.m_has_custom_victory_condition && !read_string16(stream, *properties.m_victory_condition))
			throw t_load_failure();
	}
}

VA(0x00548da0, 0x163)
void t_editor_adventure_map::t_impl::remove_player(t_player_color color)
{
	t_properties& properties = *m_properties;

	properties.m_players->erase(color);

	t_editor_team_list const& teams = *static_cast<t_properties const&>(properties).m_teams;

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
VA(0x00548f10, 0x144)
bool t_editor_adventure_map::t_impl::teams_are_valid() const
{
	t_player_color                     color;
	bool                               has_team[k_max_players];
	t_editor_team_list const&          teams = *m_properties->m_teams;
	t_editor_team_list::const_iterator team;

	memset(has_team, 0, sizeof(has_team));
	for (team = teams.begin(); team != teams.end(); ++team)
		for (color = t_player_color(0); color < k_max_players; enum_incr(color))
			if (team->test(color))
			{
				if (has_team[color] || !has_player(color))
					return false;
				has_team[color] = true;
			}
	for (color = t_player_color(0); color < k_max_players; enum_incr(color))
		if (has_player(color) && !has_team[color])
			return false;
	return true;
}

VA(0x00549060, 0x1db)
void t_editor_adventure_map::t_impl::write_allowed_spells(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_has_custom_spells);
	if (properties.m_has_custom_spells)
	{
		unsigned short bit_count = properties.m_allowed_spells->size();

		put<unsigned short>(stream, bit_count);

		unsigned short               byte_count = (bit_count + 7) / 8;
		t_owned_array<unsigned char> buffer(new unsigned char[byte_count]);

		memset(buffer.get(), 0, byte_count);
		for (int i = 0; i < bit_count; i++)
			if (properties.m_allowed_spells->test(i))
				buffer[i / 8] |= 1 << i % 8;
		if (::write(stream, buffer.get(), byte_count) == 0)
			throw t_streambuf_write_failure();
	}
}

VA(0x00549240, 0x133)
void t_editor_adventure_map::t_impl::write_cut_scenes(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	if (properties.m_prologue.get() != 0)
	{
		put<bool>(stream, true);
		if (!properties.m_prologue->write(stream))
			throw t_streambuf_write_failure();
	}
	else
		put<bool>(stream, false);
	if (properties.m_epilogue.get() != 0)
	{
		put<bool>(stream, true);
		if (!properties.m_epilogue->write(stream))
			throw t_streambuf_write_failure();
	}
	else
		put<bool>(stream, false);
}

VA(0x00549380, 0x157)
void t_editor_adventure_map::t_impl::write_players(std::streambuf& stream) const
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

VA(0x005494e0, 0x12d)
void t_editor_adventure_map::t_impl::write_player_data(std::streambuf& stream) const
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

VA(0x00549610, 0x169)
void t_editor_adventure_map::t_impl::write_conditions(std::streambuf& stream) const
{
	t_properties const& properties = *m_properties;

	put<unsigned char>(stream, properties.m_has_custom_loss_condition);
	if (properties.m_has_custom_loss_condition && !write_string16(stream, *properties.m_loss_condition))
		throw t_streambuf_write_failure();
	put<unsigned char>(stream, properties.m_has_custom_victory_condition);
	if (properties.m_has_custom_victory_condition && !write_string16(stream, *properties.m_victory_condition))
		throw t_streambuf_write_failure();
}

VA(0x00549780, 0x21)
bool t_editor_adventure_tile::is_blocked() const
{
	return m_blocking_object_count > 0 || get_rock_terrain_type() != k_rock_none || get_terrain() == k_terrain_water
	    || get_terrain() == k_terrain_swamp;
}
