#include "va.h"

#include "rock_terrain.h"

#include <stdlib.h>

#include <algorithm>
#include <map>
#include <vector>

#include "direction.h"
#include "editor_adv_object_subtype_getter.h"
#include "editor_adventure_map.h"
#include "editor_rock_terrain_wall.h"
#include "enum_operators.h"
#include "owned_ptr.h"
#include "static_vector.h"
#include "string_insensitive_compare.h"
#include "vector_set.h"

namespace
{
	// A wall is named after the sides on which the rock ends. An end piece has
	// both edges free that meet at its side (a side is a corner, see below).
	//
	// Evidence: LINK kept three functions of the sets of these numbers in this
	// object (0x61e660, 0x61eb40, 0x61eec0). For a set of int it would have kept
	// those of campaign_doc and map_renderer, which stand in front of it. So the
	// numbers have a type of their own. Its names are ours.
	enum t_wall_shape
	{
		k_wall_north_east,
		k_wall_south_east,
		k_wall_south_west,
		k_wall_north_west,
		k_wall_east,
		k_wall_east_end,
		k_wall_south,
		k_wall_south_end,
		k_wall_west,
		k_wall_west_end,
		k_wall_north,
		k_wall_north_end,
		k_wall_shape_count
	};

	int const k_rock_count = k_rock_terrain_type_count - k_rock_cave;

	// Each side has a bit for each end, in clockwise order.
	// Bits:  7 6   5 4   3 2   1 0
	// Side:   N     W     S     E
	//
	// On the screen a tile is a diamond that stands on a corner. So these four sides are its
	// corners, and the ends of a side are the two edges that meet there. The tiles NE, SE, SW and
	// NW lie behind the edges; N, E, S and W touch the tile at a corner only.
	//
	//               N
	//        NW    / \    NE        bit    7  6   5  4   3  2   1  0
	//             /   \             side   [ N ]  [ W ]  [ S ]  [ E ]
	//         W  < tile >  E        end    NE NW  NW SW  SW SE  SE NE
	//             \   /
	//        SW    \ /    SE
	//               S
	//
	// update_wall sets the bit of an end if the tile there has another kind of rock or none. If
	// both ends of a side are of the own kind, but the tile at the corner is not, the side gets
	// both bits. What lies outside of the map counts as the own kind.
	int const k_side_count = k_direction_count / 2;
	int const k_bits_per_side = 2;
	int const k_mask_bits = k_side_count * k_bits_per_side;
	int const k_mask_count = 1 << k_mask_bits;

	unsigned char const k_counter_clockwise_end = 1;
	unsigned char const k_clockwise_end = 2;
	unsigned char const k_whole_side = k_counter_clockwise_end | k_clockwise_end;

	struct t_mask_list
	{
		unsigned char const* masks;
		unsigned             count;
	};

	// The masks that each wall fits. An open edge sets its bit on both of its sides, so many of
	// these masks never come up. The others, with the tiles around that are different:
	//
	//   wall          mask           mask            mask
	//   north_east     81  NE         c3  N, E
	//   south_east     06  SE         0f  E, S        66  SE, NW
	//   south_west     18  SW         3c  S, W        99  SW, NE
	//   north_west     60  NW         f0  W, N
	//   east           03  E         east_end         87  NE, SE
	//   south          0c  S         south_end        1e  SE, SW
	//   west           30  W         west_end         78  SW, NW
	//   north          c0  N         north_end        e1  NW, NE
	//
	// N, E, S and W count only between two edges of the own kind. Every other mask that comes up,
	// such as one of three open edges, fits both southern walls (get_wall_masks).
	unsigned char const k_north_east_masks[] = {0x81, 0xc1, 0x42, 0x83, 0xc3};
	unsigned char const k_south_east_masks[] = {0x09, 0x06, 0x46, 0x26, 0x66, 0x0e, 0x07, 0x27, 0x0f};
	unsigned char const k_south_west_masks[] = {0x24, 0x18, 0x98, 0x38, 0x1c, 0x3c, 0x19, 0x99, 0x39};
	unsigned char const k_north_west_masks[] = {0x90, 0x60, 0xe0, 0x70, 0xf0};
	unsigned char const k_east_masks[] = {0x01, 0x02, 0x03};
	unsigned char const k_east_end_masks[] = {0x87};
	unsigned char const k_south_masks[] = {0x04, 0x08, 0x0c};
	unsigned char const k_south_end_masks[] = {0x1e};
	unsigned char const k_west_masks[] = {0x10, 0x20, 0x30};
	unsigned char const k_west_end_masks[] = {0x78};
	unsigned char const k_north_masks[] = {0x40, 0x80, 0xc0};
	unsigned char const k_north_end_masks[] = {0xe1};

