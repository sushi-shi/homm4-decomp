// A color as hue, saturation and brightness, for changing one of them.
#ifndef HUE_PIXEL_H
#define HUE_PIXEL_H

#include "convert_16_bit.h"
#include "pixel_24.h"

// With these amounts a color stays as it is. Less is grayer or darker.
int const k_normal_saturation = 256;
int const k_normal_brightness = 256;

#pragma pack(push, 1)
class t_hue_pixel
{
public:
	void           adjust_brightness(int amount);              // k_normal_brightness changes nothing, more is brighter
	void           adjust_hue(int hue, int amount);            // moves toward a hue: by all of the way for 256
	void           adjust_saturation(int amount);              // k_normal_saturation changes nothing
	unsigned short get_color() const;
	t_pixel_24     get_pixel_24() const;
	void           set_color(int red, int green, int blue);
	void           set_color(unsigned short color)
	{
		set_color(red_channel(color), green_channel(color), blue_channel(color));
	}

protected:
	// On the circle of the hues each color stays at its highest or lowest value for a third of the
	// way and goes from one to the other on a sixth. The highest is m_brightness, and the more
	// saturation, the farther below it lies the lowest:
	//
	//     m_hue    0         128       256       384       512       640       768
	//              red       yellow    green     cyan      blue      magenta   red
	//     red      | highest | falls   | lowest  | lowest  | rises   | highest |
	//     green    | rises   | highest | highest | falls   | lowest  | lowest  |
	//     blue     | lowest  | lowest  | rises   | highest | highest | falls   |
	unsigned char m_brightness;
	short         m_hue;                 // 0 is red, 256 is green and 512 is blue, in a circle of 768
	unsigned char m_saturation;
};
#pragma pack(pop)

#endif
