#include "precompiled.h"

#include "obstacle_brush_layer_colors.h"

#include "convert_16_bit.h"
#include "elements_of.h"
#include "enum_operators.h"

enum t_color_channel : i32
{
	k_red,
	k_green,
	k_blue,
	k_color_channel_count
};

// Red, green and blue. The first color itself is not used: layer i of `count` layers gets what lies
// (i + 1) / count of the way to the last one.
static i32 const k_first_color[k_color_channel_count] = { 0, 99, 100 };
static i32 const k_last_color[k_color_channel_count] = { 0, 253, 255 };

inline i32 interpolate(i32 const* first, i32 const* last, t_color_channel channel, i32 step, i32 count)
{
	return (last[channel] - first[channel]) * step / count + first[channel];
}

inline void clamp(i32& value)
{
	if (value > 255)
		value = 255;
	else if (value < 0)
		value = 0;
}

void build_obstacle_brush_layer_colors(i32 count, std::vector<u16>& colors)
{
	colors.clear();
	colors.reserve(count);

	for (i32 i = 0; i < count; i++)
	{
		i32 color[k_color_channel_count];

		for (t_color_channel channel = k_red; channel < ELEMENTS_OF(color); enum_incr(channel))
		{
			color[channel] = interpolate(k_first_color, k_last_color, channel, i + 1, count);
			clamp(color[channel]);
		}
		colors.insert(colors.end(), 1, convert_to_16_bit(color[k_red], color[k_green], color[k_blue]));
	}
}
