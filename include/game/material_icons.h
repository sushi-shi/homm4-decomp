// The pictures of the materials.
#ifndef MATERIAL_ICONS_H
#define MATERIAL_ICONS_H

#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "cached_ptr.h"
#include "material.h"

extern t_bitmap_group_cache g_material_icons; // one layer for each material

extern t_bitmap_group_cache const k_large_material_bitmaps; // the same, 64 pixels high

t_cached_ptr<t_bitmap_layer> get_material_icon(t_material material);

#endif
