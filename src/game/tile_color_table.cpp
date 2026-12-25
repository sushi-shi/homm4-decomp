#include "precompiled.h"

#include "tile_color_table.h"

#include "convert_16_bit.h"
#include "va.h"

enum
{
	k_red,
	k_green,
	k_blue,
	k_color_channel_count
};

// From a dark green blue to a light one.
DATA(0x0098d940)
static int const k_first_color[k_color_channel_count] = { 0, 99, 100 };
DATA(0x0098d94c)
static int const k_last_color[k_color_channel_count] = { 0, 253, 255 };

VA(0x007c8510, 0x293)
void build_tile_color_table(int count, std::vector<unsigned short>& colors)
{
	colors.clear();
	colors.reserve(count);

	for (int i = 0; i < count; i++)
	{
		int color[k_color_channel_count];

		for (unsigned int channel = 0; channel < k_color_channel_count; channel++)
		{
			color[channel] = (k_last_color[channel] - k_first_color[channel]) * (i + 1) / count + k_first_color[channel];
			if (color[channel] > 255)
				color[channel] = 255;
			else if (color[channel] < 0)
				color[channel] = 0;
		}
		colors.insert(colors.end(), 1, convert_to_16_bit(color[k_red], color[k_green], color[k_blue]));
	}
}
