#include "stdafx.h"

#include "adv_object_palette.h"

#include <algorithm>
#include <sstream>
#include <vector>

#include "editor_adv_object.h"
#include "editor_adv_object_io.h"
#include "editor_ownable_adv_object.h"
#include "idle_processor.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"
#include "vector_set.h"

namespace
{
	// Each version of a palette came with that of its objects.
	int const           k_version_with_object_data = 1;
	int const           k_version_with_army_data = 2;
	int const           k_version_with_qualified_types = 3;
	int const           k_version = k_version_with_qualified_types;

	typedef t_vector_set<t_adv_object_palette_viewer*> t_viewer_set;

	// Makes the objects of the palettes from their texts while the program has nothing else to do.
	class t_adv_object_loader : private t_idle_processor
	{
	public:
		t_adv_object_loader();

		void add(t_adv_object_palette::t_object_node& node);

	protected:
		virtual void on_idle();

	private:
		bool                                m_is_suspended;
		t_adv_object_palette::t_object_node m_head; // of the ring; it has no object of its own
	}; // SIZE(t_adv_object_loader, 0x44)
}

inline t_adv_object_palette::t_object_node::t_object_node()
	: m_next(this),
	  m_previous(this)
{
}

inline t_adv_object_palette::t_object_node::t_object_node(std::auto_ptr<t_editor_adv_object> object)
	: m_is_old(false),
	  m_version(k_adv_object_version),
	  m_object(object),
	  m_next(this),
	  m_previous(this)
{
}

inline t_adv_object_palette::t_object_node::t_object_node(std::string const& text, bool is_old, int version)
	: m_text(text),
	  m_is_old(is_old),
	  m_version(version),
	  m_next(this),
	  m_previous(this)
{
}

inline t_adv_object_palette::t_object_node::~t_object_node()
{
	unlink();
}

// In front of another node of a ring.
inline void t_adv_object_palette::t_object_node::link(t_object_node& next)
{
	unlink();
	m_next = &next;
	m_previous = next.m_previous;
	next.m_previous = this;
	m_previous->m_next = this;
}

inline void t_adv_object_palette::t_object_node::unlink()
{
	m_next->m_previous = m_previous;
	m_previous->m_next = m_next;
	m_next = this;
	m_previous = this;
}

VA(0x00426500, 0x176)
void t_adv_object_palette::t_object_node::load()
{
	std::stringbuf buffer(m_text);

	m_object = read_editor_adv_object(buffer, k_adv_object_source_palette, m_version);
	m_text = std::string();
}

inline t_adv_object_loader::t_adv_object_loader()
	: t_idle_processor(1, k_minimum_idle_delay),
	  m_is_suspended(true)
{
}

inline void t_adv_object_loader::add(t_adv_object_palette::t_object_node& node)
{
	if (m_is_suspended)
	{
		resume_idle_processing();
		m_is_suspended = false;
	}
	node.link(m_head);
}

namespace
{
	inline t_adv_object_loader& get_loader()
	{
		static t_adv_object_loader s_loader;

		return s_loader;
	}
}

VA(0x00426730, 0x3c)
void t_adv_object_loader::on_idle()
{
	t_adv_object_palette::t_object_node& node = m_head.get_next();

	if (&node == &m_head)
	{
		suspend_idle_processing();
		m_is_suspended = true;
		return;
	}
	node.load();
	node.unlink();
}

void t_adv_object_palette_viewer::on_adv_object_inserted(t_adv_object_palette& palette, int index)
{
}

VA(0x00426770, 0x3)
void t_adv_object_palette_viewer::on_adv_object_moved(t_adv_object_palette& palette, int old_index,
                                                      int new_index)
{
}

void t_adv_object_palette_viewer::on_adv_object_removed(t_adv_object_palette& palette,
                                                        t_editor_adv_object& object)
{
}

void t_adv_object_palette_viewer::on_adv_object_replaced(t_adv_object_palette& palette, int index)
{
}

void t_adv_object_palette_viewer::on_cleared(t_adv_object_palette& palette)
{
}

void t_adv_object_palette_viewer::on_clearing(t_adv_object_palette& palette)
{
}

void t_adv_object_palette_viewer::on_destroyed(t_adv_object_palette& palette)
{
}

