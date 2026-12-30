// The small pictures of objects in the lists of the editor. A picture is made when it is needed; of
// those that no window shows now the last hundred stay in the memory.
#ifndef EDITOR_OBJECT_THUMBNAIL_CACHE_H
#define EDITOR_OBJECT_THUMBNAIL_CACHE_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "cached_ptr.h"
#include "handler.h"
#include "screen_point.h"

class t_editor_adv_object;

namespace editor
{

class t_thumbnail_cache : public t_abstract_cache<t_abstract_bitmap<u16>>
{
public:
	t_thumbnail_cache()
	{
	}
	// The handler sets its argument to the object.
	t_thumbnail_cache(t_handler_1<t_editor_adv_object const*&> get_object, bool is_selected, t_screen_point size);
};

}

#endif
