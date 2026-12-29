#include "stdafx.h"

#include "adv_object_palette_group.h"

#include <algorithm>

#include "streambuf_operators.h"

namespace
{
	int const k_version = 0;

	typedef t_vector_set<t_adv_object_palette_group_viewer*> t_viewer_set;

	// What a viewer is told. The functions with an index or an object more are a part of the type.
	class t_notification
	{
	public:
		typedef void (t_adv_object_palette_group_viewer::*t_function)(t_adv_object_palette_group&);

		t_notification(t_function function)
			: m_function(function)
		{
		}

		void operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const
		{
			(viewer.*m_function)(group);
		}

	private:
		t_function m_function;
	};

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, int)>
	class t_index_notification
	{
	public:
		t_index_notification(int index);

		void operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const;

	private:
		int m_index;
	};

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, int)>
	t_index_notification<k_function>::t_index_notification(int index)
		: m_index(index)
	{
	}

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, int)>
	void t_index_notification<k_function>::operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const
	{
		(viewer.*k_function)(group, m_index);
	}

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, int, int)>
	class t_move_notification
	{
	public:
		t_move_notification(int old_index, int new_index);

		void operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const;

	private:
		int m_old_index;
		int m_new_index;
	};

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, int, int)>
	t_move_notification<k_function>::t_move_notification(int old_index, int new_index)
		: m_old_index(old_index),
		  m_new_index(new_index)
	{
	}

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, int, int)>
	void t_move_notification<k_function>::operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const
	{
		(viewer.*k_function)(group, m_old_index, m_new_index);
	}

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, t_adv_object_palette&)>
	class t_palette_notification
	{
	public:
		t_palette_notification(t_adv_object_palette& palette);

		void operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const;

	private:
		t_adv_object_palette& m_palette;
	};

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, t_adv_object_palette&)>
	t_palette_notification<k_function>::t_palette_notification(t_adv_object_palette& palette)
		: m_palette(palette)
	{
	}

	template <void (t_adv_object_palette_group_viewer::*k_function)(t_adv_object_palette_group&, t_adv_object_palette&)>
	void t_palette_notification<k_function>::operator()(t_adv_object_palette_group_viewer& viewer, t_adv_object_palette_group& group) const
	{
		(viewer.*k_function)(group, m_palette);
	}

	// The viewers may come and go while they are told, so this walks through a copy of the set.
	template <class t_function>
	void notify(t_viewer_set const& viewers, t_function function, t_adv_object_palette_group& group)
	{
		std::vector<t_adv_object_palette_group_viewer*>           copy(viewers.size());
		std::vector<t_adv_object_palette_group_viewer*>::iterator viewer;

		std::copy(viewers.begin(), viewers.end(), copy.begin());
		for (viewer = copy.begin(); viewer != copy.end(); ++viewer)
			function(**viewer, group);
	}
}

void t_adv_object_palette_group_viewer::on_cleared(t_adv_object_palette_group& group)
{
}

void t_adv_object_palette_group_viewer::on_clearing(t_adv_object_palette_group& group)
{
}

void t_adv_object_palette_group_viewer::on_destroyed(t_adv_object_palette_group& group)
{
}

void t_adv_object_palette_group_viewer::on_moving_palette(t_adv_object_palette_group& group, int old_index,
                                                          int new_index)
{
}

void t_adv_object_palette_group_viewer::on_palette_inserted(t_adv_object_palette_group& group, int index)
{
}

void t_adv_object_palette_group_viewer::on_palette_moved(t_adv_object_palette_group& group, int old_index,
                                                         int new_index)
{
}

void t_adv_object_palette_group_viewer::on_palette_removed(t_adv_object_palette_group& group,
                                                           t_adv_object_palette& palette)
{
}

void t_adv_object_palette_group_viewer::on_removing_palette(t_adv_object_palette_group& group, int index)
{
}

VA(0x00429b80, 0x4e)
t_adv_object_palette_group::t_adv_object_palette_group(std::string const& name)
	: m_name(name)
{
}

