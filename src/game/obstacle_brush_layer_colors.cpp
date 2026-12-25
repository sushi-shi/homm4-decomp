#include "precompiled.h"

#include "obstacle_brush_layer_colors.h"

#include "convert_16_bit.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "va.h"

enum t_color_channel
{
	k_red,
	k_green,
	k_blue,
	k_color_channel_count
};

// Red, green and blue. The first color itself is not used: layer i of `count` layers gets what lies
// (i + 1) / count of the way to the last one.
DATA(0x0098d940)
static int const k_first_color[k_color_channel_count] = { 0, 99, 100 };
DATA(0x0098d94c)
static int const k_last_color[k_color_channel_count] = { 0, 253, 255 };

// Evidence: the calls that the game keeps show that three small functions stood in the
// loop. enum_incr is proven elsewhere; the other two, their names and that the channel is
// an enumeration are ours.
inline int interpolate(int const* first, int const* last, t_color_channel channel, int step, int count)
{
	return (last[channel] - first[channel]) * step / count + first[channel];
}

inline void clamp(int& value)
{
	if (value > 255)
		value = 255;
	else if (value < 0)
		value = 0;
}

VA(0x007c8510, 0x293)
void build_obstacle_brush_layer_colors(int count, std::vector<unsigned short>& colors)
{
	colors.clear();
	colors.reserve(count);

	for (int i = 0; i < count; i++)
	{
		int color[k_color_channel_count];

		for (t_color_channel channel = k_red; channel < ELEMENTS_OF(color); enum_incr(channel))
		{
			color[channel] = interpolate(k_first_color, k_last_color, channel, i + 1, count);
			clamp(color[channel]);
		}
		colors.insert(colors.end(), 1, convert_to_16_bit(color[k_red], color[k_green], color[k_blue]));
	}
}
