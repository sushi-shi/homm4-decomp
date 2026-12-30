// A small picture of an object, for the lists from which the user chooses one.
#ifndef CREATE_OBJECT_THUMBNAIL_H
#define CREATE_OBJECT_THUMBNAIL_H

#include <memory>

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "screen_point.h"

class t_editor_adv_object;

// The ground of a selected object has the color of a selection.
std::auto_ptr<t_abstract_bitmap<u16> > create_object_thumbnail(t_editor_adv_object const& object, bool is_selected,
                                                               t_screen_point const& size);

#endif
