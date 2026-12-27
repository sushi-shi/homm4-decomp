// The textures of the terrains and the roads. Each has one or more, by their number.
#ifndef METATILE_TEXTURE_CACHE_H
#define METATILE_TEXTURE_CACHE_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "terrain.h"

class t_metatile_texture;

t_cached_ptr<t_metatile_texture> get_metatile_texture(t_road_type road_type, i32 texture_num);
t_cached_ptr<t_metatile_texture> get_metatile_texture(t_terrain_type terrain, i32 terrain_subtype, i32 texture_num);
i32                              get_metatile_texture_count(t_road_type road_type);
i32                              get_metatile_texture_count(t_terrain_type terrain, i32 terrain_subtype);

#endif
