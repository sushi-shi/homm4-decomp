#include "fixed_ints.h"
#include "adv_object_palette_metagroup.h"

#include <algorithm>
#include <fstream>

#include "expansion_version.h"
#include "installed_expansion.h"
#include "platform/file.h"
#include "streambuf_operators.h"

namespace
{
	i32 const k_version_with_expansion = 1;
	i32 const k_version = k_version_with_expansion;

	typedef t_vector_set<t_adv_object_palette_metagroup_viewer*> t_viewer_set;

	// What a viewer is told. The functions with an index or an object more are a part of the type.
	class t_notification
	{
	public:
		typedef void (t_adv_object_palette_metagroup_viewer::*t_function)(t_adv_object_palette_metagroup&);

		t_notification(t_function function)
			: m_function(function)
		{
		}

		void operator()(t_adv_object_palette_metagroup_viewer& viewer,
		              t_adv_object_palette_metagroup& metagroup) const
		{
			(viewer.*m_function)(metagroup);
		}

	private:
		t_function m_function;
	};

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, i32)>
	class t_index_notification
	{
	public:
		t_index_notification(i32 index);

		void operator()(t_adv_object_palette_metagroup_viewer& viewer,
		              t_adv_object_palette_metagroup& metagroup) const;

	private:
		i32 m_index;
	};

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, i32)>
	t_index_notification<k_function>::t_index_notification(i32 index)
		: m_index(index)
	{
	}

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, i32)>
	void t_index_notification<k_function>::operator()(t_adv_object_palette_metagroup_viewer& viewer,
	              t_adv_object_palette_metagroup& metagroup) const
	{
		(viewer.*k_function)(metagroup, m_index);
	}

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, i32, i32)>
	class t_move_notification
	{
	public:
		t_move_notification(i32 old_index, i32 new_index);

		void operator()(t_adv_object_palette_metagroup_viewer& viewer,
		              t_adv_object_palette_metagroup& metagroup) const;

	private:
		i32 m_old_index;
		i32 m_new_index;
	};

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, i32, i32)>
	t_move_notification<k_function>::t_move_notification(i32 old_index, i32 new_index)
		: m_old_index(old_index),
		  m_new_index(new_index)
	{
	}

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, i32, i32)>
	void t_move_notification<k_function>::operator()(t_adv_object_palette_metagroup_viewer& viewer,
	              t_adv_object_palette_metagroup& metagroup) const
	{
		(viewer.*k_function)(metagroup, m_old_index, m_new_index);
	}

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&,
	                                                                  t_adv_object_palette_group&)>
	class t_group_notification
	{
	public:
		t_group_notification(t_adv_object_palette_group& group);

		void operator()(t_adv_object_palette_metagroup_viewer& viewer,
		              t_adv_object_palette_metagroup& metagroup) const;

	private:
		t_adv_object_palette_group& m_group;
	};

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, t_adv_object_palette_group&)>
	t_group_notification<k_function>::t_group_notification(t_adv_object_palette_group& group)
		: m_group(group)
	{
	}

	template <void (t_adv_object_palette_metagroup_viewer::*k_function)(t_adv_object_palette_metagroup&, t_adv_object_palette_group&)>
	void t_group_notification<k_function>::operator()(t_adv_object_palette_metagroup_viewer& viewer,
	              t_adv_object_palette_metagroup& metagroup) const
	{
		(viewer.*k_function)(metagroup, m_group);
	}

	// The viewers may come and go while they are told, so this walks through a copy of the set.
	template <class t_function>
	void notify(t_viewer_set const& viewers, t_function function, t_adv_object_palette_metagroup& metagroup)
	{
		std::vector<t_adv_object_palette_metagroup_viewer*>           copy(viewers.size());
		std::vector<t_adv_object_palette_metagroup_viewer*>::iterator viewer;

		std::copy(viewers.begin(), viewers.end(), copy.begin());
		for (viewer = copy.begin(); viewer != copy.end(); ++viewer)
			function(**viewer, metagroup);
	}
}