	t_mask_list const k_masks[k_wall_shape_count] = {
		{k_north_east_masks, sizeof(k_north_east_masks)},
		{k_south_east_masks, sizeof(k_south_east_masks)},
		{k_south_west_masks, sizeof(k_south_west_masks)},
		{k_north_west_masks, sizeof(k_north_west_masks)},
		{k_east_masks, sizeof(k_east_masks)},
		{k_east_end_masks, sizeof(k_east_end_masks)},
		{k_south_masks, sizeof(k_south_masks)},
		{k_south_end_masks, sizeof(k_south_end_masks)},
		{k_west_masks, sizeof(k_west_masks)},
		{k_west_end_masks, sizeof(k_west_end_masks)},
		{k_north_masks, sizeof(k_north_masks)},
		{k_north_end_masks, sizeof(k_north_end_masks)},
	};

	struct t_model_list
	{
		char const* const* names;
		unsigned           count;
	};

	// The order of the models is significant both for the shapes of the walls and for
	// choosing a variation at random. The two southern edges have different numbers for stone.
	//
	// The number of a wall says on which side of the tile the rock ends. Those of the cavern:
	//
	//        07  06  05            .   11   .
	//        08      04           12        10
	//        01  02  03            .   09   .
	//
	//        one edge or corner       the ends
	//
	// For stone 01 is on the lower right and 03 on the lower left. The letters are the variations.
	char const* const k_cavern_05[] = {
		"Internal.Walls.Cavern.05",
		"Internal.Walls.Cavern.05a",
		"Internal.Walls.Cavern.05b",
		"Internal.Walls.Cavern.05c",
		"Internal.Walls.Cavern.05d",
	};
	char const* const k_cavern_03[] = {
		"Internal.Walls.Cavern.03",
		"Internal.Walls.Cavern.03a",
		"Internal.Walls.Cavern.03b",
		"Internal.Walls.Cavern.03c",
		"Internal.Walls.Cavern.03d",
	};
	char const* const k_cavern_01[] = {
		"Internal.Walls.Cavern.01",
		"Internal.Walls.Cavern.01a",
		"Internal.Walls.Cavern.01b",
		"Internal.Walls.Cavern.01c",
		"Internal.Walls.Cavern.01d",
	};
	char const* const k_cavern_07[] = {
		"Internal.Walls.Cavern.07",
		"Internal.Walls.Cavern.07a",
		"Internal.Walls.Cavern.07b",
		"Internal.Walls.Cavern.07c",
		"Internal.Walls.Cavern.07d",
	};
	char const* const k_cavern_04[] = {
		"Internal.Walls.Cavern.04",
		"Internal.Walls.Cavern.04a",
		"Internal.Walls.Cavern.04b",
		"Internal.Walls.Cavern.04c",
		"Internal.Walls.Cavern.04d",
	};
	char const* const k_cavern_10[] = {
		"Internal.Walls.Cavern.10",
		"Internal.Walls.Cavern.10a",
		"Internal.Walls.Cavern.10b",
	};
	char const* const k_cavern_02[] = {
		"Internal.Walls.Cavern.02",
		"Internal.Walls.Cavern.02a",
		"Internal.Walls.Cavern.02b",
		"Internal.Walls.Cavern.02c",
		"Internal.Walls.Cavern.02d",
	};
	char const* const k_cavern_09[] = {
		"Internal.Walls.Cavern.09",
		"Internal.Walls.Cavern.09a",
		"Internal.Walls.Cavern.09b",
	};
	char const* const k_cavern_08[] = {
		"Internal.Walls.Cavern.08",
		"Internal.Walls.Cavern.08a",
		"Internal.Walls.Cavern.08b",
		"Internal.Walls.Cavern.08c",
		"Internal.Walls.Cavern.08d",
	};
	char const* const k_cavern_12[] = {
		"Internal.Walls.Cavern.12",
		"Internal.Walls.Cavern.12a",
		"Internal.Walls.Cavern.12b",
	};
	char const* const k_cavern_06[] = {
		"Internal.Walls.Cavern.06",
		"Internal.Walls.Cavern.06a",
		"Internal.Walls.Cavern.06b",
		"Internal.Walls.Cavern.06c",
		"Internal.Walls.Cavern.06d",
	};
	char const* const k_cavern_11[] = {
		"Internal.Walls.Cavern.11",
		"Internal.Walls.Cavern.11a",
		"Internal.Walls.Cavern.11b",
	};

