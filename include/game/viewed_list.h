// A list that tells its viewers, windows as a rule, what changes in it.
//
// Evidence: only the layout is described.
#ifndef VIEWED_LIST_H
#define VIEWED_LIST_H

#include <vector>

class t_list_viewer;

template <class t_type>
class t_viewed_list : public std::vector<t_type>
{
public:
	virtual ~t_viewed_list();

private:
	std::vector<t_list_viewer*> m_viewers;
};

#endif
