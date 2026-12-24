// The numbers that a map gives its objects, in a saved game. 0 for no object.
#ifndef ADVENTURE_OBJECT_GLOBAL_ID_H
#define ADVENTURE_OBJECT_GLOBAL_ID_H

#include <streambuf>

unsigned int read_adventure_global_id(std::streambuf& stream);
void         write_adventure_global_id(std::streambuf& stream, unsigned int id);

#endif