	char const* const k_stone_05[] = {
		"Internal.Walls.Stone.05",
		"Internal.Walls.Stone.05a",
		"Internal.Walls.Stone.05b",
		"Internal.Walls.Stone.05c",
		"Internal.Walls.Stone.05d",
	};
	char const* const k_stone_03[] = {
		"Internal.Walls.Stone.03",
		"Internal.Walls.Stone.03a",
		"Internal.Walls.Stone.03b",
		"Internal.Walls.Stone.03c",
	};
	char const* const k_stone_01[] = {
		"Internal.Walls.Stone.01",
		"Internal.Walls.Stone.01a",
		"Internal.Walls.Stone.01b",
		"Internal.Walls.Stone.01c",
		"Internal.Walls.Stone.01d",
	};
	char const* const k_stone_07[] = {
		"Internal.Walls.Stone.07",
		"Internal.Walls.Stone.07a",
		"Internal.Walls.Stone.07b",
		"Internal.Walls.Stone.07c",
		"Internal.Walls.Stone.07d",
	};
	char const* const k_stone_04[] = {
		"Internal.Walls.Stone.04",
		"Internal.Walls.Stone.04a",
		"Internal.Walls.Stone.04b",
		"Internal.Walls.Stone.04c",
		"Internal.Walls.Stone.04d",
	};
	char const* const k_stone_10[] = {
		"Internal.Walls.Stone.10",
		"Internal.Walls.Stone.10a",
		"Internal.Walls.Stone.10b",
	};
	char const* const k_stone_02[] = {
		"Internal.Walls.Stone.02",
		"Internal.Walls.Stone.02a",
		"Internal.Walls.Stone.02b",
	};
	char const* const k_stone_09[] = {
		"Internal.Walls.Stone.09",
		"Internal.Walls.Stone.09a",
		"Internal.Walls.Stone.09b",
	};
	char const* const k_stone_08[] = {
		"Internal.Walls.Stone.08",
		"Internal.Walls.Stone.08a",
		"Internal.Walls.Stone.08b",
		"Internal.Walls.Stone.08c",
		"Internal.Walls.Stone.08d",
	};
	char const* const k_stone_12[] = {
		"Internal.Walls.Stone.12",
		"Internal.Walls.Stone.12a",
		"Internal.Walls.Stone.12b",
	};
	char const* const k_stone_06[] = {
		"Internal.Walls.Stone.06",
		"Internal.Walls.Stone.06a",
		"Internal.Walls.Stone.06b",
		"Internal.Walls.Stone.06c",
		"Internal.Walls.Stone.06d",
	};
	char const* const k_stone_11[] = {
		"Internal.Walls.Stone.11",
		"Internal.Walls.Stone.11a",
		"Internal.Walls.Stone.11b",
	};

	t_model_list const k_cavern_models[k_wall_shape_count] = {
		{k_cavern_05, sizeof(k_cavern_05) / sizeof(k_cavern_05[0])},
		{k_cavern_03, sizeof(k_cavern_03) / sizeof(k_cavern_03[0])},
		{k_cavern_01, sizeof(k_cavern_01) / sizeof(k_cavern_01[0])},
		{k_cavern_07, sizeof(k_cavern_07) / sizeof(k_cavern_07[0])},
		{k_cavern_04, sizeof(k_cavern_04) / sizeof(k_cavern_04[0])},
		{k_cavern_10, sizeof(k_cavern_10) / sizeof(k_cavern_10[0])},
		{k_cavern_02, sizeof(k_cavern_02) / sizeof(k_cavern_02[0])},
		{k_cavern_09, sizeof(k_cavern_09) / sizeof(k_cavern_09[0])},
		{k_cavern_08, sizeof(k_cavern_08) / sizeof(k_cavern_08[0])},
		{k_cavern_12, sizeof(k_cavern_12) / sizeof(k_cavern_12[0])},
		{k_cavern_06, sizeof(k_cavern_06) / sizeof(k_cavern_06[0])},
		{k_cavern_11, sizeof(k_cavern_11) / sizeof(k_cavern_11[0])},
	};

