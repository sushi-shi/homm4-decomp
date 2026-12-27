// Descriptions of the ways Direct Draw stores a pixel.
#ifndef PIXEL_FORMAT_H
#define PIXEL_FORMAT_H

#include "fixed_ints.h"

struct _DDPIXELFORMAT;

void set_16_bit(_DDPIXELFORMAT& format, i32 red_mask, i32 green_mask, i32 blue_mask);
void set_24_bit(_DDPIXELFORMAT& format);
void set_32_bit(_DDPIXELFORMAT& format);
void set_paletted(_DDPIXELFORMAT& format); // 8 bits

#endif