VA(0x00429bd0, 0x1cd)
t_adv_object_palette_group::~t_adv_object_palette_group()
{
	clear();
	notify(m_viewers, t_notification(&t_adv_object_palette_group_viewer::on_destroyed), *this);
}

VA(0x00429da0, 0x67)
void t_adv_object_palette_group::add_viewer(t_adv_object_palette_group_viewer* viewer)
{
	m_viewers.insert(viewer);
}

void t_adv_object_palette_group::clear()
{
	notify(m_viewers, t_notification(&t_adv_object_palette_group_viewer::on_clearing), *this);
	m_palettes.clear();
	notify(m_viewers, t_notification(&t_adv_object_palette_group_viewer::on_cleared), *this);
}

VA(0x00429e10, 0x11)
t_adv_object_palette& t_adv_object_palette_group::get_palette(int index) const
{
	return *m_palettes[index];
}

VA(0x00429e30, 0x17a)
void t_adv_object_palette_group::insert(int index, std::auto_ptr<t_adv_object_palette> palette)
{
	m_palettes.insert(m_palettes.begin() + index, palette);
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_group_viewer::on_palette_inserted>(index),
	       *this);
}

VA(0x00429fb0, 0x26d)
void t_adv_object_palette_group::move(int old_index, int new_index)
{
	if (old_index == new_index)
		return;
	notify(m_viewers,
	       t_move_notification<&t_adv_object_palette_group_viewer::on_moving_palette>(old_index, new_index),
	       *this);

	t_shared_ptr<t_adv_object_palette> palette = m_palettes[old_index];
	int i;

	if (old_index < new_index)
	{
		for (i = old_index; i < new_index; i++)
			m_palettes[i] = m_palettes[i + 1];
	}
	else
	{
		for (i = old_index; i > new_index; i--)
			m_palettes[i] = m_palettes[i - 1];
	}
	m_palettes[new_index] = palette;
	notify(m_viewers,
	       t_move_notification<&t_adv_object_palette_group_viewer::on_palette_moved>(old_index, new_index),
	       *this);
}

VA(0x0042a220, 0x31b)
bool t_adv_object_palette_group::read(std::streambuf& stream)
{
	std::string    name;
	t_palette_list palettes;

	try
	{
		int version = get<unsigned short>(stream);

		if (version < 0 || version > k_version)
			return false;
		stream >> name;

		unsigned int count = get<unsigned short>(stream);

		palettes.reserve(count);
		while (count > 0)
		{
			t_shared_ptr<t_adv_object_palette> palette(new t_adv_object_palette);

			if (!palette->read(stream))
				return false;
			palettes.push_back(palette);
			count--;
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	name.swap(m_name);
	palettes.swap(m_palettes);
	return true;
}

VA(0x0042a540, 0x1f4)
std::auto_ptr<t_adv_object_palette> t_adv_object_palette_group::remove(int index)
{
	notify(m_viewers,
	       t_index_notification<&t_adv_object_palette_group_viewer::on_removing_palette>(index),
	       *this);

	t_palette_list::iterator position = m_palettes.begin() + index;
	t_shared_ptr<t_adv_object_palette> palette = *position;

	m_palettes.erase(position);
	notify(m_viewers,
	       t_palette_notification<&t_adv_object_palette_group_viewer::on_palette_removed>(*palette),
	       *this);
	return palette.release();
}

VA(0x0042a740, 0xe2)
void t_adv_object_palette_group::remove_viewer(t_adv_object_palette_group_viewer* viewer)
{
	m_viewers.erase(viewer);
}

VA(0x0042a830, 0x159)
bool t_adv_object_palette_group::write(std::streambuf& stream) const
{
	try
	{
		put<unsigned short>(stream, k_version);
		stream << m_name;
		put<unsigned short>(stream, m_palettes.size());
		for (t_palette_list::const_iterator palette = m_palettes.begin(); palette != m_palettes.end(); ++palette)
		{
			if (!(*palette)->write(stream))
				return false;
		}
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}
