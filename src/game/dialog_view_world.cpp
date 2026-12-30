#include "precompiled.h"

#include "dialog_view_world.h"

#include "adv_object_icon_type.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_object.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_cache.h"
#include "bitmap_layer_cache_window.h"
#include "button.h"
#include "button_cache.h"
#include "button_group.h"
#include "convert_16_bit.h"
#include "dib_section.h"
#include "enum_operators.h"
#include "external_string.h"
#include "footprint.h"
#include "handler.h"
#include "interface_help.h"
#include "key_code.h"
#include "main_window.h"
#include "map_level.h"
#include "mini_map_renderer.h"
#include "mouse_event.h"
#include "paint_surface.h"
#include "player.h"
#include "player_color.h"
#include "scaled_adventure_map_drawer.h"
#include "shared_ptr.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "tile_height.h"
#include "tile_size.h"
#include "toggle_button.h"

#include <algorithm>
#include <cassert>
#include <vector>

namespace
{
	int const k_icon_type_count = k_adv_object_icon_wood + 1;

	DATA_AT(0x00aba3a8)
	t_bitmap_group_cache g_layout_cache("dialog.view_world");
	DATA_AT(0x00aba3a0)
	t_bitmap_group_cache g_zoom_button_cache("button.magnify");

	enum t_icon_layer_id
	{
		k_icon_layer_army,
		k_icon_layer_artifacts,
		k_icon_layer_blue,
		k_icon_layer_crystal,
		k_icon_layer_dwellings,
		k_icon_layer_gems,
		k_icon_layer_gold,
		k_icon_layer_green,
		k_icon_layer_grey,
		k_icon_layer_mercury,
		k_icon_layer_orange,
		k_icon_layer_ore,
		k_icon_layer_purple,
		k_icon_layer_random,
		k_icon_layer_red,
		k_icon_layer_subterranean_gates,
		k_icon_layer_sulfur,
		k_icon_layer_teal,
		k_icon_layer_teleporters,
		k_icon_layer_town,
		k_icon_layer_wood,
		k_icon_layer_count
	};

	VA(0x006fd070, 0xa24)
	t_abstract_cache<t_bitmap_layer>& get_cache(t_icon_layer_id layer_id)
	{
		assert(layer_id >= 0 && layer_id < k_icon_layer_count);

		DATA_AT(0x00aba390)
		static t_bitmap_group_cache group("icons.view_world");
		DATA_AT(0x00aba290)
		static t_bitmap_layer_cache caches[k_icon_layer_count] = {
			t_bitmap_layer_cache(group, "army"),
			t_bitmap_layer_cache(group, "artifacts"),
			t_bitmap_layer_cache(group, "blue"),
			t_bitmap_layer_cache(group, "crystal"),
			t_bitmap_layer_cache(group, "dwellings"),
			t_bitmap_layer_cache(group, "gems"),
			t_bitmap_layer_cache(group, "gold"),
			t_bitmap_layer_cache(group, "green"),
			t_bitmap_layer_cache(group, "grey"),
			t_bitmap_layer_cache(group, "mercury"),
			t_bitmap_layer_cache(group, "orange"),
			t_bitmap_layer_cache(group, "ore"),
			t_bitmap_layer_cache(group, "purple"),
			t_bitmap_layer_cache(group, "random"),
			t_bitmap_layer_cache(group, "red"),
			t_bitmap_layer_cache(group, "subterranean_gates"),
			t_bitmap_layer_cache(group, "sulfur"),
			t_bitmap_layer_cache(group, "teal"),
			t_bitmap_layer_cache(group, "teleporters"),
			t_bitmap_layer_cache(group, "town"),
			t_bitmap_layer_cache(group, "wood"),
		};

		return caches[layer_id];
	}

	class t_simple_icon_window : public t_bitmap_layer_cache_window
	{
	public:
		t_simple_icon_window(t_screen_point const& point, t_window* parent, t_icon_layer_id layer_id, t_player_color color);
	}; // SIZE(t_simple_icon_window, 0xd0)

	// Evidence: an ordinary function in the debug build. It is expanded everywhere.
	t_simple_icon_window::t_simple_icon_window(t_screen_point const& point, t_window* parent, t_icon_layer_id layer_id,
	                                           t_player_color color)
		: t_bitmap_layer_cache_window(get_cache(layer_id).get(), point, parent, true)
	{
	}

	// An icon before a flag in the color of the player who owns the object.
	class t_flagged_icon_window : public t_window
	{
	public:
		t_flagged_icon_window(t_screen_point const& point, t_window* parent, t_icon_layer_id layer_id, t_player_color color);

	private:
		static t_icon_layer_id get_flag_layer_id(t_player_color color);
	}; // SIZE(t_flagged_icon_window, 0xc4)

	VA(0x006fdc30, 0x25a)
	t_flagged_icon_window::t_flagged_icon_window(t_screen_point const& point, t_window* parent, t_icon_layer_id layer_id,
	                                             t_player_color color)
		: t_window(k_invisible, parent)
	{
		t_icon_layer_id              flag_layer_id = get_flag_layer_id(color);
		t_cached_ptr<t_bitmap_layer> flag_layer = get_cache(flag_layer_id).get();
		t_cached_ptr<t_bitmap_layer> icon_layer = get_cache(layer_id).get();
		t_screen_rect                rect = get_extent(flag_layer->get_rect(), icon_layer->get_rect());

		init(rect + point);
		new t_simple_icon_window(t_screen_point(0, 0), this, flag_layer_id, k_player_none);
		new t_simple_icon_window(t_screen_point(0, 0), this, layer_id, k_player_none);
	}

	t_icon_layer_id t_flagged_icon_window::get_flag_layer_id(t_player_color color)
	{
		assert(color >= 0 && color < k_player_color_count);

		DATA_AT(0x00987af0)
		static t_icon_layer_id const flag_layer_ids[k_player_color_count] = {
			k_icon_layer_red,    k_icon_layer_blue, k_icon_layer_green, k_icon_layer_orange,
			k_icon_layer_purple, k_icon_layer_teal, k_icon_layer_grey,
		};

		return flag_layer_ids[color];
	}

	class t_abstract_icon_window_factory
	{
	public:
		virtual t_counted_ptr<t_window> create(t_screen_point const& point, t_window* parent, t_player_color color) const = 0;

	protected:
		~t_abstract_icon_window_factory()
		{
		}
	};

