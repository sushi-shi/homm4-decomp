#include "precompiled.h"
#include "castle_gate.h"

#include <list>

#include "battlefield.h"
#include "building_traits.h"
#include "combat_object_model_cache.h"
#include "combat_reader.h"
#include "compound_object_model.h"
#include "external_string.h"
#include "format_string.h"
#include "pixel_24.h"
#include "sound.h"
#include "sound_cache.h"
#include "sound_configurations.h"
#include "stationary_combat_object.h"
#include "streambuf_operators.h"
#include "town.h"

static int const k_file_version = 0;

DATA_AT(0x0097ec20)
static int const k_hit_points[k_town_image_level_count] = {0, 50, 100, 150};
// The most that a single blow takes off.
DATA_AT(0x0097ec30)
static int const k_maximum_damage[k_town_image_level_count] = {0, 50, 50, 50};

// How much of the gate is left. The names are those of the keywords.
enum t_gate_state
{
	k_gate_destroyed,
	k_gate_heavy_damage,
	k_gate_light_damage,
	k_gate_intact
};

DATA_AT(0x00a5d880)
static char const* k_damage_keyword[] = {"destroyed", "heavy_damage", "light_damage", "intact"};

VA(0x005bf820, 0x17d)
t_castle_gate::t_castle_gate(t_battlefield& battlefield)
	: m_battlefield(battlefield)
{
	m_town_type = k_town_none;
	m_hit_points = 0;
	m_animation = k_gate_animation_none;
}

VA(0x005bf9d0, 0x19c)
t_castle_gate::~t_castle_gate()
{
}

namespace
{
	// A sound of the gate for every town, and one for a garrison.
	class t_gate_sound_set
	{
	public:
		t_gate_sound_set(std::string const& name);

		void play(t_town_type town_type) const;

	private:
		t_sound_cache m_sounds[k_town_type_count + 1]; // the first one for k_town_none
	};

	VA(0x005bfb70, 0x2e2)
	t_gate_sound_set::t_gate_sound_set(std::string const& name)
	{
		std::string sound_name;
		int         i;

		sound_name = "castle.garrison.";
		sound_name += name;
		m_sounds[0] = t_sound_cache(sound_name);
		for (i = 0; i < k_town_type_count; i++)
		{
			sound_name = "castle.";
			sound_name += k_town_keyword[i];
			sound_name += ".";
			sound_name += name;
			m_sounds[i + 1] = t_sound_cache(sound_name);
		}
	}

	void t_gate_sound_set::play(t_town_type town_type) const
	{
		t_cached_ptr<t_sound> sound;

		sound = m_sounds[town_type + 1].get();
		if (sound != NULL)
			sound->play(get_sound_volume());
	}
} // namespace

VA(0x005bfe60, 0x10f)
t_castle_gate::t_castle_gate(t_battlefield& battlefield, t_combat_object_model_cache const& cache, t_town_type town_type)
	: t_attackable_obstacle(cache, 100), m_battlefield(battlefield), m_town_type(town_type)
{
	m_level = battlefield.get_castle_level();
	m_hit_points = k_hit_points[m_level];
	m_animation = k_gate_animation_none;
}

// Evidence: the debug build has an assert in front of the name, as long as one of two
// limits; the words are ours.
VA(0x005c0140, 0x348)
static t_combat_object_model_cache get_gate_cache(t_town_type town_type, t_town_image_level level, int state, double scale)
{
	std::string name;

	assert(state >= 0 && state < k_gate_intact);
	if (town_type == k_town_none)
		name = "garrison.gate.";
	else
	{
		name = "castle.";
		name += k_town_keyword[town_type];
		name += ".";
		name += get_town_image_keyword(level);
		name += ".gate.";
	}
	name += k_damage_keyword[state];
	return get_combat_object_model_cache(name, scale);
}

VA(0x005bff70, 0x1c5)
void t_castle_gate::apply_damage(t_battlefield& battlefield, bool show)
{
	int maximum = k_maximum_damage[m_level];

	if (maximum > m_hit_points - m_wounds)
		maximum = m_hit_points - m_wounds;
	if (m_new_damage > maximum)
		m_new_damage = maximum;
	if (m_new_damage == 0)
		return;

	std::string text = format_string("-%i", m_new_damage);
	// The state by the part of the hit points that is left. An edge belongs to the state on its
	// left, so the gate is destroyed only at 0:
	//
	//     0          1/3         2/3          1
	//     +-----------+-----------+-----------+
	//     0     1           2           3           k_damage_keyword
	int         old_state = ((m_hit_points - m_wounds) * 3 + m_hit_points - 1) / m_hit_points;
	int         state;

	m_wounds += m_new_damage;
	m_new_damage = 0;
	state = ((m_hit_points - m_wounds) * 3 + m_hit_points - 1) / m_hit_points;
	battlefield.add_text(*m_center_segment, text, t_pixel_24(255, 255, 255), k_message_icon_none);
	if (state == old_state)
		return;
	change_model(get_gate_cache(m_town_type, m_level, state, battlefield.get_model_scale()));
	if (state == k_gate_destroyed)
		start_animation(battlefield, k_gate_animation_destroy, t_handler());
}

