#ifndef DIALOG_TEMPLATE_DATA_H
#define DIALOG_TEMPLATE_DATA_H

#include <string>

#include "owned_ptr.h"

// A dialog of the editor's resources, taken apart so that its texts can be replaced: the resources
// hold keys such as %ok_button, and a table of the editor's strings holds the texts for them.
//
// Evidence: the class's name stands in the type information, as the argument of the exception that
// the constructor throws. The names of the file and of all members and functions are ours; the
// object that holds them stands between default_heroes and dib_section. Only what other objects
// call is declared so far.
class t_dialog_template_data
{
public:
	explicit t_dialog_template_data(UINT id);
	~t_dialog_template_data();

	// Writes the dialog as a template that CDialog::InitModalIndirect and CreateIndirect take.
	void               create_template(t_owned_ptr<DLGTEMPLATE>& result) const;
	std::string const& get_title() const;
	void               set_title(std::string const& title);

private:
	struct t_impl;

	t_impl* m_impl;
};

// Replaces the title and the text of every control by the texts that the table has for them.
void translate(t_dialog_template_data& data, std::string const& table_name);

// The dialog of the resources with the texts of the table, as a template.
void create_dialog_template(UINT id, std::string const& table_name, t_owned_ptr<DLGTEMPLATE>& result);

#endif