	template <class t_icon_window>
	class t_icon_window_factory : public t_abstract_icon_window_factory
	{
	public:
		t_icon_window_factory(t_icon_layer_id layer_id);

		virtual t_counted_ptr<t_window> create(t_screen_point const& point, t_window* parent, t_player_color color) const;

	private:
		t_icon_layer_id m_layer_id;
	};

	template <class t_icon_window>
	t_icon_window_factory<t_icon_window>::t_icon_window_factory(t_icon_layer_id layer_id)
		: m_layer_id(layer_id)
	{
		assert(layer_id >= 0 && layer_id < k_icon_layer_count);
	}

	template <class t_icon_window>
	t_counted_ptr<t_window> t_icon_window_factory<t_icon_window>::create(t_screen_point const& point, t_window* parent,
	                                                                     t_player_color color) const
	{
		return new t_icon_window(point, parent, m_layer_id, color);
	}

	typedef t_abstract_icon_window_factory const* const t_icon_window_factory_ptr_table[k_icon_type_count];

	// How the icon of each kind of object is made, in the order of the kinds, which is the
	// alphabet. What a player can own (mines, the sawmill, dwellings, armies, towns) gets its
	// picture before a flag in the colour of the owner; resources, artifacts, gates and
	// teleporters get the picture alone. A mine has the picture of its resource: the lab that
	// of mercury, the sawmill that of wood.
	VA(0x006fde90, 0x36a)
	t_icon_window_factory_ptr_table& get_icon_window_factory_ptr_table()
	{
		DATA_AT(0x00aba280)
		static t_icon_window_factory<t_flagged_icon_window> const k_alchemists_lab_factory(k_icon_layer_mercury);
		DATA_AT(0x00aba278)
		static t_icon_window_factory<t_flagged_icon_window> const k_army_factory(k_icon_layer_army);
		DATA_AT(0x00aba270)
		static t_icon_window_factory<t_simple_icon_window> const  k_artifact_factory(k_icon_layer_artifacts);
		DATA_AT(0x00aba268)
		static t_icon_window_factory<t_flagged_icon_window> const k_creature_dwelling_factory(k_icon_layer_dwellings);
		DATA_AT(0x00aba260)
		static t_icon_window_factory<t_simple_icon_window> const  k_crystal_factory(k_icon_layer_crystal);
		DATA_AT(0x00aba258)
		static t_icon_window_factory<t_flagged_icon_window> const k_crystal_mine_factory(k_icon_layer_crystal);
		DATA_AT(0x00aba250)
		static t_icon_window_factory<t_flagged_icon_window> const k_gem_mine_factory(k_icon_layer_gems);
		DATA_AT(0x00aba248)
		static t_icon_window_factory<t_simple_icon_window> const  k_gems_factory(k_icon_layer_gems);
		DATA_AT(0x00aba238)
		static t_icon_window_factory<t_simple_icon_window> const  k_gold_factory(k_icon_layer_gold);
		DATA_AT(0x00aba230)
		static t_icon_window_factory<t_flagged_icon_window> const k_gold_mine_factory(k_icon_layer_gold);
		DATA_AT(0x00aba228)
		static t_icon_window_factory<t_simple_icon_window> const  k_mercury_factory(k_icon_layer_mercury);
		DATA_AT(0x00aba220)
		static t_icon_window_factory<t_simple_icon_window> const  k_ore_factory(k_icon_layer_ore);
		DATA_AT(0x00aba218)
		static t_icon_window_factory<t_flagged_icon_window> const k_ore_pit_factory(k_icon_layer_ore);
		DATA_AT(0x00aba210)
		static t_icon_window_factory<t_flagged_icon_window> const k_sawmill_factory(k_icon_layer_wood);
		DATA_AT(0x00aba208)
		static t_icon_window_factory<t_simple_icon_window> const  k_subterranean_gate_factory(k_icon_layer_subterranean_gates);
		DATA_AT(0x00aba200)
		static t_icon_window_factory<t_simple_icon_window> const  k_sulfur_factory(k_icon_layer_sulfur);
		DATA_AT(0x00aba1f0)
		static t_icon_window_factory<t_flagged_icon_window> const k_sulfur_mine_factory(k_icon_layer_sulfur);
		DATA_AT(0x00aba1e8)
		static t_icon_window_factory<t_simple_icon_window> const  k_teleporter_factory(k_icon_layer_teleporters);
		DATA_AT(0x00aba1e0)
		static t_icon_window_factory<t_flagged_icon_window> const k_town_factory(k_icon_layer_town);
		DATA_AT(0x00aba1d8)
		static t_icon_window_factory<t_simple_icon_window> const  k_wood_factory(k_icon_layer_wood);

		DATA_AT(0x00987b0c)
		static t_icon_window_factory_ptr_table table = {
			&k_alchemists_lab_factory,
			&k_army_factory,
			&k_artifact_factory,
			&k_creature_dwelling_factory,
			&k_crystal_factory,
			&k_crystal_mine_factory,
			&k_gem_mine_factory,
			&k_gems_factory,
			&k_gold_factory,
			&k_gold_mine_factory,
			&k_mercury_factory,
			&k_ore_factory,
			&k_ore_pit_factory,
			&k_sawmill_factory,
			&k_subterranean_gate_factory,
			&k_sulfur_factory,
			&k_sulfur_mine_factory,
			&k_teleporter_factory,
			&k_town_factory,
			&k_wood_factory
		};

		return table;
	}

	VA(0x006fe350, 0x52)
	t_counted_ptr<t_window> create_icon_window(t_screen_point const& point, t_window* parent, t_adv_object_icon_type type,
	                                           t_player_color color)
	{
		assert(type >= 0 && type < k_icon_type_count);

		DATA_AT(0x00aba1cc)
		static t_icon_window_factory_ptr_table& factories = get_icon_window_factory_ptr_table();

		return factories[type]->create(point, parent, color);
	}

	// The map and the room above it for the mountains of its first rows.
	VA(0x006fe3b0, 0x34)
	t_screen_rect get_view_rect(t_adventure_map const& adventure_map)
	{
		t_screen_point size = adventure_map.get_view_size();

		return t_screen_rect(0, -k_max_tile_height, size.x, size.y);
	}

	class t_compare_depth
	{
	public:
		t_compare_depth(t_adventure_map const& adventure_map)
			: m_adventure_map(adventure_map)
		{
		}

