#include "precompiled.h"

#include "hue_pixel.h"

#include <stdlib.h>

static int const k_hue_green = 0x100;
static int const k_hue_blue = 0x200;
static int const k_hue_range = 0x300;

VA(0x00748290, 0x36)
void t_hue_pixel::adjust_brightness(int amount)
{
	if (amount < k_normal_brightness)
		m_brightness = m_brightness * amount >> 8;
	else if (amount > k_normal_brightness)
		m_brightness = 255 - ((255 - m_brightness) << 8) / amount;
}

// Retail bug: the two ways are the same. So the color never changes over the end of the circle,
// also where that is the shorter way.
VA(0x007482d0, 0x75)
void t_hue_pixel::adjust_hue(int hue, int amount)
{
	if (amount == 0)
		return;

	int difference = hue - m_hue;

	if (abs(difference) > k_hue_range / 2)
	{
		difference = m_hue - hue;
		m_hue -= difference * amount >> 8;
	}
	else
		m_hue += difference * amount >> 8;
	if (m_hue < 0)
		m_hue += k_hue_range;
	if (m_hue > k_hue_range)
		m_hue -= k_hue_range;
}

VA(0x00748350, 0x3a)
void t_hue_pixel::adjust_saturation(int amount)
{
	if (amount < k_normal_saturation)
		m_saturation = m_saturation * amount >> 8;
	else if (amount > k_normal_saturation)
		m_saturation = 255 - ((255 - m_saturation) << 8) / amount;
}

VA(0x00748390, 0x148)
unsigned short t_hue_pixel::get_color() const
{
	int brightness = m_brightness;
	int saturation = m_saturation;
	int red;
	int green;
	int blue;

	if (saturation == 0)
		return convert_to_16_bit(brightness, brightness, brightness);

	int hue = m_hue;
	int range = brightness * saturation / 255;
	int minimum = brightness - range;

	switch (hue >> 7)
	{
	case 0:
		red = brightness;
		blue = minimum;
		green = minimum + (hue * range >> 7);
		break;
	case 1:
		green = brightness;
		blue = minimum;
		red = minimum - ((hue - k_hue_green) * range >> 7);
		break;
	case 2:
		green = brightness;
		red = minimum;
		blue = minimum + ((hue - k_hue_green) * range >> 7);
		break;
	case 3:
		blue = brightness;
		red = minimum;
		green = minimum - ((hue - k_hue_blue) * range >> 7);
		break;
	case 4:
		blue = brightness;
		green = minimum;
		red = minimum + ((hue - k_hue_blue) * range >> 7);
		break;
	case 5:
		red = brightness;
		green = minimum;
		blue = minimum - ((hue - k_hue_range) * range >> 7);
		break;
	}
	return convert_to_16_bit(red, green, blue);
}

// Retail bug: a gray gets the bits of its color of 16 bits as if they were the 24.
VA(0x007484e0, 0x170)
t_pixel_24 t_hue_pixel::get_pixel_24() const
{
	int brightness = m_brightness;
	int saturation = m_saturation;
	int red;
	int green;
	int blue;

	if (saturation == 0)
		return convert_to_16_bit(brightness, brightness, brightness);

	int hue = m_hue;
	int range = brightness * saturation / 255;
	int minimum = brightness - range;

	switch (hue >> 7)
	{
	case 0:
		red = brightness;
		blue = minimum;
		green = minimum + (hue * range >> 7);
		break;
	case 1:
		green = brightness;
		blue = minimum;
		red = minimum - ((hue - k_hue_green) * range >> 7);
		break;
	case 2:
		green = brightness;
		red = minimum;
		blue = minimum + ((hue - k_hue_green) * range >> 7);
		break;
	case 3:
		blue = brightness;
		red = minimum;
		green = minimum - ((hue - k_hue_blue) * range >> 7);
		break;
	case 4:
		blue = brightness;
		green = minimum;
		red = minimum + ((hue - k_hue_blue) * range >> 7);
		break;
	case 5:
		red = brightness;
		green = minimum;
		blue = minimum - ((hue - k_hue_range) * range >> 7);
		break;
	}
	return t_pixel_24(red, green, blue);
}

VA(0x00748650, 0xc6)
void t_hue_pixel::set_color(int red, int green, int blue)
{
	int maximum = red;
	int minimum = red;
	int range;

	if (red < green)
		maximum = green;
	else
		minimum = green;
	if (maximum < blue)
		maximum = blue;
	if (minimum > blue)
		minimum = blue;
	range = maximum - minimum;
	m_brightness = maximum;
	if (maximum == 0)
		m_saturation = 0;
	else
		m_saturation = range * 255 / maximum;
	if (range == 0)
		m_hue = 0;
	else if (blue == maximum)
	{
		m_hue = ((red - green) << 7) / range + k_hue_blue;
		if (m_hue == k_hue_range)
			m_hue = 0;
	}
	else if (green == maximum)
		m_hue = ((blue - red) << 7) / range + k_hue_green;
	else
	{
		m_hue = ((green - blue) << 7) / range;
		if (m_hue < 0)
			m_hue += k_hue_range;
	}
}
