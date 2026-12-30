#include "precompiled.h"

#include "objects.h"

#include <fstream>
#include <stdexcept>
#include <utility>

#include "adv_object_palette_metagroup.h"
#include "creature_traits.h"
#include "document.h"
#include "editor_army.h"
#include "editor_army_stack.h"
#include "editor_army_stack_visitor.h"
#include "editor_army_troops.h"
#include "editor_creature_stack.h"
#include "editor_hero.h"
#include "editor_ownable_adv_object.h"
#include "elevation.h"
#include "footprint.h"
#include "hero_class_properties.h"
#include "map_renderer.h"
#include "mini_map_renderer.h"
#include "paint.h"
#include "platform/file.h"

namespace
{
	class t_army_stack_alignment_getter : public t_editor_army_stack_visitor
	{
	public:
		virtual void visit(t_editor_creature_stack const& stack);
		virtual void visit(t_editor_hero const& hero);

		t_town_type get_alignment(t_editor_army_stack const& stack)
		{
			stack.accept(*this);
			return m_alignment;
		}

	private:
		t_town_type m_alignment = k_town_none;
	};

	void t_army_stack_alignment_getter::visit(t_editor_creature_stack const& stack)
	{
		m_alignment = get_traits(stack.get_creature_type()).alignment;
	}

	void t_army_stack_alignment_getter::visit(t_editor_hero const& hero)
	{
		if (hero.get_class() != k_hero_class_none)
			m_alignment = ::get_alignment(hero.get_class());
		else
			m_alignment = k_town_none;
	}

	// An army of sea creatures needs no boat. Otherwise the first stack
	// with a known alignment chooses the boat.
	void put_in_boat(t_editor_army& army)
	{
		if (army.get_boat_type() != k_town_none)
			return;
		t_editor_army_troops const& troops = army.get_troops();
		i32 i;

		for (i = 0; true; ++i)
		{
			if (i >= t_editor_army_troops::k_stack_count)
				return;
			t_editor_army_stack const* stack = troops.get_stack(i);

			if (stack != NULL)
			{
				t_editor_creature_stack const* creatures = dynamic_cast<t_editor_creature_stack const*>(stack);

				if (creatures == NULL || !is_sea_creature(creatures->get_creature_type()))
					break;
			}
		}
		t_army_stack_alignment_getter getter;

		for (i = 0; i < t_editor_army_troops::k_stack_count; ++i)
		{
			t_editor_army_stack const* stack = troops.get_stack(i);

			if (stack != NULL)
			{
				t_town_type alignment = getter.get_alignment(*stack);

				if (alignment != k_town_none)
				{
					army.set_boat_type(alignment);
					break;
				}
			}
		}
	}

	// An empty boat stays a boat when it is moved onto land.
	inline void take_out_of_boat(t_editor_army& army)
	{
		if (army.get_boat_type() != k_town_none)
		{
			t_editor_army_troops const& troops = army.get_troops();

			for (i32 i = 0; i < t_editor_army_troops::k_stack_count; ++i)
			{
				if (troops.get_stack(i) != NULL)
				{
					army.set_boat_type(k_town_none);
					break;
				}
			}
		}
	}

	class t_float_object
	{
	public:
		t_float_object(t_editor_adventure_map& map, i32 id)
			: m_map(map), m_id(id)
		{
			m_map.float_object(id);
		}
		~t_float_object();

	private:
		t_editor_adventure_map& m_map;
		i32                     m_id;
	};

	inline bool is_on_water(t_editor_adventure_map const& map, t_level_map_point_2d const& point)
	{
		return map.get_tile(point).get_terrain() == k_terrain_water;
	}

	void update_boat(t_editor_adventure_map& map, i32 id)
	{
		t_editor_adventure_map const& source = map;
		t_editor_adv_object const& object = source.get_editor_object(id);
		t_editor_army const* army = dynamic_cast<t_editor_army const*>(&object);

		if (army != NULL)
		{
			bool in_boat = army->get_boat_type() != k_town_none;
			t_level_map_point_2d pos = map.get_object_pos(id);
			bool water = is_on_water(map, pos);

			if (in_boat != water)
			{
				t_editor_adv_object& editable = map.get_editor_object(id);
				t_editor_army* changed = dynamic_cast<t_editor_army*>(&editable);
				t_float_object lifted(map, id);

				if (water)
					put_in_boat(*changed);
				else
					take_out_of_boat(*changed);
			}
		}
	}

	t_float_object::~t_float_object()
	{
		try
		{
			m_map.sink_object(m_id);
		}
		catch (...)
		{
		}
	}

	inline t_editor_abstract_playable_adv_object const* get_playable(t_editor_adv_object const* object)
	{
		t_editor_abstract_playable_adv_object const* playable =
			dynamic_cast<t_editor_abstract_playable_adv_object const*>(object);

		return playable != NULL && playable->is_playable() ? playable : NULL;
	}

	inline void add_player(t_editor_adventure_map& map, t_player_color color)
	{
		if (color != k_player_gray && !map.is_player_present(color))
			map.add_player(color);
	}

	inline void remove_player(t_editor_adventure_map& map, t_player_color color)
	{
		t_editor_adventure_map const& source = map;

		if (color != k_player_gray && !source.get_player_info(color).has_objects())
			map.remove_player(color);
	}

}

