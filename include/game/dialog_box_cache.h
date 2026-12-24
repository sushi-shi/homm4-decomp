// The images of dialog boxes, read from the resource files.
#ifndef DIALOG_BOX_CACHE_H
#define DIALOG_BOX_CACHE_H

#include "abstract_resource_cache.h"
#include "bitmap_group_24.h"
#include "dialog_box_bitmaps.h"

class t_dialog_box_cache : public t_conversion_cache<t_bitmap_group_24, t_dialog_box_bitmaps>
{
public:
	t_dialog_box_cache(char const* name)
		: t_conversion_cache<t_bitmap_group_24, t_dialog_box_bitmaps>(name)
	{
	}
};

#endif