		bool operator()(int left, int right) const
		{
			return get_depth(left) < get_depth(right);
		}

	private:
		int get_depth(int object_id) const;

		t_adventure_map const& m_adventure_map;
	};

	VA(0x006fe3f0, 0x67)
	int t_compare_depth::get_depth(int object_id) const
	{
		t_adventure_object const& object = m_adventure_map.get_adv_object(object_id);
		t_adv_map_point const&    position = object.get_position();
		t_map_point_2d const&     size = object.get_footprint().get_size();

		return (position.column + position.row) * 2 + size.column + size.row;
	}

	class t_map_pane : public t_window
	{
	public:
		enum t_zoom_level
		{
			k_zoom_4,
			k_zoom_2,
			k_zoom_1,
			k_zoom_level_count
		};

		static t_screen_point get_viewport_size(t_screen_point const& size, t_zoom_level zoom_level);

		// The handler gets the position on the map that the user wants to see.
		t_map_pane(t_screen_rect const& rect, t_window* parent, t_adventure_map const& adventure_map,
		           t_screen_point const& viewport_pos, int level, int team, t_handler_1<t_screen_point const&> move_handler);

		t_adventure_map const& get_adventure_map() const;
		t_screen_rect          get_map_view_rect() const;
		int                    get_view_level() const;
		t_screen_point         get_viewport_pos() const;
		t_screen_point         get_viewport_size() const;
		t_screen_point         get_viewport_size(t_zoom_level zoom_level) const;
		t_zoom_level           get_zoom_level() const;
		virtual void           left_button_down(t_mouse_event const& event);
		virtual void           left_button_up(t_mouse_event const& event);
		virtual void           mouse_move(t_mouse_event const& event);
		void                   move_viewport(t_screen_point const& point);
		virtual void           paint(t_paint_surface& surface);
		void                   set_view_level(int level);
		void                   set_zoom_level(t_zoom_level zoom_level, t_screen_point const& viewport_pos);

	private:
		struct t_icon_info
		{
			t_counted_ptr<t_window> window;
			t_screen_point          pos; // on the map
			int                     level;
		}; // SIZE(t_icon_info, 0x10)

		struct t_zoom_level_properties
		{
			t_scaled_adventure_map_drawer::t_scale scale;
		};

		static t_zoom_level_properties const k_zoom_level_properties_array[k_zoom_level_count];

		void create_icons();
		void drag(t_screen_point const& point);
		void draw_map_to_buffer(t_screen_rect const& rect);
		void move_icons(t_screen_point const& offset);
		void place_icon(t_window& window, t_screen_point point);

		// The upper left corner of the view stands here in the buffer. What would lie beyond its
		// right or its lower edge continues at the opposite one, so only the new strips are
		// drawn when the view moves.
		//
		//      +-------+----+
		//      |   4   | 3  |    1 is the upper left piece of the view and begins at
		//      +-------+----+    m_buffer_origin. 2 is what lies to its right, 3 what lies
		//      |   2   | 1  |    below it, and 4 the rest.
		//      +-------+----+
		t_screen_point                                  m_buffer_origin;
		t_owned_ptr<t_abstract_bitmap<unsigned short> > m_buffer;
		t_scaled_adventure_map_drawer                   m_map_drawer;
		std::vector<t_icon_info>                        m_icons;
		t_adventure_map const&                          m_adventure_map;
		t_handler_1<t_screen_point const&>              m_move_handler;
		t_screen_point                                  m_viewport_pos; // on the map
		t_zoom_level                                    m_zoom_level;
		bool                                            m_dragging;
		t_screen_point                                  m_drag_point; // where the mouse was, on the screen
	}; // SIZE(t_map_pane, 0x104)

	// The first is the closest look at the map, and each of the others shows four times as much as
	// the one before it:
	//
	//                 pixels and rows drawn    a tile of 64 x 32 takes
	//     k_zoom_4    every 2nd                32 x 16
	//     k_zoom_2    every 4th                16 x 8
	//     k_zoom_1    every 8th                 8 x 4
	DATA_AT(0x00987b5c)
	t_map_pane::t_zoom_level_properties const t_map_pane::k_zoom_level_properties_array[k_zoom_level_count] = {
		{ t_scaled_adventure_map_drawer::k_scale_2 },
		{ t_scaled_adventure_map_drawer::k_scale_4 },
		{ t_scaled_adventure_map_drawer::k_scale_8 },
	};

	VA(0x006fe460, 0x23)
	t_screen_point t_map_pane::get_viewport_size(t_screen_point const& size, t_zoom_level zoom_level)
	{
		assert(zoom_level >= 0 && zoom_level < k_zoom_level_count);
		return unscale(size, k_zoom_level_properties_array[zoom_level].scale);
	}

	VA(0x006fe490, 0x19c)
	t_map_pane::t_map_pane(t_screen_rect const& rect, t_window* parent, t_adventure_map const& adventure_map,
	                       t_screen_point const& viewport_pos, int level, int team,
	                       t_handler_1<t_screen_point const&> move_handler)
		: t_window(k_opaque, parent)
		, m_buffer_origin(0, 0)
		, m_buffer(new t_memory_bitmap<unsigned short>(rect.width(), rect.height()))
		, m_map_drawer(adventure_map, level, team)
		, m_adventure_map(adventure_map)
		, m_move_handler(move_handler)
		, m_viewport_pos(viewport_pos)
		, m_zoom_level(k_zoom_4)
		, m_dragging(false)
	{
		draw_map_to_buffer(t_screen_rect(t_screen_point(0, 0), t_screen_point(rect.width(), rect.height())));
		create_icons();
		init(rect);
	}

	// Dead in retail (never called).
	t_adventure_map const& t_map_pane::get_adventure_map() const
	{
		return m_adventure_map;
	}

	t_screen_rect t_map_pane::get_map_view_rect() const
	{
		return get_view_rect(m_adventure_map);
	}

	int t_map_pane::get_view_level() const
	{
		return m_map_drawer.get_view_level();
	}

	t_screen_point t_map_pane::get_viewport_pos() const
	{
		return m_viewport_pos;
	}

	t_screen_point t_map_pane::get_viewport_size() const
	{
		return get_viewport_size(m_zoom_level);
	}

	VA(0x006fe720, 0x3f)
	t_screen_point t_map_pane::get_viewport_size(t_zoom_level zoom_level) const
	{
		return get_viewport_size(t_screen_point(m_buffer->get_width(), m_buffer->get_height()), zoom_level);
	}