void t_adv_object_palette_viewer::on_moving_adv_object(t_adv_object_palette& palette, int old_index,
                                                       int new_index)
{
}

void t_adv_object_palette_viewer::on_removing_adv_object(t_adv_object_palette& palette, int index)
{
}

void t_adv_object_palette_viewer::on_replacing_adv_object(t_adv_object_palette& palette, int index)
{
}

class t_adv_object_palette::t_impl
{
public:
	t_impl(t_adv_object_palette& palette, std::string const& name);
	~t_impl();

	void                               add(std::auto_ptr<t_editor_adv_object> object);
	void                               add_viewer(t_adv_object_palette_viewer* viewer);
	void                               clear();
	void                               insert(int index, std::auto_ptr<t_editor_adv_object> object);
	void                               move(int old_index, int new_index);
	bool                               read(std::streambuf& stream);
	std::auto_ptr<t_editor_adv_object> remove(int index);
	void                               remove_viewer(t_adv_object_palette_viewer* viewer);
	std::auto_ptr<t_editor_adv_object> replace(int index, std::auto_ptr<t_editor_adv_object> object);
	bool                               write(std::streambuf& stream) const;

	typedef std::vector<t_shared_ptr<t_object_node> > t_object_list;

	t_adv_object_palette& m_palette;
	std::string           m_name;
	t_viewer_set          m_viewers;
	t_object_list         m_objects;
}; // SIZE(t_adv_object_palette::t_impl, 0x34)

namespace
{
	// What a viewer is told. The functions with an index or an object more are a part of the type.
	class t_notification
	{
	public:
		typedef void (t_adv_object_palette_viewer::*t_function)(t_adv_object_palette&);

		t_notification(t_function function)
			: m_function(function)
		{
		}

		void operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const
		{
			(viewer.*m_function)(palette);
		}

	private:
		t_function m_function;
	};

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, int)>
	class t_index_notification
	{
	public:
		t_index_notification(int index);

		void operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const;

	private:
		int m_index;
	};

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, int)>
	t_index_notification<k_function>::t_index_notification(int index)
		: m_index(index)
	{
	}

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, int)>
	void t_index_notification<k_function>::operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const
	{
		(viewer.*k_function)(palette, m_index);
	}

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, int, int)>
	class t_move_notification
	{
	public:
		t_move_notification(int old_index, int new_index);

		void operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const;

	private:
		int m_old_index;
		int m_new_index;
	};

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, int, int)>
	t_move_notification<k_function>::t_move_notification(int old_index, int new_index)
		: m_old_index(old_index),
		  m_new_index(new_index)
	{
	}

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, int, int)>
	void t_move_notification<k_function>::operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const
	{
		(viewer.*k_function)(palette, m_old_index, m_new_index);
	}

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, t_editor_adv_object&)>
	class t_object_notification
	{
	public:
		t_object_notification(t_editor_adv_object& object);

		void operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const;

	private:
		t_editor_adv_object& m_object;
	};

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, t_editor_adv_object&)>
	t_object_notification<k_function>::t_object_notification(t_editor_adv_object& object)
		: m_object(object)
	{
	}

	template <void (t_adv_object_palette_viewer::*k_function)(t_adv_object_palette&, t_editor_adv_object&)>
	void t_object_notification<k_function>::operator()(t_adv_object_palette_viewer& viewer, t_adv_object_palette& palette) const
	{
		(viewer.*k_function)(palette, m_object);
	}

	// The viewers may come and go while they are told, so this walks through a copy of the set.
	template <class t_function>
	void notify(t_viewer_set const& viewers, t_function function, t_adv_object_palette& palette)
	{
		std::vector<t_adv_object_palette_viewer*>           copy(viewers.size());
		std::vector<t_adv_object_palette_viewer*>::iterator viewer;

		std::copy(viewers.begin(), viewers.end(), copy.begin());
		for (viewer = copy.begin(); viewer != copy.end(); ++viewer)
			function(**viewer, palette);
	}

	// The objects of a palette belong to no player.
	inline void remove_owner(t_editor_adv_object* object)
	{
		t_editor_ownable_adv_object* ownable = dynamic_cast<t_editor_ownable_adv_object*>(object);

		if (ownable != NULL)
			ownable->set_owner(k_player_gray);
	}
}

