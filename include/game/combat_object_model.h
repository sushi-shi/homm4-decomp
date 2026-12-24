// An obstacle of the battlefield as the files have it: what the battlefield has to know, and the pictures.
//
// Evidence: the map has a virtual table of the class for each of its two bases.
#ifndef COMBAT_OBJECT_MODEL_H
#define COMBAT_OBJECT_MODEL_H

#include <streambuf>

#include "combat_object_model_base.h"
#include "image_sequence.h"

class t_combat_object_model_24 : public t_combat_object_model_base, public t_image_sequence_24
{
public:
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

#endif
