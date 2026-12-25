#include "precompiled.h"

#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "external_string.h"

#include "va.h"

// The dialog in which a player pays for the return of dead heroes.
//
// Dead in retail (never called): the linker has dropped the functions of the dialog, which the build of October 2002 still
// has. Only what it makes at the start of the program is left.

DATA(0x00ab9c50)
static t_bitmap_group_cache k_bitmaps("dialog.resurrect");

DATA(0x00ab9c38)
static t_external_string const k_text_instructions("resurrect_instructions.misc");
