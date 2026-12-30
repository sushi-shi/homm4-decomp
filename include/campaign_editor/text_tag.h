// The numbers that stand in front of each text in the file for translators. The number is made of
// the names of everything that the text belongs to, so a file that belongs to another map or that
// has lost a line is noticed.
#ifndef TEXT_TAG_H
#define TEXT_TAG_H

#include <iosfwd>
#include <string>

#include "fixed_ints.h"
#include "compute_crc.h"

typedef u32 t_text_tag;

t_text_tag make_text_tag(char const* name);
t_text_tag make_text_tag(char const* name, t_text_tag parent);
t_text_tag make_text_tag(std::string const& name, t_text_tag parent);
void write_text_tag(std::ostream& stream, t_text_tag tag);
void read_text_tag(std::istream& stream, t_text_tag tag); // throw( t_import_text_error ) if it is another

#endif
