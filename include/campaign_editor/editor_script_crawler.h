// Visits all actions and expressions of a script: from an action that has others in it, or an
// expression, it goes on to these. A derived class does something with what it is looking for.
//
// Evidence: the class is in the type information with its three bases, and its tables show which
// kinds it has functions for. The names of the crawl overloads are ours. Each is expanded in its callers.
#ifndef EDITOR_SCRIPT_CRAWLER_H
#define EDITOR_SCRIPT_CRAWLER_H

#include "editor_script_action_visitor.h"
#include "editor_script_expression_visitor.h"

class t_editor_script_branch_action_base;
class t_editor_script_sequence_base;
template <class t_subexpression>
class t_editor_script_binary_expression;
template <class t_subexpression>
class t_editor_script_unary_expression;

class t_editor_script_crawler : public t_editor_script_action_visitor,
                                public t_editor_script_numeric_expression_visitor,
                                public t_editor_script_boolean_expression_visitor
{
public:
	using t_editor_script_action_visitor::visit;
	using t_editor_script_numeric_expression_visitor::visit;
	using t_editor_script_boolean_expression_visitor::visit;
	virtual void visit(t_editor_script_combat const& action);
	virtual void visit(t_editor_script_conditional const& action);
	virtual void visit(t_editor_script_display_text const& action);
	virtual void visit(t_editor_script_question const& action);
	virtual void visit(t_editor_script_sequence const& action);
	virtual void visit(t_editor_script_set_boolean_variable const& action);
	virtual void visit(t_editor_script_set_numeric_variable const& action);
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression);
	virtual void visit(t_editor_script_additive_expression<k_script_numeric_minus> const& expression);
	virtual void visit(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression);
	virtual void visit(t_editor_script_additive_expression<k_script_numeric_plus> const& expression);
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression);
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression);
	virtual void visit(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression);
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_equals> const& expression);
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression);
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression);
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression);
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression);
	virtual void visit(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression);
	virtual void visit(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression);

protected:
	~t_editor_script_crawler()
	{
	}

private:
	void crawl(t_editor_script_branch_action_base const& action);
	void crawl(t_editor_script_sequence_base const& action);
	void crawl(t_editor_script_binary_expression<t_editor_script_numeric_expression> const& expression);
	void crawl(t_editor_script_binary_expression<t_editor_script_boolean_expression> const& expression);
	void crawl(t_editor_script_unary_expression<t_editor_script_numeric_expression> const& expression);
	void crawl(t_editor_script_unary_expression<t_editor_script_boolean_expression> const& expression);
}; // SIZE(t_editor_script_crawler, 0xc)

#endif