	t_map_pane::t_zoom_level t_map_pane::get_zoom_level() const
	{
		return m_zoom_level;
	}

	VA(0x006fe760, 0x2d)
	void t_map_pane::left_button_down(t_mouse_event const& event)
	{
		if (capture_mouse())
		{
			m_dragging = true;
			m_drag_point = event.screen_point;
		}
	}

	VA(0x006fe790, 0xbe)
	void t_map_pane::left_button_up(t_mouse_event const& event)
	{
		if (m_dragging)
		{
			drag(event.screen_point);
			release_mouse();
			m_dragging = false;
		}
	}

	VA(0x006fe850, 0xf9)
	void t_map_pane::mouse_move(t_mouse_event const& event)
	{
		if (!m_dragging)
			return;
		if (event.left_button)
		{
			if (get_mouse_position(this) == event.point)
				drag(event.screen_point);
		}
		else
		{
			release_mouse();
			m_dragging = false;
		}
	}

	// Scrolls the map. The buffer is used as a ring: its origin moves on by the offset in
	// pixels of the zoom and wraps round, and only the column and the row that have come into
	// view are drawn anew; a move by the size of the buffer or more draws all of it from its
	// start. The icons are moved the other way. A move of less than a pixel is only noted.
	VA(0x006fe950, 0x276)
	void t_map_pane::move_viewport(t_screen_point const& point)
	{
		if (point == m_viewport_pos)
			return;

		t_screen_point old_pos = scale(m_viewport_pos, k_zoom_level_properties_array[m_zoom_level].scale);
		t_screen_point new_pos = scale(point, k_zoom_level_properties_array[m_zoom_level].scale);

		m_viewport_pos = point;
		if (new_pos == old_pos)
			return;

		t_screen_point offset = new_pos - old_pos;
		t_screen_point size(m_buffer->get_width(), m_buffer->get_height());

		if (offset.x >= size.x || -offset.x >= size.x || offset.y >= size.y || -offset.y >= size.y)
		{
			m_buffer_origin = t_screen_point(0, 0);
			draw_map_to_buffer(t_screen_rect(t_screen_point(0, 0), size));
		}
		else
		{
			m_buffer_origin += offset;
			if (m_buffer_origin.x < 0)
				m_buffer_origin.x += size.x;
			else if (m_buffer_origin.x >= size.x)
				m_buffer_origin.x -= size.x;
			if (m_buffer_origin.y < 0)
				m_buffer_origin.y += size.y;
			else if (m_buffer_origin.y >= size.y)
				m_buffer_origin.y -= size.y;

			t_screen_rect column;

			column.top = 0;
			column.bottom = size.y;

			t_screen_rect row;

			row.left = 0;
			row.right = size.x;
			if (offset.x >= 0)
			{
				column.left = size.x - offset.x;
				column.right = size.x;
				row.right = column.left;
			}
			else
			{
				column.left = 0;
				column.right = -offset.x;
				row.left = column.right;
			}
			if (offset.y >= 0)
			{
				row.top = size.y - offset.y;
				row.bottom = size.y;
			}
			else
			{
				row.top = 0;
				row.bottom = -offset.y;
			}
			if (column.width() > 0)
				draw_map_to_buffer(column);
			if (row.height() > 0)
				draw_map_to_buffer(row);
		}
		invalidate();
		move_icons(-offset);
	}

	// Copies the wanted part of the buffer to the screen. The buffer is a ring that begins at
	// its origin, so the part can lie there in up to four pieces: the one from the origin on,
	// and those that wrap round at the right edge, at the lower edge and at both.
	VA(0x006febd0, 0x3af)
	void t_map_pane::paint(t_paint_surface& surface)
	{
		t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
		t_screen_rect                                    rect = surface.get_rect();
		t_screen_point                                   size(m_buffer->get_width(), m_buffer->get_height());

		assert(rect.right <= size.x);
		assert(rect.bottom <= size.y);

		if (rect.left + m_buffer_origin.x < size.x && rect.top + m_buffer_origin.y < size.y)
		{
			t_screen_rect source_rect = rect + m_buffer_origin;

			if (source_rect.right > size.x)
				source_rect.right = size.x;
			if (source_rect.bottom > size.y)
				source_rect.bottom = size.y;
			draw(*bitmap, t_screen_point(0, 0), *m_buffer, source_rect);
		}
		if (rect.right + m_buffer_origin.x > size.x && rect.top + m_buffer_origin.y < size.y)
		{
			int           left = 0;
			t_screen_rect source_rect = rect + t_screen_point(m_buffer_origin.x - size.x, m_buffer_origin.y);

			if (source_rect.left < 0)
			{
				left -= source_rect.left;
				source_rect.left = 0;
			}
			if (source_rect.bottom > size.y)
				source_rect.bottom = size.y;
			draw(*bitmap, t_screen_point(left, 0), *m_buffer, source_rect);
		}
		if (rect.left + m_buffer_origin.x < size.x && rect.bottom + m_buffer_origin.y > size.y)
		{
			int           top = 0;
			t_screen_rect source_rect = rect + t_screen_point(m_buffer_origin.x, m_buffer_origin.y - size.y);

			if (source_rect.right > size.x)
				source_rect.right = size.x;
			if (source_rect.top < 0)
			{
				top -= source_rect.top;
				source_rect.top = 0;
			}
			draw(*bitmap, t_screen_point(0, top), *m_buffer, source_rect);
		}
		if (rect.right + m_buffer_origin.x > size.x && rect.bottom + m_buffer_origin.y > size.y)
		{
			t_screen_point point(0, 0);
			t_screen_rect  source_rect = rect + m_buffer_origin - size;

			if (source_rect.left < 0)
			{
				point.x -= source_rect.left;
				source_rect.left = 0;
			}
			if (source_rect.top < 0)
			{
				point.y -= source_rect.top;
				source_rect.top = 0;
			}
			draw(*bitmap, point, *m_buffer, source_rect);
		}
	}

	VA(0x006fef80, 0x92)
	void t_map_pane::set_view_level(int level)
	{
		if (level == m_map_drawer.get_view_level())
			return;
		m_map_drawer.set_view_level(level);
		m_buffer_origin = t_screen_point(0, 0);
		draw_map_to_buffer(t_screen_rect(t_screen_point(0, 0), t_screen_point(m_buffer->get_width(), m_buffer->get_height())));
		invalidate();

		std::vector<t_icon_info>::iterator end = m_icons.end();

		for (std::vector<t_icon_info>::iterator icon = m_icons.begin(); icon != end; ++icon)
			icon->window->set_visible(icon->level == level);
	}

