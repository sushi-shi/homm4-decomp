// How far the walls of a town are built.
#ifndef TOWN_IMAGE_LEVEL_H
#define TOWN_IMAGE_LEVEL_H

#include "fixed_ints.h"

enum t_town_image_level : i32
{
	k_town_image_village,
	k_town_image_fort,
	k_town_image_citadel,
	k_town_image_castle,
	k_town_image_level_count
};

#endif
