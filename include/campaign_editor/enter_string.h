#ifndef ENTER_STRING_H
#define ENTER_STRING_H

#include <string>

class CWnd;

// Let the user change a line of text or a number within a range. False if the dialog was canceled.
//
// Evidence: the name of the file stands in the type information of its dialog's class. The names
// of the functions are ours: the first is that of the file, as with the game's dialogs.
bool enter_string(CWnd* parent, std::string& text, std::string const& title, std::string const& prompt,
                  bool can_be_empty);
bool enter_number(CWnd* parent, int& value, std::string const& title, std::string const& prompt, int minimum,
                  int maximum);

#endif
