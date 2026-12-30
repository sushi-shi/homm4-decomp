#ifndef ENTER_STRING_H
#define ENTER_STRING_H

#include <string>

#include "fixed_ints.h"

class CWnd;

// Let the user change a line of text or a number within a range. False if the dialog was canceled.
bool enter_string(CWnd* parent, std::string& text, std::string const& title, std::string const& prompt,
                  bool can_be_empty);
bool enter_number(CWnd* parent, i32& value, std::string const& title, std::string const& prompt, i32 minimum,
                  i32 maximum);

#endif