inline t_adv_object_palette::t_impl::t_impl(t_adv_object_palette& palette, std::string const& name)
	: m_palette(palette),
	  m_name(name)
{
}

inline t_adv_object_palette::t_impl::~t_impl()
{
	clear();
	notify(m_viewers, t_notification(&t_adv_object_palette_viewer::on_destroyed), m_palette);
}

VA(0x00426780, 0x206)
void t_adv_object_palette::t_impl::add(std::auto_ptr<t_editor_adv_object> object)
{
	remove_owner(object.get());

	int index = m_objects.size();

	m_objects.push_back(t_shared_ptr<t_object_node>(new t_object_node(object)));
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_viewer::on_adv_object_inserted>(index),
	       m_palette);
}

inline void t_adv_object_palette::t_impl::add_viewer(t_adv_object_palette_viewer* viewer)
{
	m_viewers.insert(viewer);
}

void t_adv_object_palette::t_impl::clear()
{
	notify(m_viewers, t_notification(&t_adv_object_palette_viewer::on_clearing), m_palette);
	m_objects.clear();
	notify(m_viewers, t_notification(&t_adv_object_palette_viewer::on_cleared), m_palette);
}

VA(0x00426ab0, 0x1e6)
void t_adv_object_palette::t_impl::insert(int index, std::auto_ptr<t_editor_adv_object> object)
{
	remove_owner(object.get());
	m_objects.insert(m_objects.begin() + index, t_shared_ptr<t_object_node>(new t_object_node(object)));
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_viewer::on_adv_object_inserted>(index),
	       m_palette);
}

VA(0x00426ca0, 0x28b)
void t_adv_object_palette::t_impl::move(int old_index, int new_index)
{
	if (old_index == new_index)
		return;
	notify(m_viewers,
	       t_move_notification<&t_adv_object_palette_viewer::on_moving_adv_object>(old_index, new_index),
	       m_palette);

	t_shared_ptr<t_object_node> object = m_objects[old_index];
	int                         i;

	if (old_index < new_index)
	{
		for (i = old_index; i < new_index; i++)
			m_objects[i] = m_objects[i + 1];
	}
	else
	{
		for (i = old_index; i > new_index; i--)
			m_objects[i] = m_objects[i - 1];
	}
	m_objects[new_index] = object;
	notify(m_viewers,
	       t_move_notification<&t_adv_object_palette_viewer::on_adv_object_moved>(old_index, new_index),
	       m_palette);
}

VA(0x00426f30, 0x382)
bool t_adv_object_palette::t_impl::read(std::streambuf& stream)
{
	t_adv_object_loader& loader = get_loader();
	std::string          name;
	t_object_list        objects;

	try
	{
		int version = get<unsigned short>(stream);
		int object_version;

		if (version < 0 || version > k_version)
			return false;
		if (version >= k_version_with_qualified_types)
			object_version = k_object_version_with_qualified_type;
		else if (version >= k_version_with_army_data)
			object_version = k_object_version_with_army_data;
		else if (version >= k_version_with_object_data)
			object_version = k_object_version_with_data;
		else
			object_version = k_original_object_version;
		stream >> name;

		unsigned int count = get<unsigned short>(stream);

		objects.reserve(count);
		while (count > 0)
		{
			std::string text;

			stream >> text;

			t_shared_ptr<t_object_node> node(new t_object_node(text, version < k_version_with_qualified_types, object_version));

			objects.push_back(node);
			loader.add(*node);
			count--;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	name.swap(m_name);
	objects.swap(m_objects);
	return true;
}

VA(0x00427420, 0x1f2)
std::auto_ptr<t_editor_adv_object> t_adv_object_palette::t_impl::remove(int index)
{
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_viewer::on_removing_adv_object>(index),
	       m_palette);

	t_object_list::iterator            position = m_objects.begin() + index;
	std::auto_ptr<t_editor_adv_object> object((*position)->m_object.release());

	m_objects.erase(position);
	notify(m_viewers,
	       t_object_notification<&t_adv_object_palette_viewer::on_adv_object_removed>(*object),
	       m_palette);
	return object;
}

inline void t_adv_object_palette::t_impl::remove_viewer(t_adv_object_palette_viewer* viewer)
{
	m_viewers.erase(viewer);
}

VA(0x00427620, 0x27f)
std::auto_ptr<t_editor_adv_object>
t_adv_object_palette::t_impl::replace(int index, std::auto_ptr<t_editor_adv_object> object)
{
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_viewer::on_replacing_adv_object>(index),
	       m_palette);
	remove_owner(object.get());

	std::auto_ptr<t_editor_adv_object> old_object(m_objects[index]->m_object.release());

	m_objects[index] = t_shared_ptr<t_object_node>(new t_object_node(object));
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_viewer::on_adv_object_replaced>(index),
	       m_palette);
	return old_object;
}

