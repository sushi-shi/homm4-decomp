// One layer of an image: a picture with its name, its place in the image and its transparency.
#ifndef BITMAP_LAYER_H
#define BITMAP_LAYER_H

#include "pixel_24.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "shared_array.h"

#include <streambuf>
#include <string>
#include <vector>

template <class t_pixel> class t_abstract_bitmap;
class t_progress_handler;

// The pixels that a line of a layer stores, from left to right. Those outside are transparent.
struct t_bitmap_row
{
	int get_width() const
	{
		return right - left;
	}

	unsigned short left;
	unsigned short right;
	int            offset; // of the first pixel in the data
}; // SIZE(t_bitmap_row, 0x8)

// A part of a line, in the coordinates of the image.
struct t_bitmap_line
{
	int left;
	int right;
};

int const k_opaque_alpha = 15; // an opacity of so much covers what is there
int const k_alpha_bits = 4;    // of a pixel in a mask, two in a byte; a depth of 1 has no shades
// A layer with one bit of transparency does not draw the pixels of this color of its
// table. The name is ours.
int const k_transparent_pixel = 0;

class t_bitmap_layer
{
public:
	virtual ~t_bitmap_layer();

	// 256 changes nothing.
	virtual t_bitmap_layer* adjust_brightness(int brightness) const = 0;
	// Moves the hue toward another one: by all of the way for an amount of 256.
	virtual t_bitmap_layer* adjust_color(int hue, int hue_amount, int saturation, int brightness) const = 0;
	virtual t_bitmap_layer* adjust_saturation(int saturation) const = 0;
	bool                    contains(t_screen_point point) const;
	// A layer of its own from what lies on the lines, the first of which is at the origin.
	virtual t_bitmap_layer* copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const = 0;
	void draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const;
	void draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap) const;
	void draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const;
	// All of it, from its own place.
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap) const;
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const;
	void draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const;
	int get_alpha_depth() const
	{
		return m_alpha_depth;
	}
	unsigned char* get_alpha_mask() const
	{
		return m_alpha_mask.get();
	}
	int                get_data_size() const;
	std::string const& get_name() const
	{
		return m_name;
	}
	int get_height() const
	{
		return m_rect.height();
	}
	t_screen_rect get_rect() const
	{
		return m_rect;
	}
	t_bitmap_row const* get_row(int row) const
	{
		return m_rows.get() + row;
	}
	int get_width() const
	{
		return m_rect.width();
	}
	void offset(t_screen_point distance)
	{
		m_rect += distance;
	}
	virtual void set_block_alpha();
	void         set_name(std::string const& name)
	{
		m_name = name;
	}

protected:
	virtual bool data_contains(int offset) const = 0;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const = 0;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const = 0;

	std::string                   m_name;
	int                           m_alpha_depth; // bits of transparency for a pixel: 0, 1 or k_alpha_bits
	t_screen_rect                 m_rect;
	t_shared_array<t_bitmap_row>  m_rows;
	t_shared_array<unsigned char> m_alpha_mask;  // 4 bits for a pixel, the first one in the lower half of a byte
	t_shared_array<unsigned char> m_block_alpha; // 2 bits for 32 pixels: what set_block_alpha found
}; // SIZE(t_bitmap_layer, 0x4c)

inline void t_bitmap_layer::draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const
{
	draw(rect, bitmap, point);
}

inline void t_bitmap_layer::draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap) const
{
	draw(rect, bitmap, t_screen_point(0, 0));
}

inline void t_bitmap_layer::draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const
{
	if (opacity == 0)
		return;
	if (opacity == k_opaque_alpha)
		draw(rect, bitmap, point);
	else
		draw(rect, bitmap, point, opacity);
}

inline void t_bitmap_layer::draw_to(t_abstract_bitmap<unsigned short>& bitmap) const
{
	draw(m_rect, bitmap, m_rect.top_left());
}

inline void t_bitmap_layer::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const
{
	draw(m_rect, bitmap, point + m_rect.top_left());
}

inline void t_bitmap_layer::draw_to(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const
{
	draw_to(m_rect, bitmap, point + m_rect.top_left(), opacity);
}

// In the colors of the screen. Its transparency has 0 or 4 bits: no color stands for "transparent".
class t_bitmap_layer_16 : public t_bitmap_layer
{
public:
	t_bitmap_layer_16(std::string const& name, t_screen_rect const& rect, int alpha_depth, t_bitmap_row const rows[],
	                  t_shared_array<unsigned short>& data, t_shared_array<unsigned char>& alpha_mask);

	virtual t_bitmap_layer* adjust_brightness(int brightness) const;
	virtual t_bitmap_layer* adjust_color(int hue, int hue_amount, int saturation, int brightness) const;
	virtual t_bitmap_layer* adjust_saturation(int saturation) const;
	virtual t_bitmap_layer* copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const;

protected:
	virtual bool data_contains(int offset) const;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const;

	t_shared_array<unsigned short> m_data;
}; // SIZE(t_bitmap_layer_16, 0x58)

// With a table of colors. The color 0 is transparent in a layer with one bit of transparency.
class t_paletted_layer : public t_bitmap_layer
{
public:
	unsigned char* get_data() const
	{
		return m_data.get();
	}

protected:
	virtual bool data_contains(int offset) const;

	t_shared_array<unsigned char> m_data;
}; // SIZE(t_paletted_layer, 0x58)

// As the files store it.
class t_bitmap_layer_24 : public t_paletted_layer
{
public:
	virtual t_bitmap_layer*        adjust_brightness(int brightness) const;
	virtual t_bitmap_layer*        adjust_color(int hue, int hue_amount, int saturation, int brightness) const;
	virtual t_bitmap_layer*        adjust_saturation(int saturation) const;
	virtual t_bitmap_layer*        copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const;
	std::vector<t_pixel_24> const& get_palette() const
	{
		return m_palette;
	}
	void init(std::string const& name, t_screen_rect const& rect, int alpha_depth, std::vector<t_pixel_24> const& palette,
	          t_bitmap_row const rows[], unsigned char const data[], unsigned char const alpha_mask[]);
	void init(std::string const& name, t_screen_rect const& rect, int alpha_depth, std::vector<t_pixel_24> const& palette,
	          t_bitmap_row const rows[], t_shared_array<unsigned char>& data, t_shared_array<unsigned char>& alpha_mask);
	bool read(std::streambuf& stream, t_progress_handler* handler);
	bool write(std::streambuf& stream) const;

protected:
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const;

	std::vector<t_pixel_24> m_palette;
}; // SIZE(t_bitmap_layer_24, 0x68)

class t_paletted_16_layer : public t_paletted_layer
{
public:
	t_paletted_16_layer(t_bitmap_layer_24 const& layer);
	t_paletted_16_layer(std::string const& name, t_screen_rect const& rect, int alpha_depth,
	                    std::vector<unsigned short> const& palette, t_bitmap_row const rows[],
	                    t_shared_array<unsigned char>& data, t_shared_array<unsigned char>& alpha_mask);

	virtual t_bitmap_layer* adjust_brightness(int brightness) const;
	virtual t_bitmap_layer* adjust_color(int hue, int hue_amount, int saturation, int brightness) const;
	virtual t_bitmap_layer* adjust_saturation(int saturation) const;
	virtual t_bitmap_layer* copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const;

protected:
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const;
	virtual void draw(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int opacity) const;

	std::vector<unsigned short> m_palette;
}; // SIZE(t_paletted_16_layer, 0x68)

#endif
