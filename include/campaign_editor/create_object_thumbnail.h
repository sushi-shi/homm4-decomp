// A small picture of an object, for the lists from which the user chooses one.
//
// Evidence: all names are ours. The unit stands between create_editor_artifact and
// create_script_action, where the alphabet puts this one.
#ifndef CREATE_OBJECT_THUMBNAIL_H
#define CREATE_OBJECT_THUMBNAIL_H

#include <memory>

#include "abstract_bitmap.h"
#include "screen_point.h"

class t_editor_adv_object;

// The ground of a selected object has the color of a selection.
std::auto_ptr<t_abstract_bitmap<unsigned short> > create_object_thumbnail(t_editor_adv_object const& object, bool is_selected,
                                                                          t_screen_point const& size);

#endif
