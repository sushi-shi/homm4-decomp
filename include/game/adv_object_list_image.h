// The picture of a town or a dwelling for the lists of the kingdom, with bars for how much of a
// town is built, and the small map around it.
//
// Evidence: the debug map has the class.
#ifndef ADV_OBJECT_LIST_IMAGE_H
#define ADV_OBJECT_LIST_IMAGE_H

#include <bitset>
#include <string>

#include "abstract_town.h"
#include "buffer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "terrain_type.h"
#include "town_building.h"

class t_adv_dwelling;
class t_adventure_map;
class t_adventure_object;
class t_bitmap_group;
class t_micro_map_renderer;
class t_town;

class t_adv_object_list_image
{
public:
	enum t_mode // the names of the values are ours
	{
		k_mode_small,
		k_mode_large
	};

	t_adv_object_list_image(t_mode mode);

	t_image_buffer const& get_bitmap();
	t_micro_map_renderer& get_map_renderer(t_adventure_map const& map, int team, t_screen_point const& size,
	                                       t_cached_ptr<t_bitmap_layer> frame);
	void                  set_dwelling(t_adv_dwelling* dwelling);
	void                  set_town(t_town* town);

protected:
	void create_renderer(t_adventure_map const& map, int team, t_screen_point const& size, t_cached_ptr<t_bitmap_layer> frame);
	// The bar is as long as the part of the buildings that the town has. All are those that it can
	// have, but not more than the maximum.
	void draw_bar(std::string area_name, std::string bar_name, t_town* town, t_town_building const* buildings, int count,
	              int maximum);

private:
	t_cached_ptr<t_bitmap_group>        m_bars;
	std::string                         m_layer_name; // of the picture on the ground
	std::bitset<k_town_building_count>  m_buildings;  // what the town had when the picture was made
	t_image_buffer                      m_bitmap;
	t_counted_ptr<t_micro_map_renderer> m_renderer;
	t_mode                              m_mode;
	t_counted_ptr<t_adventure_object>   m_object;
	t_cached_ptr<t_bitmap_group>        m_thumbnail;
	t_terrain_type                      m_terrain;
}; // SIZE(t_adv_object_list_image, 0x44)

#endif
