// A battlefield that was drawn as a whole, with its picture in the colors of the screen.
//
// Evidence: the constructor 0x00585440 and the functions behind it.
#ifndef BATTLEFIELD_PRESET_MAP_IN_GAME_H
#define BATTLEFIELD_PRESET_MAP_IN_GAME_H

#include "battlefield_passablity_map.h"
#include "bitmap_group.h"
#include "counted_object.h"
#include "counted_ptr.h"

class t_battlefield_preset_map;

class t_battlefield_preset_map_in_game : public t_counted_object
{
public:
	t_battlefield_preset_map_in_game();
	t_battlefield_preset_map_in_game(t_battlefield_preset_map& map);
	virtual ~t_battlefield_preset_map_in_game();

	t_bitmap_layer&                             get_backdrop();
	t_counted_ptr<t_battlefield_passablity_map> get_passability_map();

private:
	t_counted_ptr<t_battlefield_passablity_map> m_passability_map;
	t_bitmap_group                              m_bitmap_group;
}; // SIZE(t_battlefield_preset_map_in_game, 0x20)

#endif
