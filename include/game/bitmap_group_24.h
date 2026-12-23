// An image as it stands in the resource files, with colors of 24 bits.
#ifndef BITMAP_GROUP_24_H
#define BITMAP_GROUP_24_H

#include "bitmap_layer.h"
#include "pixel_24.h"
#include "screen_point.h"
#include "screen_rect.h"

#include <streambuf>
#include <vector>

class t_progress_handler;

// A layer whose pixels are numbers of colors.
class t_paletted_layer : public t_bitmap_layer
{
protected:
	virtual bool data_contains(int offset) const;
};

class t_bitmap_layer_24 : public t_paletted_layer
{
public:
	virtual t_bitmap_layer* adjust_brightness(int brightness) const;
	virtual t_bitmap_layer* adjust_color(int red, int green, int blue, int saturation) const;
	virtual t_bitmap_layer* adjust_saturation(int saturation) const;
	virtual t_bitmap_layer* copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const;
	bool                    read(std::streambuf& stream, t_progress_handler* handler = 0);
	bool                    write(std::streambuf& stream) const;

protected:
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const;

	std::vector<t_pixel_24> m_palette;
};

class t_bitmap_group_24 : public std::vector<t_bitmap_layer_24>
{
public:
	t_screen_rect get_rect() const;
	void          offset(t_screen_point distance);
	bool          read(std::streambuf& stream, t_progress_handler* handler = 0);
	bool          write(std::streambuf& stream) const;
};

#endif