namespace editor
{
	i32 place_map_object(t_editor_adventure_map& map, std::unique_ptr<t_editor_adv_object> object,
	                     t_level_map_point_2d const& pos)
	{
		t_editor_army* army = dynamic_cast<t_editor_army*>(object.get());

		if (army != NULL)
		{
			if (is_on_water(map, pos))
				put_in_boat(*army);
			else
				take_out_of_boat(*army);
		}
		t_editor_abstract_playable_adv_object const* playable = get_playable(object.get());

		if (playable != NULL)
			add_player(map, playable->get_owner());
		return map.place_object(std::move(object), pos);
	}

	bool load_palettes(t_adv_object_palette_metagroup& palettes)
	{
		for (auto path : { "Data/current.aop", "Data/default.aop" })
		{
			std::ifstream file(platform::file_to_read(path), std::ios::binary);

			if (file && palettes.read(*file.rdbuf()))
				return true;
		}
		return false;
	}

	std::unique_ptr<t_editor_adv_object> copy_object(t_editor_adv_object const& source)
	{
		auto copy = source.clone();
		auto* object = dynamic_cast<t_editor_adv_object*>(copy.get());

		if (!object)
			throw std::logic_error("The copy is not an editor object.");
		copy.release();
		return std::unique_ptr<t_editor_adv_object>(object);
	}

	void set_owner(t_editor_adv_object& object, t_player_color color)
	{
		if (auto* ownable = dynamic_cast<t_editor_ownable_adv_object*>(&object))
			if (ownable->get_owner() != color)
				ownable->set_owner(color);
	}

	bool can_place(t_editor_adventure_map const& map, t_editor_adv_object const& object, t_level_map_point_2d const& pos)
	{
		if (pos.level < 0 || pos.level >= map.get_num_levels())
			return false;
		t_footprint const& footprint = object.get_footprint();
		bool blocks = footprint.are_any_cells_impassable();
		t_map_point_2d size = footprint.get_size();
		t_map_point_2d cell;
		bool overlaps = false;

		for (cell.column = 0; cell.column < size.column; ++cell.column)
		{
			for (cell.row = 0; cell.row < size.row; ++cell.row)
			{
				t_level_map_point_2d point(pos + cell, pos.level);

				if (!map.is_valid(point))
					continue;
				overlaps = true;
				if (map.get_const_tile(point).get_rock_terrain_type() != k_rock_none
				    && (!blocks || footprint.is_cell_impassable(cell)))
					return false;
			}
		}
		return overlaps;
	}

	i32 place_object(t_document& document, std::unique_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos)
	{
		auto& map = document.map();

		if (!object)
			return -1;
		auto heights = ground_for(map, *object, pos);

		document.remember();
		auto changes = apply_ground(map, pos.level, heights);
		i32 id = place_map_object(map, std::move(object), pos);

		if (changes.tiles.empty())
			t_map_renderer::on_adv_object_placed(map, id);
		else
			t_map_renderer::on_adv_object_placed(map, id, pos.level, changes.tiles, changes.objects);
		t_mini_map_renderer::on_adv_object_placed(map, id);
		t_mini_map_renderer::on_terrain_changed(map, pos.level, changes.tiles);
		return id;
	}

	bool move_object(t_document& document, i32 id, t_level_map_point_2d const& pos)
	{
		auto& map = document.map();
		auto const& object = std::as_const(map).get_editor_object(id);

		if (is_system_object(map, id) || pos == map.get_object_pos(id) || !can_place(map, object, pos))
			return false;
		auto heights = ground_for(map, object, pos, id);

		document.remember();
		t_map_renderer::on_moving_adv_object(map, id);
		t_mini_map_renderer::on_moving_adv_object(map, id);
		auto changes = apply_ground(map, pos.level, heights);

		map.move_object(id, pos);
		update_boat(map, id);
		if (changes.tiles.empty())
			t_map_renderer::on_adv_object_moved(map, id);
		else
			t_map_renderer::on_adv_object_moved(map, id, pos.level, changes.tiles, changes.objects);
		t_mini_map_renderer::on_adv_object_moved(map, id);
		t_mini_map_renderer::on_terrain_changed(map, pos.level, changes.tiles);
		return true;
	}

	void replace_object(t_document& document, i32 id, std::unique_ptr<t_editor_adv_object> object)
	{
		auto& map = document.map();

		document.remember();
		t_map_renderer::on_moving_adv_object(map, id);
		t_mini_map_renderer::on_moving_adv_object(map, id);
		if (auto* playable = get_playable(object.get()))
			add_player(map, playable->get_owner());
		auto old = map.replace_object(id, std::move(object));

		if (auto* playable = get_playable(old.get()))
			remove_player(map, playable->get_owner());
		t_map_renderer::on_adv_object_moved(map, id);
		t_mini_map_renderer::on_adv_object_moved(map, id);
	}

	std::unique_ptr<t_editor_adv_object> take_object(t_editor_adventure_map& map, i32 id)
	{
		auto object = map.remove_object(id);
		auto const& previous = map.get_recorded_obstacles();

		if (previous.find(id) != previous.end())
		{
			auto remaining = previous;

			remaining.erase(id);
			map.record_obstacles(remaining);
		}

		if (auto* playable = get_playable(object.get()))
			remove_player(map, playable->get_owner());
		return object;
	}
}