	VA(0x006ff020, 0x18a)
	void t_map_pane::set_zoom_level(t_zoom_level zoom_level, t_screen_point const& viewport_pos)
	{
		assert(zoom_level >= 0 && zoom_level < k_zoom_level_count);
		if (zoom_level == m_zoom_level && viewport_pos == m_viewport_pos)
			return;
		m_zoom_level = zoom_level;
		m_viewport_pos = viewport_pos;
		m_buffer_origin = t_screen_point(0, 0);
		draw_map_to_buffer(t_screen_rect(t_screen_point(0, 0), t_screen_point(m_buffer->get_width(), m_buffer->get_height())));
		invalidate();

		std::vector<t_icon_info>::iterator end = m_icons.end();

		for (std::vector<t_icon_info>::iterator icon = m_icons.begin(); icon != end; ++icon)
			place_icon(*icon->window, icon->pos);
	}

	VA(0x006ff1b0, 0x4b2)
	void t_map_pane::create_icons()
	{
		int              view_level = m_map_drawer.get_view_level();
		int              team = m_map_drawer.get_team_view();
		std::vector<int> object_ids;
		int              object_id;

		for (object_id = m_adventure_map.get_first_object_id(); object_id != k_no_object;
		     object_id = m_adventure_map.get_next_object_id(object_id))
		{
			t_adventure_object const& object = m_adventure_map.get_adv_object(object_id);

			if (object.get_icon_type() != k_adv_object_icon_none && !object.hidden_by_shroud(team)
			    && !object.hidden_by_fog_of_war(team))
				object_ids.push_back(object_id);
		}
		std::sort(object_ids.begin(), object_ids.end(), t_compare_depth(m_adventure_map));
		m_icons.resize(object_ids.size());

		std::vector<t_icon_info>::iterator icon = m_icons.begin();
		std::vector<int>::iterator         end = object_ids.end();

		for (std::vector<int>::iterator id = object_ids.begin(); id != end; ++id, ++icon)
		{
			t_icon_info&              info = *icon;
			t_adventure_object const& object = m_adventure_map.get_adv_object(*id);

			assert(object.get_icon_type() != k_adv_object_icon_none);

			t_adv_map_point const& position = object.get_position();

			info.level = position.level;
			info.pos = m_adventure_map.get_screen_point(position);
			info.pos.y -= m_adventure_map.get_object_height(*id);

			t_map_point_2d const& size = object.get_footprint().get_size();

			info.pos.x += (size.column - size.row) * k_adventure_tile_width / 4;
			info.pos.y += (size.row + size.column) * k_adventure_tile_height / 4;

			int            owner = object.get_owner_number();
			t_player_color color;

			if (owner >= 0)
				color = m_adventure_map.get_player(owner).get_color();
			else
				color = k_player_gray;
			info.window = create_icon_window(t_screen_point(), this, object.get_icon_type(), color);
			info.window->set_help_balloon_text(object.get_balloon_help());
			place_icon(*info.window, info.pos);
			info.window->set_visible(info.level == view_level);
		}
	}

	// The user pulls the map with the mouse.
	void t_map_pane::drag(t_screen_point const& point)
	{
		t_scaled_adventure_map_drawer::t_scale map_scale = k_zoom_level_properties_array[m_zoom_level].scale;
		t_screen_point                         offset = m_drag_point - point;
		t_screen_point                         viewport_pos = unscale(scale(m_viewport_pos, map_scale) + offset, map_scale);

		m_drag_point = point;
		m_move_handler(viewport_pos);
	}

	// Draws a part of the view into the ring buffer at the zoom of the pane. As in paint() the
	// part can fall into up to four pieces, which wrap round at the right and the lower edge
	// of the buffer; the map is drawn into each one for itself.
	VA(0x006ff670, 0x3d1)
	void t_map_pane::draw_map_to_buffer(t_screen_rect const& rect)
	{
		t_scaled_adventure_map_drawer::t_scale map_scale = k_zoom_level_properties_array[m_zoom_level].scale;
		t_screen_point                         viewport_pos = scale(m_viewport_pos, map_scale);
		t_screen_point                         size(m_buffer->get_width(), m_buffer->get_height());

		assert(rect.right <= size.x);
		assert(rect.bottom <= size.y);

		if (rect.left + m_buffer_origin.x < size.x && rect.top + m_buffer_origin.y < size.y)
		{
			t_screen_rect  map_rect = rect + viewport_pos;
			t_screen_point point = rect.top_left() + m_buffer_origin;

			if (point.x + map_rect.width() > size.x)
				map_rect.right = map_rect.left + size.x - point.x;
			if (point.y + map_rect.height() > size.y)
				map_rect.bottom = map_rect.top + size.y - point.y;
			m_map_drawer(map_scale, map_rect, *m_buffer, point);
		}
		if (rect.right + m_buffer_origin.x > size.x && rect.top + m_buffer_origin.y < size.y)
		{
			t_screen_rect  map_rect = rect + viewport_pos;
			t_screen_point point = rect.top_left() + t_screen_point(m_buffer_origin.x - size.x, m_buffer_origin.y);

			if (point.x < 0)
			{
				map_rect.left -= point.x;
				point.x = 0;
			}
			if (point.y + map_rect.height() > size.y)
				map_rect.bottom = map_rect.top + size.y - point.y;
			m_map_drawer(map_scale, map_rect, *m_buffer, point);
		}
		if (rect.left + m_buffer_origin.x < size.x && rect.bottom + m_buffer_origin.y > size.y)
		{
			t_screen_rect  map_rect = rect + viewport_pos;
			t_screen_point point = rect.top_left() + t_screen_point(m_buffer_origin.x, m_buffer_origin.y - size.y);

			if (point.x + map_rect.width() > size.x)
				map_rect.right = map_rect.left + size.x - point.x;
			if (point.y < 0)
			{
				map_rect.top -= point.y;
				point.y = 0;
			}
			m_map_drawer(map_scale, map_rect, *m_buffer, point);
		}
		if (rect.right + m_buffer_origin.x > size.x && rect.bottom + m_buffer_origin.y > size.y)
		{
			t_screen_rect  map_rect = rect + viewport_pos;
			t_screen_point point = rect.top_left() + m_buffer_origin - size;

			if (point.x < 0)
			{
				map_rect.left -= point.x;
				point.x = 0;
			}
			if (point.y < 0)
			{
				map_rect.top -= point.y;
				point.y = 0;
			}
			m_map_drawer(map_scale, map_rect, *m_buffer, point);
		}
	}