VA(0x005c0490, 0x1e9)
void t_castle_gate::start_animation(t_battlefield& battlefield, t_gate_animation animation, t_handler handler)
{
	DATA_AT(0x00aa61d8)
	static t_gate_sound_set const sounds("open");

	m_animation = animation;
	m_handler = handler;
	if (m_animation == k_gate_animation_close)
		set_underlay(battlefield, false);
	enable_animation(true);
	if (m_animation != k_gate_animation_destroy)
		sounds.play(m_town_type);
}

VA(0x005c06a0, 0x7)
bool t_castle_gate::belongs_to(bool defender) const
{
	return defender;
}

bool t_castle_gate::controlled_by(bool defender) const
{
	return defender;
}

VA(0x005c06b0, 0xd0)
void t_castle_gate::on_idle()
{
	if (!m_is_animated)
	{
		suspend_idle_processing();
		return;
	}

	int frame = m_segments[0]->get_frame();
	int i;

	if (m_animation == k_gate_animation_close)
	{
		frame--;
		if (frame <= 0)
		{
			frame = 0;
			enable_animation(false);
			m_handler();
		}
	}
	else
	{
		int frame_count = m_model->get_frame_count();

		frame++;
		if (frame >= frame_count)
		{
			frame = frame_count - 1;
			enable_animation(false);
			if (m_animation == k_gate_animation_open)
				set_underlay(m_battlefield, true);
			m_handler();
		}
	}
	i = m_segments.size();
	while (i--)
		m_segments[i]->set_frame(frame);
}

VA(0x005c0780, 0x18d)
void t_castle_gate::change_model(t_combat_object_model_cache const& cache)
{
	t_counted_ptr<t_compound_object> reference(this);
	int                              i;

	remove(m_battlefield);
	m_segments.clear();
	m_model = cache.get();
	m_model_name = cache.get_name();
	place(m_battlefield, m_place_position);
	for (i = 0; i < m_segments.size(); i++)
		m_battlefield.add_gate(m_segments[i]);
	enable_animation(false);
}

VA(0x005c0910, 0x1d)
void t_castle_gate::place(t_battlefield& battlefield, t_map_point_2d const& position)
{
	m_place_position = position;
	t_attackable_obstacle::place(battlefield, position);
}

VA(0x005c0930, 0x39)
t_map_rect_2d t_castle_gate::get_open_rect() const
{
	t_map_rect_2d rect;

	rect.top_left = m_place_position >> k_subcell_shift;
	rect.bottom_right.column = rect.left() + m_model->get_footprint_size().column;
	rect.bottom_right.row = rect.top() + 7;
	return rect;
}

VA(0x005c0970, 0x52)
bool t_castle_gate::is_open() const
{
	if (m_wounds >= m_hit_points)
		return true;

	int frame = m_segments[0]->get_frame();

	return frame == m_model->get_frame_count() - 1;
}

bool t_castle_gate::is_gate() const
{
	return true;
}

t_combat_object_type t_castle_gate::get_object_type() const
{
	return k_combat_object_castle_gate;
}

VA(0x005c09d0, 0xfa)
bool t_castle_gate::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	int             version = get<unsigned short>(stream);

	if (version < 0 || version > k_file_version)
		return false;
	if (!t_attackable_obstacle::read(reader))
		return false;
	m_level = t_town_image_level(get<signed char>(stream));
	m_town_type = t_town_type(get<signed char>(stream));
	::read(stream, &m_place_position, sizeof(m_place_position));
	m_hit_points = k_hit_points[m_level];
	return true;
}

VA(0x005c0ad0, 0xd6)
bool t_castle_gate::write(t_combat_writer& writer) const
{
	std::streambuf& stream = writer.get_stream();

	put<unsigned short>(stream, k_file_version);
	if (!t_attackable_obstacle::write(writer))
		return false;
	put<signed char>(stream, m_level);
	put<signed char>(stream, m_town_type);
	::write(stream, &m_place_position, sizeof(m_place_position));
	return true;
}

VA(0x005c0bb0, 0x15c)
void t_castle_gate::remove(t_battlefield& battlefield)
{
	if (m_removed)
		return;

	typedef std::list<t_counted_ptr<t_stationary_combat_object> > t_segment_list;

	t_counted_ptr<t_compound_object> reference(this);
	t_segment_list                   segments;
	int                              i;

	for (i = 0; i < m_segments.size(); i++)
		segments.push_back(m_segments[i]);
	t_attackable_obstacle::remove(battlefield);

	t_segment_list::iterator it;

	for (it = segments.begin(); it != segments.end(); ++it)
		battlefield.remove_gate(*it);
}

// Retail bug: apply_damage takes at most 50 off the gate, but nobody has told add_damage. So a
// blow of 100 or more against the whole gate of a citadel plays the sound of the destruction, and
// the gate stands on with half of its points. In the same way 150 or more against the gate of a
// castle.
VA(0x005c0d10, 0x2ad)
void t_castle_gate::flinch(t_combat_creature const& attacker, t_combat_action_message const& message)
{
	DATA_AT(0x00aa6198)
	static t_gate_sound_set const flinch_sounds("flinch");
	DATA_AT(0x00aa6160)
	static t_gate_sound_set const destruction_sounds("die");

	if (get_new_damage() >= get_total_hits())
		destruction_sounds.play(m_town_type);
	else
		flinch_sounds.play(m_town_type);
}

DATA_AT(0x00aa6148)
static t_external_string const k_text_gate("gate.misc");

VA(0x005c10f0, 0x14b)
std::string t_castle_gate::get_object_name() const
{
	return k_text_gate;
}
