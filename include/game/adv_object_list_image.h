// The picture of a town or of a dwelling in the lists of the dialogs, with the bar of its castle or its creatures.
//
// Evidence: the constructor (0x0044b9b0), the copy (0x008a6030) and the destructor have the types of the members.
#ifndef ADV_OBJECT_LIST_IMAGE_H
#define ADV_OBJECT_LIST_IMAGE_H

#include <bitset>
#include <string>

#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "buffer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "micro_map_window.h"
#include "town_building.h"

class t_adv_dwelling;
class t_adventure_map;
class t_town;
struct t_screen_point;

class t_adv_object_list_image
{
public:
	enum t_mode // the names are missing
	{
		k_mode_0,
		k_mode_1
	};

	t_adv_object_list_image(t_mode mode);

	t_image_buffer const& get_bitmap();
	t_micro_map_renderer& get_map_renderer(t_adventure_map const& map, int team, t_screen_point const& size,
	                                       t_cached_ptr<t_bitmap_layer> marker);
	void                  set_dwelling(t_adv_dwelling* dwelling);
	void                  set_town(t_town* town);

protected:
	void create_renderer(t_adventure_map const& map, int team, t_screen_point const& size,
	                     t_cached_ptr<t_bitmap_layer> marker);
	void draw_bar(std::string bar, std::string name, t_town* town, t_town_building const* buildings, int count,
	              int unknown);

	t_cached_ptr<t_bitmap_group>        m_bitmaps;
	std::string                         m_bar;
	std::bitset<k_town_building_count>  m_buildings;
	t_image_buffer                      m_image;
	t_counted_ptr<t_micro_map_renderer> m_map_renderer;
	t_mode                              m_mode;
	t_counted_ptr<t_counted_object>     m_object;
	t_cached_ptr<t_bitmap_group>        m_town_bitmaps;
	int                                 m_terrain;
};

#endif