	void t_map_pane::move_icons(t_screen_point const& offset)
	{
		std::vector<t_icon_info>::iterator end = m_icons.end();

		for (std::vector<t_icon_info>::iterator icon = m_icons.begin(); icon != end; ++icon)
		{
			t_window& window = *icon->window;

			window.move(window.to_parent(window.get_screen_rect()) + offset);
		}
	}

	// The object stands on the middle of the lower edge of its icon.
	void t_map_pane::place_icon(t_window& window, t_screen_point point)
	{
		point -= m_viewport_pos;
		point = scale(point, k_zoom_level_properties_array[m_zoom_level].scale);

		t_screen_point size = window.get_screen_rect().size();

		point.x -= size.x / 2;
		point.y -= size.y;
		window.move(t_screen_rect(point, size));
	}

	class t_mini_map_pane : public t_window, private t_mini_map_renderer_client
	{
	public:
		t_mini_map_pane(t_screen_rect const& rect, t_window* parent, t_adventure_map const& adventure_map, int level, int team,
		                t_handler_1<t_screen_point const&> move_handler);

		int          get_view_level() const;
		virtual void left_button_down(t_mouse_event const& event);
		virtual void left_button_up(t_mouse_event const& event);
		virtual void mouse_move(t_mouse_event const& event);
		void         move_viewport(t_screen_point const& point);
		void         move_viewport(t_screen_rect const& rect);
		virtual void paint(t_paint_surface& surface);
		void         set_view_level(int level);

	private:
		virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > create_back_buffer(t_screen_point const& size);
		virtual void                                             on_rect_dirtied(t_screen_rect const& rect);

		void drag(t_screen_point const& point);

		t_shared_ptr<t_dib_section<unsigned short> > m_back_buffer;
		bool                                         m_dragging;
		t_handler_1<t_screen_point const&>           m_move_handler;
		t_owned_ptr<t_mini_map_renderer>             m_renderer;
	}; // SIZE(t_mini_map_pane, 0xe0)

	VA(0x006ffa50, 0x216)
	t_mini_map_pane::t_mini_map_pane(t_screen_rect const& rect, t_window* parent, t_adventure_map const& adventure_map,
	                                 int level, int team, t_handler_1<t_screen_point const&> move_handler)
		: t_window(rect, k_opaque, parent)
		, m_back_buffer(new t_dib_section<unsigned short>(rect.width(), rect.height(), g_red_16_bit_mask, g_green_16_bit_mask,
	                                                      g_blue_16_bit_mask))
		, m_dragging(false)
		, m_move_handler(move_handler)
		, m_renderer(new t_mini_map_renderer(*this, adventure_map, team))
	{
		m_renderer->set_view_level(level);
		m_renderer->resize(rect.size());
	}

	// Dead in retail (never called).
	int t_mini_map_pane::get_view_level() const
	{
		return m_renderer->get_view_level();
	}

	VA(0x006ffd70, 0x91)
	void t_mini_map_pane::left_button_down(t_mouse_event const& event)
	{
		if (capture_mouse())
		{
			m_dragging = true;
			drag(event.point);
		}
	}

	VA(0x006ffe10, 0x1d)
	void t_mini_map_pane::left_button_up(t_mouse_event const& event)
	{
		if (m_dragging)
		{
			release_mouse();
			m_dragging = false;
		}
	}

	VA(0x006ffe30, 0xdb)
	void t_mini_map_pane::mouse_move(t_mouse_event const& event)
	{
		if (!m_dragging)
			return;
		if (event.left_button)
		{
			if (get_mouse_position(this) == event.point)
				drag(event.point);
		}
		else
		{
			release_mouse();
			m_dragging = false;
		}
	}

	void t_mini_map_pane::move_viewport(t_screen_point const& point)
	{
		m_renderer->set_viewport_rect(t_screen_rect(point, m_renderer->get_viewport_rect().size()));
	}

	void t_mini_map_pane::move_viewport(t_screen_rect const& rect)
	{
		m_renderer->set_viewport_rect(rect);
	}

	VA(0x006fff10, 0x8d)
	void t_mini_map_pane::paint(t_paint_surface& surface)
	{
		m_renderer->update(surface.get_rect());
		surface.draw_direct(t_screen_point(0, 0), *m_back_buffer, m_back_buffer->get_rect());
	}

	void t_mini_map_pane::set_view_level(int level)
	{
		m_renderer->set_view_level(level);
	}

	VA(0x006fffa0, 0x2c)
	t_shared_ptr<t_abstract_bitmap<unsigned short> > t_mini_map_pane::create_back_buffer(t_screen_point const& size)
	{
		assert(size.x == m_back_buffer->get_width());
		assert(size.y == m_back_buffer->get_height());
		return m_back_buffer;
	}

	// The view goes to where the mouse is.
	void t_mini_map_pane::drag(t_screen_point const& point)
	{
		m_move_handler(m_renderer->mini_to_view(point) - m_renderer->get_viewport_rect().size() / 2);
	}

	VA(0x006fffd0, 0x13)
	void t_mini_map_pane::on_rect_dirtied(t_screen_rect const& rect)
	{
		invalidate(rect);
	}

	char const* get_text_layout_name(t_adv_object_icon_type type)
	{
		assert(type >= 0 && type < k_icon_type_count);

		DATA_AT(0x00987b68)
		static char const* const text_layout_names[k_icon_type_count] = {
			"alchemist's_lab", "army", "artifact", "dwelling", "crystal", "crystal_mine", "gem_mine", "gems", "gold",
			"gold_mine", "mercury", "ore", "ore_mine", "sawmill", "gate", "sulfur", "sulfur_mine", "teleporter", "town",
			"wood",
		};

		return text_layout_names[type];
	}

	DATA_AT(0x00aba3b8)
	static bool g_texts_are_loaded = false;