	t_model_list const k_stone_models[k_wall_shape_count] = {
		{k_stone_05, sizeof(k_stone_05) / sizeof(k_stone_05[0])},
		{k_stone_01, sizeof(k_stone_01) / sizeof(k_stone_01[0])},
		{k_stone_03, sizeof(k_stone_03) / sizeof(k_stone_03[0])},
		{k_stone_07, sizeof(k_stone_07) / sizeof(k_stone_07[0])},
		{k_stone_04, sizeof(k_stone_04) / sizeof(k_stone_04[0])},
		{k_stone_10, sizeof(k_stone_10) / sizeof(k_stone_10[0])},
		{k_stone_02, sizeof(k_stone_02) / sizeof(k_stone_02[0])},
		{k_stone_09, sizeof(k_stone_09) / sizeof(k_stone_09[0])},
		{k_stone_08, sizeof(k_stone_08) / sizeof(k_stone_08[0])},
		{k_stone_12, sizeof(k_stone_12) / sizeof(k_stone_12[0])},
		{k_stone_06, sizeof(k_stone_06) / sizeof(k_stone_06[0])},
		{k_stone_11, sizeof(k_stone_11) / sizeof(k_stone_11[0])},
	};

	typedef t_vector_set<t_wall_shape> t_wall_choices;

	typedef t_static_vector<t_wall_choices, k_mask_count> t_wall_masks;

	bool has_diagonal_gap(unsigned char mask)
	{
		// Examine each adjacent pair for the same exposed end (01 01 or 10 10).
		for (int i = 0; i < k_side_count; ++i)
		{
			if ((mask & 0xf0) == 0x50 || (mask & 0xf0) == 0xa0)
				return true;

			unsigned old_mask = mask;

			mask = static_cast<unsigned char>((old_mask >> k_bits_per_side)
			                                  | (old_mask << (k_mask_bits - k_bits_per_side)));
		}
		return false;
	}

	void fill_masks(t_wall_masks& masks)
	{
		for (t_wall_shape shape = k_wall_north_east; shape < k_wall_shape_count; enum_incr(shape))
		{
			t_mask_list const& list = k_masks[shape];

			for (unsigned i = 0; i < list.count; ++i)
			{
				unsigned char mask = list.masks[i];

				masks[mask].insert(shape);
			}
		}
	}

	VA(0x0061c670, 0x299)
	t_wall_masks const& get_wall_masks()
	{
		static t_owned_ptr<t_wall_masks> wall_mask_table;

		if (!wall_mask_table.get())
		{
			t_owned_ptr<t_wall_masks> result(new t_wall_masks);

			fill_masks(*result);

			for (int mask = 1; mask < k_mask_count; ++mask)
			{
				t_wall_choices& choices = (*result)[mask];

				if (choices.empty() && !has_diagonal_gap(static_cast<unsigned char>(mask)))
				{
					// The same two shapes serve both cave and stone walls.
					choices.reserve(2);
					choices.insert(k_wall_south_east);
					choices.insert(k_wall_south_west);
				}
			}
			wall_mask_table.swap(result);
		}
		return *wall_mask_table;
	}

	// Evidence: its variables stand behind those of all units (0x85a6e0), where LINK puts the ones
	// of inline functions. So do those of get_model_names.
	inline t_wall_choices const& get_wall_choices(unsigned char mask)
	{
		static t_wall_masks const& masks = get_wall_masks();

		return masks[mask];
	}

	// Evidence: the vector constructor for an array of names is shared at
	// 0x61ea20. A typedef replaces it with a different default constructor.
	class t_model_names : public std::vector<char const*>
	{
	};

	struct t_shape_models
	{
		t_model_names names[k_wall_shape_count];
	};

	typedef t_static_vector<t_shape_models, k_rock_count> t_wall_models;

	struct t_model_lists
	{
		t_model_lists()
		{
			m_lists[0] = k_cavern_models;
			m_lists[1] = k_stone_models;
		}

		t_model_list const* m_lists[k_rock_count];
	};

