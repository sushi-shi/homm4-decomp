// Which addition to the game is installed.
#ifndef INSTALLED_EXPANSION_H
#define INSTALLED_EXPANSION_H

#include "expansion_version.h"

class t_external_string;

// A t_expansion_version, and in this program always k_winds_of_war.
int get_installed_expansion();

// The text "x2_required_error".
extern t_external_string const k_text_x2_required_error;

#endif
