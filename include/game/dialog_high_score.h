// The table of the best results, once for single maps and once for campaigns.
#ifndef DIALOG_HIGH_SCORE_H
#define DIALOG_HIGH_SCORE_H

#include "bitmap_layer_window.h"
#include "owned_ptr.h"

class t_high_scores;

class t_high_score_dialog : public t_bitmap_layer_window
{
public:
	t_high_score_dialog(t_window* parent, t_high_scores& high_scores, bool show_standard);
	virtual ~t_high_score_dialog();

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_high_score_dialog, 0xcc)

#endif
