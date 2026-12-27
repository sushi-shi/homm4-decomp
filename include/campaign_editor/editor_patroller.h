// The patrol of an army, a hero or a random monster on the editor's map.
//
// Evidence: the type information has the class with three functions, and the window
// t_patrol_info_pane. The other names are ours.
#ifndef EDITOR_PATROLLER_H
#define EDITOR_PATROLLER_H

#include <memory>
#include <streambuf>

class t_editor_patrol_info
{
public:
	enum t_type // each is one less than in t_patrol_type of the game, whose first is that of no patrol
	{
		k_type_guard,
		k_type_wander,

		k_type_count
	};

	t_editor_patrol_info(t_type type, int radius)
		: m_type(type), m_radius(radius)
	{
	}

	int get_radius() const // -1 without a limit, only for one who wanders
	{
		return m_radius;
	}
	t_type get_type() const
	{
		return m_type;
	}

private:
	t_type m_type;
	int    m_radius;
}; // SIZE(t_editor_patrol_info, 0x8)

class t_editor_patroller
{
public:
	virtual t_editor_patrol_info const*         get_patrol_info() const = 0; // 0 without a patrol
	virtual std::auto_ptr<t_editor_patrol_info> release_patrol_info() = 0;
	virtual void                                set_patrol_info(std::auto_ptr<t_editor_patrol_info> info) = 0;

protected:
	~t_editor_patroller()
	{
	}
}; // SIZE(t_editor_patroller, 0x4)

// A radius of less than 3 is read as 3.
bool read(std::streambuf& stream, t_editor_patrol_info& info);
bool write(std::streambuf& stream, t_editor_patrol_info const& info);

#endif