	VA(0x0061c930, 0x202)
	t_wall_models const& get_wall_models()
	{
		static t_owned_ptr<t_wall_models> models;

		if (!models.get())
		{
			static t_model_lists const lists;
			t_owned_ptr<t_wall_models> result(new t_wall_models);

			for (t_rock_terrain_type type = k_rock_cave; type < k_rock_terrain_type_count; enum_incr(type))
			{
				int index = type - k_rock_cave;

				for (int shape = 0; shape < k_wall_shape_count; ++shape)
				{
					t_model_list const& list = lists.m_lists[index][shape];
					t_model_names& names = (*result)[index].names[shape];

					names.resize(list.count);
					std::copy(list.names, list.names + list.count, names.begin());
				}
			}
			models.swap(result);
		}
		return *models;
	}

	inline t_model_names const& get_model_names(t_rock_terrain_type type, t_wall_shape shape)
	{
		static t_wall_models const& models = get_wall_models();
		t_shape_models const& shapes = models[type - k_rock_cave];

		return shapes.names[shape];
	}

	struct t_wall_info
	{
		t_wall_info(t_rock_terrain_type type, t_wall_shape shape)
			: m_type(type), m_shape(shape)
		{
		}

		t_rock_terrain_type m_type;
		t_wall_shape        m_shape;
	};

	// Evidence: get_wall_map at 0x61cb70 calls the tree constructor at
	// 0x61d980. A map typedef expands it in the caller.
	class t_wall_map : public std::map<std::string, t_wall_info, t_string_insensitive_less>
	{
	};

	VA(0x0061cb70, 0x235)
	t_wall_map const& get_wall_map()
	{
		static t_owned_ptr<t_wall_map> map;

		if (!map.get())
		{
			t_owned_ptr<t_wall_map> result(new t_wall_map);

			for (t_rock_terrain_type type = k_rock_cave; type < k_rock_terrain_type_count; enum_incr(type))
			{
				for (t_wall_shape shape = k_wall_north_east; shape < k_wall_shape_count; enum_incr(shape))
				{
					t_model_names const& names = get_model_names(type, shape);
					t_model_names::const_iterator end = names.end();

					for (t_model_names::const_iterator it = names.begin(); it != end; ++it)
						result->insert(std::make_pair(*it, t_wall_info(type, shape)));
				}
			}
			map.swap(result);
		}
		return *map;
	}

	VA(0x0061cdd0, 0x74)
	t_wall_info const& get_wall_info(std::string const& name)
	{
		static t_wall_map const& k_walls = get_wall_map();

		return k_walls.find(name)->second;
	}

	bool is_valid_wall(t_editor_rock_terrain_wall const& wall, t_rock_terrain_type type, unsigned char mask)
	{
		t_wall_info const& info = get_wall_info(wall.get_model_name());

		if (info.m_type != type)
			return false;

		t_wall_choices const& choices = get_wall_choices(mask);

		return choices.find(info.m_shape) != choices.end();
	}

	VA(0x0061ce50, 0x1ab)
	std::auto_ptr<t_editor_adv_object> create_wall(t_rock_terrain_type type, unsigned char mask)
	{
		t_wall_choices const& choices = get_wall_choices(mask);
		t_wall_shape shape = choices.begin()[rand() % choices.size()];
		t_model_names const& names = get_model_names(type, shape);
		std::string name = names.begin()[rand() % names.size()];

		return std::auto_ptr<t_editor_adv_object>(new t_editor_rock_terrain_wall(name));
	}

	class t_rock_terrain_updater
	{
	public:
		t_rock_terrain_updater(t_editor_adventure_map& map, t_level_map_point_2d const& point)
			: m_map(map), m_point(point), m_added_id(k_no_object), m_removed_id(k_no_object),
			  m_tile(static_cast<t_editor_adventure_map const&>(map).get_tile(point)), m_type(m_tile.get_rock_terrain_type())
		{
		}

		bool update()
		{
			if (m_type == k_rock_none)
				return clear_wall();
			return update_wall();
		}
		int get_added_id() const
		{
			return m_added_id;
		}
		int get_removed_id() const
		{
			return m_removed_id;
		}

	private:
		t_editor_adventure_map const& get_map() const
		{
			return m_map;
		}

		t_rock_terrain_type get_type() const
		{
			return m_type;
		}

		t_rock_terrain_type get_neighbor_type(t_direction direction) const
		{
			t_map_point_2d point(m_point + get_direction_offset(direction));

			if (!m_map.is_valid(point))
				return m_type;
			return get_map().get_tile(t_level_map_point_2d(point, m_point.level)).get_rock_terrain_type();
		}