	VA(0x006ffff0, 0x24c)
	std::string const& get_text(t_adv_object_icon_type type)
	{
		assert(type >= 0 && type < k_icon_type_count);

		DATA_AT(0x00aba088)
		static std::string texts[k_icon_type_count];

		if (!g_texts_are_loaded)
		{
			for (t_adv_object_icon_type i = k_adv_object_icon_alchemist_lab; i < k_icon_type_count; enum_incr(i))
				texts[i] = t_external_string(std::string(get_text_layout_name(i)) + ".view_world");
			g_texts_are_loaded = true;
		}
		return texts[type];
	}

	char const* get_icon_layout_name(t_adv_object_icon_type type)
	{
		assert(type >= 0 && type < k_icon_type_count);

		DATA_AT(0x00987bb8)
		static char const* const icon_layout_names[k_icon_type_count] = {
			"alchemist's_lab", "armies", "artifacts", "dwellings", "crystal", "crystal_mine", "gem_mine", "gems",
			"gold", "gold_mine", "mercury", "ore", "ore_mine", "sawmill", "gates", "sulfur", "sulfur_mine",
			"teleporters", "towns", "wood",
		};

		return icon_layout_names[type];
	}

	// Keeps the view on the map, or in the middle of it if the map is smaller.
	VA(0x00700260, 0x96)
	void clamp_map_viewport_pos(t_screen_point& point, t_screen_point const& size, t_screen_rect const& map_rect)
	{
		t_screen_point map_size = map_rect.size();

		if (size.x < map_size.x)
		{
			if (point.x < map_rect.left)
				point.x = map_rect.left;
			else if (point.x + size.x > map_rect.right)
				point.x = map_rect.right - size.x;
		}
		else
			point.x = map_rect.left + (map_size.x - size.x) / 2;
		if (size.y < map_size.y)
		{
			if (point.y < map_rect.top)
				point.y = map_rect.top;
			else if (point.y + size.y > map_rect.bottom)
				point.y = map_rect.bottom - size.y;
		}
		else
			point.y = map_rect.top + (map_size.y - size.y) / 2;
	}
}

class t_view_world_dialog::t_impl
{
public:
	t_impl(t_view_world_dialog& dialog, t_adventure_map const& adventure_map, t_screen_point const& view_center, int level,
	       int team);

	void clamp_viewport_pos(t_screen_point& point, t_map_pane::t_zoom_level zoom_level) const;
	void close_dialog();
	void create_close_button(t_help_block const& help);
	void create_legend();
	void create_legend_icon(t_adv_object_icon_type type);
	void create_legend_text(t_adv_object_icon_type type);
	void create_map_pane(t_adventure_map const& adventure_map, t_screen_point const& view_center, int level, int team);
	void create_mini_map_pane(t_adventure_map const& adventure_map, int level, int team);
	void create_view_level_buttons(bool has_underground, t_help_block const& help);
	void create_zoom_button(std::string const& factor, t_map_pane::t_zoom_level zoom_level, t_help_block const& help);
	void move_viewport(t_screen_point const& point);
	void ok_clicked(t_button* button);
	void view_level_clicked(t_button* button);
	void zoom_clicked(t_button* button, t_map_pane::t_zoom_level zoom_level);

private:
	t_cached_ptr<t_bitmap_group>   m_bitmaps;
	t_counted_ptr<t_map_pane>      m_map_pane;
	t_counted_ptr<t_mini_map_pane> m_mini_map_pane;
	t_view_world_dialog&           m_dialog;
	t_counted_ptr<t_button>        m_surface_button;
	t_counted_ptr<t_button>        m_underground_button;
	t_button_group                 m_zoom_buttons;
	t_cached_ptr<t_bitmap_group>   m_zoom_bitmaps;
}; // SIZE(t_impl, 0x34)

VA(0x00700300, 0x3c1)
t_view_world_dialog::t_impl::t_impl(t_view_world_dialog& dialog, t_adventure_map const& adventure_map,
                                    t_screen_point const& view_center, int level, int team)
	: m_bitmaps(g_layout_cache.get()), m_dialog(dialog), m_zoom_bitmaps(g_zoom_button_cache.get())
{
	t_bitmap_layer const* background = m_bitmaps->find("background");

	m_dialog.set_bitmap(background, false);

	t_help_block const& help = get_help_block("view_world");

	create_close_button(help);
	create_map_pane(adventure_map, view_center, level, team);
	create_mini_map_pane(adventure_map, level, team);
	create_zoom_button("1", t_map_pane::k_zoom_1, help);
	create_zoom_button("2", t_map_pane::k_zoom_2, help);
	create_zoom_button("4", t_map_pane::k_zoom_4, help);
	m_zoom_buttons.select(2);
	create_view_level_buttons(adventure_map.get_num_levels() > 1, help);
	create_legend();

	t_screen_rect rect = m_bitmaps->get_rect();
	t_screen_rect parent_rect = m_dialog.get_parent()->get_client_rect();

	m_dialog.move(t_screen_rect((parent_rect.size() - rect.size()) / 2, rect.size()));
}

void t_view_world_dialog::t_impl::clamp_viewport_pos(t_screen_point& point, t_map_pane::t_zoom_level zoom_level) const
{
	t_screen_rect  map_rect = m_map_pane->get_map_view_rect();
	t_screen_point size = m_map_pane->get_viewport_size(zoom_level);

	clamp_map_viewport_pos(point, size, map_rect);
}

void t_view_world_dialog::t_impl::close_dialog()
{
	if (m_dialog.is_open())
		m_dialog.close();
}

VA(0x00700700, 0x28b)
void t_view_world_dialog::t_impl::create_close_button(t_help_block const& help)
{
	assert(m_bitmaps->find("close_button") != NULL);

	t_screen_rect           rect = m_bitmaps->find("close_button")->get_rect();
	t_counted_ptr<t_button> button = new t_button(g_ok_button.get(), rect.top_left(), &m_dialog, "");

	button->set_click_handler(bound_handler(*this, &t_impl::ok_clicked));
	set_help(button.get(), help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));
}

void t_view_world_dialog::t_impl::create_legend()
{
	for (t_adv_object_icon_type i = k_adv_object_icon_alchemist_lab; i < k_icon_type_count; enum_incr(i))
	{
		create_legend_icon(i);
		create_legend_text(i);
	}
}

