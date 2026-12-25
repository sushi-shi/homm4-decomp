// Makes the pictures of a button from the portrait of a creature or a hero and a ring around it.
#ifndef CREATE_CREATURE_BUTTON_H
#define CREATE_CREATURE_BUTTON_H

#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "counted_ptr.h"

#include <list>
#include <string>

class t_bitmap_group;
class t_bitmap_layer_cache_window;
class t_button;

// The text, if there is one, stands in an inset of the ring. The windows of the portraits are added
// to the list if there is one, so that the portrait can be changed later.
void create_creature_button(t_button* button, t_bitmap_group* ring, t_cached_ptr<t_bitmap_layer> portrait,
                            std::string const& text, bool released_only,
                            std::list<t_counted_ptr<t_bitmap_layer_cache_window> >* portrait_windows);

#endif
