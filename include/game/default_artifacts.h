// The artifacts of the game as its tables describe them.
#ifndef DEFAULT_ARTIFACTS_H
#define DEFAULT_ARTIFACTS_H

#include <streambuf>

#include "artifact.h"
#include "hero_class.h"

bool read_from_map(std::streambuf& stream, t_artifact& artifact);
t_artifact get_class_ability(t_hero_class hero_class); // what a hero of the class can do, as an artifact

#endif
