// Images in another size, for the screen.
#ifndef SCALE_BITMAP_H
#define SCALE_BITMAP_H

class t_bitmap_group;
class t_bitmap_group_24;
class t_bitmap_layer;
class t_bitmap_layer_24;

// The caller owns the new layer.
t_bitmap_layer* scale_bitmap_layer(t_bitmap_layer_24 const& layer, double scale);
// Adds all layers to the result.
void            scale_group(t_bitmap_group_24 const& group, t_bitmap_group& result, double scale);

#endif
