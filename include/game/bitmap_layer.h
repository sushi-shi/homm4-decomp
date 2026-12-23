// One layer of an image: a picture with its name, its place in the image and its transparency.
#ifndef BITMAP_LAYER_H
#define BITMAP_LAYER_H

#include "screen_point.h"
#include "screen_rect.h"

#include <string>
#include <vector>

struct t_bitmap_line;
template <class t_pixel> class t_abstract_bitmap;

class t_bitmap_layer
{
public:
	virtual ~t_bitmap_layer();

	virtual t_bitmap_layer* adjust_brightness(int brightness) const = 0;
	virtual t_bitmap_layer* adjust_color(int red, int green, int blue, int saturation) const = 0;
	virtual t_bitmap_layer* adjust_saturation(int saturation) const = 0;
	bool                    contains(t_screen_point point) const;
	virtual t_bitmap_layer* copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const = 0;
	void                    draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const
	{
		draw(rect, bitmap, point);
	}
	int get_alpha_depth() const
	{
		return m_alpha_depth;
	}
	int get_height() const
	{
		return m_rect.height();
	}
	std::string const& get_name() const
	{
		return m_name;
	}
	t_screen_rect get_rect() const
	{
		return m_rect;
	}
	int get_width() const
	{
		return m_rect.width();
	}
	virtual void set_block_alpha();

protected:
	virtual bool data_contains(int offset) const = 0;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const = 0;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const = 0;

	std::string   m_name;
	int           m_alpha_depth; // the bits of transparency for a pixel
	t_screen_rect m_rect;

private:
	int m_unknown_28[12]; // four t_shared_array, with the pixels and the lines
};

#endif
