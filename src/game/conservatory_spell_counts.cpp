// Evidence: the table stands alone in .rdata, between the sections of compressed_filter and those
// of convert_16_bit. There Complete has an object that the debug build lacks, between configuration
// and continuous_event. The names are ours.
#include "precompiled.h"

#include "conservatory_spell_counts.h"

#include "va.h"

DATA(0x009845a0)
int const k_conservatory_spell_counts[k_conservatory_level_count] = { 2, 2, 2, 2, 1 };
