// Images in another size.
#ifndef SCALE_BITMAP_H
#define SCALE_BITMAP_H

class t_bitmap_group;
class t_bitmap_group_24;

void scale_group(t_bitmap_group_24 const& group, t_bitmap_group& result, double scale);

#endif