		int find_wall() const
		{
			int count = m_tile.get_intersecting_object_count();

			for (int i = 0; i < count; ++i)
			{
				int id = m_tile.get_intersecting_object_id(i);
				t_editor_rock_terrain_wall const* wall =
					get_subtype<t_editor_rock_terrain_wall>(get_map().get_editor_object(id));

				if (wall)
					return id;
			}
			return k_no_object;
		}

		void add_side(unsigned char open_ends)
		{
			m_mask |= open_ends << m_shift;
		}

		void next_side()
		{
			m_shift += k_bits_per_side;
		}

		bool update_wall();
		bool clear_wall();

		t_editor_adventure_map&          m_map;
		t_level_map_point_2d const&       m_point;
		int                              m_added_id;
		int                              m_removed_id;
		t_abstract_adventure_tile const&  m_tile;
		t_rock_terrain_type               m_type;
		unsigned char                    m_mask;
		int                              m_shift;
	};

	// Look for the wall before choosing a model. A wall of any shape
	// that fits the new mask can stay, without drawing another random number.
	//
	// Evidence: the end of the list is tested inside of the search, and the wall is made there. The
	// flag of the transition is read once, in front of the removal, so the second branch does not
	// call clear_wall, which reads it behind.
	VA(0x0061d0d0, 0x5f9)
	bool t_rock_terrain_updater::update_wall()
	{
		m_mask = 0;
		m_shift = 0;

		// One pair of bits per side, starting on the east. An open edge exposes
		// its end of the side. An open tile across the corner, between two edges
		// of the own kind, exposes the whole side.
		for (t_direction direction = k_direction_east; direction < k_direction_count;)
		{
			if (get_neighbor_type(counter_clockwise(direction, 1)) != get_type())
			{
				if (get_neighbor_type(clockwise(direction, 1)) != get_type())
					add_side(k_whole_side);
				else
					add_side(k_counter_clockwise_end);
			}
			else if (get_neighbor_type(clockwise(direction, 1)) != get_type())
				add_side(k_clockwise_end);
			else if (get_neighbor_type(direction) != get_type())
				add_side(k_whole_side);

			enum_incr(direction, 2);
			next_side();
		}

		bool transition = m_tile.has_rock_terrain_transition();

		if (m_mask)
		{
			std::auto_ptr<t_editor_adv_object> object;
			int count = m_tile.get_intersecting_object_count();

			for (int i = 0; true; ++i)
			{
				if (i >= count)
				{
					object = create_wall(m_type, m_mask);
					break;
				}

				int id = m_tile.get_intersecting_object_id(i);
				t_editor_rock_terrain_wall const* wall =
					get_subtype<t_editor_rock_terrain_wall>(get_map().get_editor_object(id));

				if (wall)
				{
					if (!is_valid_wall(*wall, m_type, m_mask))
					{
						m_removed_id = id;
						object = create_wall(m_type, m_mask);
					}
					break;
				}
			}

			if (m_removed_id != k_no_object)
				m_map.remove_object(m_removed_id);
			if (object.get())
				m_added_id = m_map.place_object(object, m_point);

			bool changed;

			if (!transition)
			{
				m_map.get_tile(m_point).set_rock_terrain_transition(true);
				changed = true;
			}
			else
				changed = false;
			return changed;
		}
		else
		{
			m_removed_id = find_wall();
			if (m_removed_id != k_no_object)
				m_map.remove_object(m_removed_id);

			if (transition)
			{
				m_map.get_tile(m_point).set_rock_terrain_transition(false);
				return true;
			}
		}
		return false;
	}

	VA(0x0061d710, 0x11e)
	bool t_rock_terrain_updater::clear_wall()
	{
		m_removed_id = find_wall();
		if (m_removed_id != k_no_object)
			m_map.remove_object(m_removed_id);

		if (m_tile.has_rock_terrain_transition())
		{
			m_map.get_tile(m_point).set_rock_terrain_transition(false);
			return true;
		}
		return false;
	}
}

VA(0x0061d830, 0x70)
bool update_rock_terrain(t_editor_adventure_map& map, t_level_map_point_2d const& point, int& added_id, int& removed_id)
{
	t_rock_terrain_updater updater(map, point);
	bool changed = updater.update();

	added_id = updater.get_added_id();
	removed_id = updater.get_removed_id();
	return changed;
}
