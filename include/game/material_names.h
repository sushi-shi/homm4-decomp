#ifndef MATERIAL_NAMES_H
#define MATERIAL_NAMES_H

#include <string>

#include "external_string.h"
#include "material.h"

class t_external_string;

extern t_external_string const k_material_name[k_material_count];

std::string const& get_material_name(t_material material);

#endif