// An object that nobody has asked for yet keeps its text, unless the text is of an older version.
//
// Retail bug: loading an old object here clears its text but leaves it in the loader's ring.
// When the loader gets to it, it reads the empty text and discards the object.
VA(0x004278a0, 0x2df)
bool t_adv_object_palette::t_impl::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		stream << m_name;
		put<unsigned short>(stream, m_objects.size());
		for (t_object_list::const_iterator i = m_objects.begin(); i != m_objects.end(); ++i)
		{
			std::string    text;
			t_object_node& node = **i;

			if (node.m_object.get() == NULL && node.m_is_old)
				node.load();
			if (node.m_object.get() != NULL)
			{
				std::stringbuf buffer;

				if (!write_editor_adv_object(buffer, *node.m_object))
					return false;
				text = buffer.str();
			}
			else
				text = node.m_text;
			stream << text;
		}
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}

VA(0x00427bf0, 0xb0)
t_adv_object_palette::t_adv_object_palette(std::string const& name)
	: m_impl(new t_impl(*this, name))
{
}

VA(0x00427ca0, 0x19d)
t_adv_object_palette::~t_adv_object_palette()
{
}

VA(0x00427e40, 0x5b)
void t_adv_object_palette::add(std::auto_ptr<t_editor_adv_object> object)
{
	m_impl->add(object);
}

VA(0x00427ea0, 0x67)
void t_adv_object_palette::add_viewer(t_adv_object_palette_viewer* viewer)
{
	m_impl->add_viewer(viewer);
}

VA(0x00427f10, 0x6)
std::string const& t_adv_object_palette::get_name() const
{
	return m_impl->m_name;
}

VA(0x00427f20, 0x3e)
t_editor_adv_object& t_adv_object_palette::get_object(int index) const
{
	return m_impl->m_objects[index]->get_object();
}

VA(0x00427f60, 0x27)
int t_adv_object_palette::get_object_count() const
{
	return m_impl->m_objects.size();
}

VA(0x00427f90, 0x13)
t_adv_object_palette::t_object_node& t_adv_object_palette::get_object_node(int index) const
{
	return *m_impl->m_objects[index];
}

VA(0x00427fb0, 0x60)
void t_adv_object_palette::insert(int index, std::auto_ptr<t_editor_adv_object> object)
{
	m_impl->insert(index, object);
}

VA(0x00428010, 0x14)
void t_adv_object_palette::move(int old_index, int new_index)
{
	m_impl->move(old_index, new_index);
}

VA(0x00428030, 0xf)
bool t_adv_object_palette::read(std::streambuf& stream)
{
	return m_impl->read(stream);
}

VA(0x00428040, 0x22)
std::auto_ptr<t_editor_adv_object> t_adv_object_palette::remove(int index)
{
	return m_impl->remove(index);
}

VA(0x00428070, 0xea)
void t_adv_object_palette::remove_viewer(t_adv_object_palette_viewer* viewer)
{
	m_impl->remove_viewer(viewer);
}

VA(0x00428160, 0x75)
std::auto_ptr<t_editor_adv_object> t_adv_object_palette::replace(int index,
                                                                 std::auto_ptr<t_editor_adv_object> object)
{
	return m_impl->replace(index, object);
}

VA(0x004281e0, 0xf)
bool t_adv_object_palette::write(std::streambuf& stream) const
{
	return m_impl->write(stream);
}

// Retail bug: a failed load leaves no object for the reference below.
VA(0x004281f0, 0x2c)
t_editor_adv_object& t_adv_object_palette::t_object_node::get_object()
{
	if (m_object.get() == NULL)
	{
		load();
		unlink();
	}
	return *m_object;
}
