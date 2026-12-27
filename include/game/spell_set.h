// Reading and writing of sets of spells: those of a book, a shrine or a town.
#ifndef SPELL_SET_H
#define SPELL_SET_H

#include <bitset>
#include <streambuf>

#include "fixed_ints.h"
#include "spell.h"

// Bit sets of the older versions had fewer spells.
bool read_version(std::streambuf& stream, std::bitset<k_spell_count>& spells, i32 version);
bool read(std::streambuf& stream, std::bitset<k_spell_count>& spells);
bool write(std::streambuf& stream, std::bitset<k_spell_count> const& spells);

#endif