void t_adv_object_palette_metagroup_viewer::on_cleared(t_adv_object_palette_metagroup& metagroup)
{
}

void t_adv_object_palette_metagroup_viewer::on_clearing(t_adv_object_palette_metagroup& metagroup)
{
}

void t_adv_object_palette_metagroup_viewer::on_destroyed(t_adv_object_palette_metagroup& metagroup)
{
}

void t_adv_object_palette_metagroup_viewer::on_moving_palette_group(t_adv_object_palette_metagroup& metagroup,
                                                                    i32 old_index, i32 new_index)
{
}

void t_adv_object_palette_metagroup_viewer::on_palette_group_inserted(t_adv_object_palette_metagroup& metagroup,
                                                                      i32 index)
{
}

void t_adv_object_palette_metagroup_viewer::on_palette_group_moved(t_adv_object_palette_metagroup& metagroup,
                                                                   i32 old_index, i32 new_index)
{
}

void t_adv_object_palette_metagroup_viewer::on_palette_group_removed(t_adv_object_palette_metagroup& metagroup,
                                                                     t_adv_object_palette_group& group)
{
}

void t_adv_object_palette_metagroup_viewer::on_removing_palette_group(t_adv_object_palette_metagroup& metagroup,
                                                                      i32 index)
{
}

void t_adv_object_palette_metagroup_viewer::on_replaced(t_adv_object_palette_metagroup& metagroup)
{
}

void t_adv_object_palette_metagroup_viewer::on_replacing(t_adv_object_palette_metagroup& metagroup)
{
}

t_adv_object_palette_metagroup::t_adv_object_palette_metagroup()
{
	m_expansion = k_original_game;
}

t_adv_object_palette_metagroup::~t_adv_object_palette_metagroup()
{
	clear();
	notify(m_viewers, t_notification(&t_adv_object_palette_metagroup_viewer::on_destroyed), *this);
}

void t_adv_object_palette_metagroup::add_viewer(t_adv_object_palette_metagroup_viewer* viewer)
{
	m_viewers.insert(viewer);
}

void t_adv_object_palette_metagroup::clear()
{
	notify(m_viewers, t_notification(&t_adv_object_palette_metagroup_viewer::on_clearing), *this);
	m_groups.clear();
	notify(m_viewers, t_notification(&t_adv_object_palette_metagroup_viewer::on_cleared), *this);
}

t_adv_object_palette_group& t_adv_object_palette_metagroup::get_group(i32 index) const
{
	return *m_groups[index];
}

void t_adv_object_palette_metagroup::insert(i32 index, std::unique_ptr<t_adv_object_palette_group> group)
{
	m_groups.insert(m_groups.begin() + index, std::move(group));
	notify(m_viewers,
        t_index_notification<&t_adv_object_palette_metagroup_viewer::on_palette_group_inserted>(index),
        *this);
}

void t_adv_object_palette_metagroup::move(i32 old_index, i32 new_index)
{
	if (old_index == new_index)
		return;
	notify(m_viewers,
        t_move_notification<&t_adv_object_palette_metagroup_viewer::on_moving_palette_group>(old_index, new_index),
        *this);

	t_shared_ptr<t_adv_object_palette_group> group = m_groups[old_index];
	i32 i;

	if (old_index < new_index)
	{
		for (i = old_index; i < new_index; i++)
			m_groups[i] = m_groups[i + 1];
	}
	else
	{
		for (i = old_index; i > new_index; i--)
			m_groups[i] = m_groups[i - 1];
	}
	m_groups[new_index] = group;
	notify(m_viewers,
        t_move_notification<&t_adv_object_palette_metagroup_viewer::on_palette_group_moved>(old_index, new_index),
        *this);
}

