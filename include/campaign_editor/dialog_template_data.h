#ifndef DIALOG_TEMPLATE_DATA_H
#define DIALOG_TEMPLATE_DATA_H

#include <string>

#include "cached_ptr.h"
#include "owned_ptr.h"
#include "string_table.h"
#include "uncopyable.h"
#include "vector_set.h"

// The memory of a dialog's template.
//
// Evidence: a pointer whose destructor calls operator delete by its name. The destructors of the
// dialogs that hold a pane too take the next register for it; a delete expression, as t_owned_ptr
// has it, would begin with the first register again. The name of the class and of its members are
// ours.
class t_dialog_template : private t_uncopyable
{
public:
	t_dialog_template(void* memory = NULL)
		: m_memory(memory)
	{
	}
	~t_dialog_template()
	{
		operator delete(m_memory);
	}

	DLGTEMPLATE const* get() const
	{
		return static_cast<DLGTEMPLATE const*>(m_memory);
	}
	void swap(t_dialog_template& other)
	{
		std::swap(m_memory, other.m_memory);
	}

private:
	void* m_memory;
};

// A dialog of the editor's resources, taken apart so that its texts can be replaced: the resources
// hold keys such as %ok_button, and a table of the editor's strings holds the texts for them.
//
// Evidence: the class's name stands in the type information, as the argument of the exception that
// the constructor throws. The names of the file and of all members and functions are ours; the
// object that holds them stands between default_heroes and dib_section.
class t_dialog_template_data
{
public:
	explicit t_dialog_template_data(UINT id);
	~t_dialog_template_data();

	// Writes the dialog as a template that CDialog::InitModalIndirect and CreateIndirect take.
	void               create_template(t_dialog_template& result) const;
	// The index of the control with this number, or -1.
	static int         find_item(t_dialog_template_data const& data, int id);
	int                get_item_count() const;
	std::string const& get_item_text(int index) const;
	std::string const& get_title() const;
	// False for a control whose text is the number of a resource.
	bool               item_has_text(int index) const;
	void               set_item_text(int index, std::string const& text);
	void               set_title(std::string const& title);

private:
	struct t_impl;

	t_owned_ptr<t_impl> m_impl;
};

// The table in which the keys of the dialogs are looked up.
void set_dialog_string_table(t_cached_ptr<t_string_table> table);

// Replaces the title and the text of every control by the texts that the table has for them: a text
// %key is looked up as table_name.key and then as key.
void translate(t_dialog_template_data& data, std::string const& table_name);

// The dialog of the resources with the texts of the table, as a template.
void create_dialog_template(UINT id, std::string const& table_name, t_dialog_template& result);

// The letters that the controls of the dialog have behind an ampersand, as capitals.
t_vector_set<char> get_mnemonics(t_dialog_template_data const& data);

// The text with an ampersand in front of its first letter or digit that is not taken yet; the
// letter is taken from then on.
std::string add_mnemonic(std::string const& text, t_vector_set<char>& used);

#endif
