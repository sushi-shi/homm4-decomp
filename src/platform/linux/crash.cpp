// What a crash or a signal leaves in the session's folder (session.h). The handler uses only calls that are safe in
// one.
#include "../hosted/host.h"
#include "../hosted/session.h"
#include "../hosted/system.h"
#include "../hosted/window.h"

#include <cstdint>
#include <cstring>
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

namespace
{
	void put(int descriptor, char const* text)
	{
		std::size_t length = std::strlen(text);

		while (length > 0)
		{
			ssize_t const written = write(descriptor, text, length);

			if (written <= 0)
				return;
			text += written;
			length -= static_cast<std::size_t>(written);
		}
	}

	void put_number(int descriptor, std::uint64_t value, unsigned base)
	{
		char  text[32];
		char* at = text + sizeof(text) - 1;

		*at = 0;
		do
		{
			*--at = "0123456789abcdef"[value % base];
			value /= base;
		} while (value != 0);
		if (base == 16)
		{
			*--at = 'x';
			*--at = '0';
		}
		put(descriptor, at);
	}

	// The handler has only these.
	char g_report_path[4096];
	char g_screen_path[4096];
	// A stack of its own, for a crash that ran out of the program's.
	char g_stack[1 << 16];

	// The executable mappings place the addresses of the backtrace.
	void describe_addresses(int descriptor)
	{
		put(descriptor, "Executable mappings:\n");

		int const   maps = open("/proc/self/maps", O_RDONLY);
		static char line[1024];
		std::size_t length = 0;

		for (char byte; read(maps, &byte, 1) == 1;)
		{
			if (length + 1 < sizeof(line))
				line[length++] = byte;
			if (byte != '\n')
				continue;
			line[length] = 0;
			length = 0;
			// "start-end perms ...": the third letter of perms is x.
			if (std::strchr(line, ' ')[3] == 'x')
				put(descriptor, line);
		}
		close(maps);
		put(descriptor, "\naddr2line -f -C -e heroes4 <offset> names the lines.\n");
	}

	void on_signal(int signal, siginfo_t* info, void*)
	{
		bool const fault = signal != SIGTERM && signal != SIGINT && signal != SIGHUP;
		int const  descriptor = open(g_report_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);

		if (descriptor >= 0)
		{
			put(descriptor, fault ? "Heroes IV crashed: signal " : "Heroes IV was stopped: signal ");
			put_number(descriptor, static_cast<unsigned>(signal), 10);
			put(descriptor, " (");
			put(descriptor, strsignal(signal));
			put(descriptor, ")");
			if (fault)
			{
				put(descriptor, ", address ");
				put_number(descriptor, reinterpret_cast<std::uintptr_t>(info->si_addr), 16);
			}
			put(descriptor, ", game clock ");
			put_number(descriptor, platform::host::clock_unread(), 10);
			put(descriptor, "\n\nBacktrace:\n");

			void* frames[128];

			backtrace_symbols_fd(frames, backtrace(frames, 128), descriptor);
			put(descriptor, "\n");
			describe_addresses(descriptor);
			close(descriptor);
		}
		platform::window::save_screen_in_handler(g_screen_path);
		platform::session::flush_recording();
		put(2, "[homm4] ");
		put(2, fault ? "crashed" : "stopped");
		put(2, "; the session's folder keeps the evidence: ");
		put(2, g_report_path);
		put(2, "\n");

		// The default action follows: a core dump, or the end of the program.
		struct sigaction standard = {};

		standard.sa_handler = SIG_DFL;
		sigaction(signal, &standard, nullptr);
		raise(signal);
	}
}

void platform::system::install_crash_handler(std::string const& report_path, std::string const& screen_path)
{
	report_path.copy(g_report_path, sizeof(g_report_path) - 1);
	screen_path.copy(g_screen_path, sizeof(g_screen_path) - 1);

	// backtrace loads its unwinder on first use, which is not safe in a signal handler; use it once now.
	void* frames[4];

	backtrace(frames, 4);

	stack_t alternate = {};

	alternate.ss_sp = g_stack;
	alternate.ss_size = sizeof(g_stack);
	sigaltstack(&alternate, nullptr);

	struct sigaction action = {};

	action.sa_sigaction = on_signal;
	action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
	sigemptyset(&action.sa_mask);
	// AddressSanitizer reports faults itself.
#if !defined(__has_feature) || !__has_feature(address_sanitizer)
	for (int signal : { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT })
		sigaction(signal, &action, nullptr);
#endif
	for (int signal : { SIGTERM, SIGINT, SIGHUP })
		sigaction(signal, &action, nullptr);
}