VA(0x00700990, 0x12b)
void t_view_world_dialog::t_impl::create_legend_icon(t_adv_object_icon_type type)
{
	char const* name = get_icon_layout_name(type);

	assert(m_bitmaps->find(name) != NULL);

	t_screen_rect rect = m_bitmaps->find(name)->get_rect();

	create_icon_window(rect.top_left(), &m_dialog, type, k_player_gray);
}

VA(0x00700ac0, 0x22e)
void t_view_world_dialog::t_impl::create_legend_text(t_adv_object_icon_type type)
{
	std::string const& name = std::string(get_text_layout_name(type)) + "_text";

	assert(m_bitmaps->find(name) != NULL);

	t_screen_rect                rect = m_bitmaps->find(name)->get_rect();
	t_counted_ptr<t_text_window> window = new t_text_window(get_font(rect.height() / 2), rect, &m_dialog, get_text(type),
	                                                        t_pixel_24(0, 0, 0));

	window->set_center_vertical();
}

VA(0x00700cf0, 0x200)
void t_view_world_dialog::t_impl::create_map_pane(t_adventure_map const& adventure_map, t_screen_point const& view_center,
                                                  int level, int team)
{
	assert(m_bitmaps->find("adventure_window") != NULL);

	t_screen_rect  rect = m_bitmaps->find("adventure_window")->get_rect();
	t_screen_point size = t_map_pane::get_viewport_size(rect.size(), t_map_pane::k_zoom_4);
	t_screen_point point = view_center - size / 2;

	clamp_map_viewport_pos(point, size, get_view_rect(adventure_map));
	m_map_pane = new t_map_pane(rect, &m_dialog, adventure_map, point, level, team,
	                            bound_handler(*this, &t_impl::move_viewport));
}

VA(0x00700ef0, 0x1b2)
void t_view_world_dialog::t_impl::create_mini_map_pane(t_adventure_map const& adventure_map, int level, int team)
{
	assert(m_bitmaps->find("mini_map") != NULL);

	t_screen_rect rect = m_bitmaps->find("mini_map")->get_rect();

	m_mini_map_pane = new t_mini_map_pane(rect, &m_dialog, adventure_map, level, team,
	                                      bound_handler(*this, &t_impl::move_viewport));
	m_mini_map_pane->move_viewport(t_screen_rect(m_map_pane->get_viewport_pos(), m_map_pane->get_viewport_size()));
}

VA(0x007010b0, 0x42d)
void t_view_world_dialog::t_impl::create_view_level_buttons(bool has_underground, t_help_block const& help)
{
	assert(m_bitmaps->find("underground") != NULL);

	t_screen_rect rect = m_bitmaps->find("underground")->get_rect();

	m_underground_button = new t_button(g_underground_button.get(), rect.top_left(), &m_dialog, "");
	m_underground_button->set_click_handler(bound_handler(*this, &t_impl::view_level_clicked));
	m_underground_button->set_visible(m_map_pane->get_view_level() <= 0);
	set_help(m_underground_button.get(), help, "underground");
	if (has_underground)
	{
		m_surface_button = new t_button(g_surface_button.get(), rect.top_left(), &m_dialog, "");
		m_surface_button->set_click_handler(bound_handler(*this, &t_impl::view_level_clicked));
		m_surface_button->set_visible(m_map_pane->get_view_level() > 0);
		set_help(m_surface_button.get(), help, "surface");
	}
	else
		m_underground_button->enable(false);
}

VA(0x007014e0, 0x220)
void t_view_world_dialog::t_impl::create_zoom_button(std::string const& factor, t_map_pane::t_zoom_level zoom_level,
                                                     t_help_block const& help)
{
	std::string name("magnify_");

	name += factor;
	assert(m_bitmaps->find(name) != NULL);

	t_screen_rect                  rect = m_bitmaps->find(name)->get_rect();
	t_counted_ptr<t_toggle_button> button = new t_toggle_button(rect.top_left(), &m_dialog, true);

	set_button_layers(button.get(), m_zoom_bitmaps, factor);
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_impl::zoom_clicked), zoom_level));
	set_help(button.get(), help, name);
	m_zoom_buttons.add(button.get());
}

VA(0x00701700, 0xee)
void t_view_world_dialog::t_impl::move_viewport(t_screen_point const& point)
{
	t_screen_point new_point = point;

	clamp_viewport_pos(new_point, m_map_pane->get_zoom_level());
	m_map_pane->move_viewport(new_point);
	m_mini_map_pane->move_viewport(new_point);
}

VA(0x007017f0, 0xd)
void t_view_world_dialog::t_impl::ok_clicked(t_button* button)
{
	m_dialog.close();
}

VA(0x00701800, 0x52)
void t_view_world_dialog::t_impl::view_level_clicked(t_button* button)
{
	int level = m_map_pane->get_view_level() == k_map_level_surface;

	m_surface_button->set_visible(level > 0);
	m_underground_button->set_visible(level <= 0);
	m_map_pane->set_view_level(level);
	m_mini_map_pane->set_view_level(level);
}

VA(0x00701860, 0x15b)
void t_view_world_dialog::t_impl::zoom_clicked(t_button* button, t_map_pane::t_zoom_level zoom_level)
{
	assert(zoom_level >= 0 && zoom_level < t_map_pane::k_zoom_level_count);
	if (zoom_level == m_map_pane->get_zoom_level())
		return;

	t_screen_point old_size = m_map_pane->get_viewport_size();
	t_screen_point new_size = m_map_pane->get_viewport_size(zoom_level);
	t_screen_point point = m_map_pane->get_viewport_pos() + (old_size - new_size) / 2;

	clamp_viewport_pos(point, zoom_level);
	m_map_pane->set_zoom_level(zoom_level, point);
	m_mini_map_pane->move_viewport(t_screen_rect(m_map_pane->get_viewport_pos(), m_map_pane->get_viewport_size()));
}

VA(0x007019c0, 0xae)
t_view_world_dialog::t_view_world_dialog(t_window* parent, t_adventure_map const& adventure_map,
                                         t_screen_point const& view_center, int level, int team)
	: t_bitmap_layer_window(NULL, t_screen_point(0, 0), parent)
	, t_adventure_frame_listener(static_cast<t_adventure_frame*>(parent))
	, m_impl(new t_impl(*this, adventure_map, view_center, level, team))
{
}

VA(0x00701a90, 0x134)
t_view_world_dialog::~t_view_world_dialog()
{
}

VA(0x00701bd0, 0x15)
void t_view_world_dialog::close_dialog()
{
	m_impl->close_dialog();
}
