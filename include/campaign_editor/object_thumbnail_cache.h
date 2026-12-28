// The small pictures of objects in the lists of the editor. A picture is made when it is needed; of
// those that no window shows now the last hundred stay in the memory.
//
// Evidence: the name of the class and that of the file are in the type information; the names of
// the parameters are ours.
#ifndef OBJECT_THUMBNAIL_CACHE_H
#define OBJECT_THUMBNAIL_CACHE_H

#include "abstract_bitmap.h"
#include "cached_ptr.h"
#include "handler.h"
#include "screen_point.h"

class t_editor_adv_object;

class t_thumbnail_cache : public t_abstract_cache<t_abstract_bitmap<unsigned short> >
{
public:
	t_thumbnail_cache()
	{
	}
	// The handler sets its argument to the object.
	t_thumbnail_cache(t_handler_1<t_editor_adv_object const*&> get_object, bool is_selected, t_screen_point size);
}; // SIZE(t_thumbnail_cache, 0x8)

#endif
