// The table of the best results.
#ifndef DIALOG_HIGH_SCORE_H
#define DIALOG_HIGH_SCORE_H

#include "window.h"

class t_high_scores;

class t_high_score_dialog : public t_window
{
public:
	class t_impl;

	t_high_score_dialog(t_window* parent, t_high_scores& scores, bool show_standard);
	~t_high_score_dialog();

private:
	std::auto_ptr<t_impl> m_impl;
};

#endif
