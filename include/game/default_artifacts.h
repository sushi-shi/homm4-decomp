// The artifacts of the game as its tables describe them.
#ifndef DEFAULT_ARTIFACTS_H
#define DEFAULT_ARTIFACTS_H

#include <streambuf>

class t_artifact;

bool read_from_map(std::streambuf& stream, t_artifact& artifact);

#endif
