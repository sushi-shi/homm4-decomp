// A list that tells its viewers, windows as a rule, what changes in it.
#ifndef VIEWED_LIST_H
#define VIEWED_LIST_H

#include <algorithm>
#include <vector>

#include "list_viewer.h"

template <class t_type>
class t_viewed_list : public std::vector<t_type>
{
	typedef std::vector<t_type> t_base;

public:
	typedef typename t_base::iterator iterator;

	t_viewed_list();
	virtual ~t_viewed_list();

	void attach(t_list_viewer* viewer);
	void detach(t_list_viewer* viewer);
	void erase(iterator position);
	void insert(iterator position, t_type const& value);
	void push_back(t_type const& value);

private:
	std::vector<t_list_viewer*> m_viewers;
};

template <class t_type>
t_viewed_list<t_type>::t_viewed_list()
{
}

template <class t_type>
void t_viewed_list<t_type>::attach(t_list_viewer* viewer)
{
	if (std::find(m_viewers.begin(), m_viewers.end(), viewer) == m_viewers.end())
		m_viewers.push_back(viewer);
}

template <class t_type>
void t_viewed_list<t_type>::detach(t_list_viewer* viewer)
{
	std::vector<t_list_viewer*>::iterator i = std::find(m_viewers.begin(), m_viewers.end(), viewer);

	if (i != m_viewers.end())
		m_viewers.erase(i);
}

template <class t_type>
t_viewed_list<t_type>::~t_viewed_list()
{
	std::vector<t_list_viewer*>::iterator i;

	for (i = m_viewers.begin(); i != m_viewers.end(); i++)
		(*i)->detach();
}

template <class t_type>
void t_viewed_list<t_type>::erase(typename t_viewed_list<t_type>::iterator position)
{
	int                                   index = position - this->begin();
	std::vector<t_list_viewer*>::iterator i;

	t_base::erase(position);
	for (i = m_viewers.begin(); i != m_viewers.end(); i++)
		(*i)->removed(index);
}

template <class t_type>
void t_viewed_list<t_type>::insert(typename t_viewed_list<t_type>::iterator position, t_type const& value)
{
	int                                   index = position - this->begin();
	std::vector<t_list_viewer*>::iterator i;

	t_base::insert(position, value);
	for (i = m_viewers.begin(); i != m_viewers.end(); i++)
		(*i)->inserted(index);
}

template <class t_type>
void t_viewed_list<t_type>::push_back(t_type const& value)
{
	std::vector<t_list_viewer*>::iterator i;

	t_base::push_back(value);
	for (i = m_viewers.begin(); i != m_viewers.end(); i++)
		(*i)->inserted(this->size() - 1);
}

#endif
