// The controls for an expression of a script: the choice of its kind, whose dialogs it opens.
//
// Evidence: the class and the name of the file are in the type information. The names of the
// function and of the members are ours.
#ifndef CREATE_SCRIPT_EXPRESSION_H
#define CREATE_SCRIPT_EXPRESSION_H

#include <memory>

#include "editor_script_expression.h"
#include "owned_ptr.h"
#include "script_context_type.h"

class t_edit_script_context_info;

// A dialog inside of another one.
template <class t_expression>
class t_script_expression_pane : public CDialog
{
public:
	virtual std::auto_ptr<t_expression> get_expression() const = 0; // a copy
}; // SIZE(t_script_expression_pane, 0x5c)

typedef t_script_expression_pane<t_editor_script_boolean_expression> t_script_boolean_expression_pane;
typedef t_script_expression_pane<t_editor_script_numeric_expression> t_script_numeric_expression_pane;

std::auto_ptr<t_script_boolean_expression_pane> create_script_expression_pane(CWnd* parent, t_script_context script_context,
                                                                              t_edit_script_context_info const& context,
                                                                              t_editor_script_boolean_expression const& expression);

// Returns true if the maker accepted a different expression.
bool edit_script_expression(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
                            t_owned_ptr<t_editor_script_boolean_expression>& expression);

std::auto_ptr<t_script_numeric_expression_pane> create_script_expression_pane(CWnd* parent, t_script_context script_context,
                                                                              t_edit_script_context_info const& context,
                                                                              t_editor_script_numeric_expression const& expression);
bool edit_script_expression(CWnd* parent, t_script_context script_context, t_edit_script_context_info const& context,
                            t_owned_ptr<t_editor_script_numeric_expression>& expression);

#endif