// The expansion byte can hold values beyond the two known additions. Keep it
// across a save. Only the group list waits for a successful read before replacing
// the previous contents.
bool t_adv_object_palette_metagroup::read(std::streambuf& stream)
{
	t_group_list groups;

	try
	{
		i32 version = get<u16>(stream);

		if (version < 0 || version > k_version)
			return false;
		if (version < k_version_with_expansion)
			m_expansion = k_original_game;
		else
			m_expansion = get<u8>(stream);

		u32 count = get<u16>(stream);

		groups.reserve(count);
		while (count > 0)
		{
			t_shared_ptr<t_adv_object_palette_group> group(new t_adv_object_palette_group);

			if (!group->read(stream))
				return false;
			groups.push_back(group);
			count--;
		}
		if (m_expansion < k_gathering_storm && get_installed_expansion() >= k_gathering_storm)
		{
			std::unique_ptr<t_adv_object_palette_metagroup> expansion(new t_adv_object_palette_metagroup);
			std::filebuf                                  file;

			if (file.open(platform::file_to_read("Data/storm.aop"), std::ios::in | std::ios::binary))
			{
				if (!expansion->read(file))
					return false;
				groups.reserve(groups.size() + expansion->m_groups.size());
				for (t_group_list::const_iterator group = expansion->m_groups.begin();
         group != expansion->m_groups.end(); ++group)
					groups.push_back(*group);
				m_expansion = expansion->m_expansion;
			}
		}
		if (m_expansion < k_winds_of_war && get_installed_expansion() >= k_winds_of_war)
		{
			std::unique_ptr<t_adv_object_palette_metagroup> expansion(new t_adv_object_palette_metagroup);
			std::filebuf                                  file;

			if (file.open(platform::file_to_read("Data/winds.aop"), std::ios::in | std::ios::binary))
			{
				if (!expansion->read(file))
					return false;
				groups.reserve(groups.size() + expansion->m_groups.size());
				for (t_group_list::const_iterator group = expansion->m_groups.begin();
         group != expansion->m_groups.end(); ++group)
					groups.push_back(*group);
				m_expansion = expansion->m_expansion;
			}
		}
	}
	catch (t_streambuf_read_failure const&)
	{
		return false;
	}
	notify(m_viewers, t_notification(&t_adv_object_palette_metagroup_viewer::on_replacing), *this);
	groups.swap(m_groups);
	notify(m_viewers, t_notification(&t_adv_object_palette_metagroup_viewer::on_replaced), *this);
	return true;
}

std::unique_ptr<t_adv_object_palette_group> t_adv_object_palette_metagroup::remove(i32 index)
{
	notify(m_viewers,
        t_index_notification<&t_adv_object_palette_metagroup_viewer::on_removing_palette_group>(index),
        *this);

	t_group_list::iterator position = m_groups.begin() + index;
	t_shared_ptr<t_adv_object_palette_group> group = *position;

	m_groups.erase(position);
	notify(m_viewers,
        t_group_notification<&t_adv_object_palette_metagroup_viewer::on_palette_group_removed>(*group),
        *this);
	return group.release();
}

void t_adv_object_palette_metagroup::remove_viewer(t_adv_object_palette_metagroup_viewer* viewer)
{
	m_viewers.erase(viewer);
}

// The file with the palettes. Each part begins with a version of its own and has its count in two
// bytes in front of what it contains:
//
//   version | expansion | count
//     +- group: version | name | count
//     |    +- palette: version | name | count
//     |    |    +- object, as a text with its length in front
//     |    |    +- object
//     |    +- palette ...
//     +- group ...
bool t_adv_object_palette_metagroup::write(std::streambuf& stream) const
{
	try
	{
		put<u16>(stream, k_version);
		put<u8>(stream, m_expansion);
		put<u16>(stream, m_groups.size());
		for (t_group_list::const_iterator group = m_groups.begin(); group != m_groups.end(); ++group)
		{
			if (!(*group)->write(stream))
				return false;
		}
		return true;
	}
	catch (t_streambuf_write_failure const&)
	{
		return false;
	}
}
