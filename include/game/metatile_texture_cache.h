// The textures of the terrains and the roads. Each has one or more, by their number.
#ifndef METATILE_TEXTURE_CACHE_H
#define METATILE_TEXTURE_CACHE_H

#include "cached_ptr.h"
#include "terrain.h"

class t_metatile_texture;

t_cached_ptr<t_metatile_texture> get_metatile_texture(t_road_type road_type, int texture_num);
t_cached_ptr<t_metatile_texture> get_metatile_texture(t_terrain_type terrain, int terrain_subtype, int texture_num);
int                              get_metatile_texture_count(t_road_type road_type);
int                              get_metatile_texture_count(t_terrain_type terrain, int terrain_subtype);

#endif
