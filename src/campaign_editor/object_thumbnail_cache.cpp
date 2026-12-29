#include "va.h"

#include "object_thumbnail_cache.h"

#include <list>
#include <memory>

#include "create_object_thumbnail.h"
#include "owned_ptr.h"

namespace
{

class t_thumbnail_cache_data : public t_abstract_cache_data<t_abstract_bitmap<unsigned short> >
{
public:
	t_thumbnail_cache_data(t_handler_1<t_editor_adv_object const*&> get_object, bool is_selected, t_screen_point size);
	virtual ~t_thumbnail_cache_data();

protected:
	virtual void                               add_reference();
	virtual t_abstract_bitmap<unsigned short>* do_get(t_progress_handler* handler);
	virtual void                               remove_reference();

private:
	typedef std::list<t_thumbnail_cache_data*> t_list;

	enum
	{
		k_max_unused = 100
	};

	void remove_from_unused();

	// What no window shows, with that of the last one in front. The list exists as long as an
	// object of the class does.
	static int      s_count; // of the objects of the class
	static t_list*  s_unused;
	static unsigned s_unused_count;

	t_screen_point                                  m_size;
	t_handler_1<t_editor_adv_object const*&>        m_get_object;
	bool                                            m_is_selected;
	int                                             m_reference_count;
	t_owned_ptr<t_abstract_bitmap<unsigned short> > m_bitmap;
	t_list::iterator                                m_position; // the end of the list if it is not there
}; // SIZE(t_thumbnail_cache_data, 0x28)

DATA_AT(0x00848e50)
int t_thumbnail_cache_data::s_count = 0;
DATA_AT(0x00848e54)
t_thumbnail_cache_data::t_list* t_thumbnail_cache_data::s_unused = NULL;
DATA_AT(0x00848e58)
unsigned t_thumbnail_cache_data::s_unused_count = 0;

} // namespace

inline void t_thumbnail_cache_data::remove_from_unused()
{
	s_unused->erase(m_position);
	s_unused_count--;
	m_position = s_unused->end();
}

VA(0x00601290, 0x104)
t_thumbnail_cache_data::t_thumbnail_cache_data(t_handler_1<t_editor_adv_object const*&> get_object, bool is_selected,
                                               t_screen_point size)
	: m_size(size), m_get_object(get_object), m_is_selected(is_selected), m_reference_count(0)
{
	if (s_count++ == 0)
		s_unused = new t_list;
	m_position = s_unused->end();
}

VA(0x006013e0, 0x12d)
t_thumbnail_cache_data::~t_thumbnail_cache_data()
{
	if (m_position != s_unused->end())
		remove_from_unused();
	if (--s_count == 0)
	{
		delete s_unused;
		s_unused = NULL;
	}
}

VA(0x00601510, 0x5a)
void t_thumbnail_cache_data::add_reference()
{
	if (m_reference_count == 0 && m_position != s_unused->end())
		remove_from_unused();
	m_reference_count++;
}

VA(0x00601570, 0x58)
t_abstract_bitmap<unsigned short>* t_thumbnail_cache_data::do_get(t_progress_handler* handler)
{
	if (m_bitmap.get() == NULL)
	{
		t_editor_adv_object const* object = NULL;

		m_get_object(object);
		m_bitmap = create_object_thumbnail(*object, m_is_selected, m_size);
	}
	return m_bitmap.get();
}

VA(0x006015d0, 0xd0)
void t_thumbnail_cache_data::remove_reference()
{
	if (--m_reference_count != 0)
		return;
	s_unused->push_front(this);
	s_unused_count++;
	m_position = s_unused->begin();
	if (s_unused_count > k_max_unused)
	{
		t_thumbnail_cache_data* oldest = s_unused->back();

		oldest->remove_from_unused();
		oldest->m_bitmap.reset();
	}
}

VA(0x006016a0, 0xb2)
t_thumbnail_cache::t_thumbnail_cache(t_handler_1<t_editor_adv_object const*&> get_object, bool is_selected, t_screen_point size)
	: t_abstract_cache<t_abstract_bitmap<unsigned short> >(new t_thumbnail_cache_data(get_object, is_selected, size))
{
}
