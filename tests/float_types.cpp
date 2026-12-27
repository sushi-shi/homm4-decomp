// What the build promises about numbers with a point, checked when it is compiled with the game's own options.
#include "precompiled.h"

#include <streambuf>

#include "streambuf_operators.h"

namespace
{
	// The game's sources are computed like the x87 of the original: a float expression is worked out in double and
	// rounded where it is stored (-ffp-eval-method=double). The expression then has the type double.
	static_assert(sizeof(float() * float()) == sizeof(double));

	// So nothing that takes the type of its argument may write such an expression into a file or a message: it
	// would write eight bytes for four. put refuses a double without its type, >> and << refuse every number with a
	// point (streambuf_operators.h).
	template <class t_value>
	concept t_put_takes = requires(std::streambuf& stream, t_value const& value) { put(stream, value); };
	template <class t_value>
	concept t_stream_takes = requires(std::streambuf& stream, t_value& value) { stream << value; stream >> value; };

	static_assert(t_put_takes<float> && t_put_takes<i32> && t_put_takes<bool>);
	static_assert(!t_put_takes<double> && !t_put_takes<long double>);
	static_assert(t_stream_takes<i32> && t_stream_takes<u32> && t_stream_takes<u16> && t_stream_takes<u8>);
	static_assert(!t_stream_takes<float> && !t_stream_takes<double>);
}
