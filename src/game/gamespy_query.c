/*
 * The data of GameSpy's query and reporting code. The game never calls the functions of that library, so the linker kept only
 * this. Written from the bytes of the program.
 *
 * A placeholder: the buffers and the function at the end.
 */
#include <windows.h>

/* What another computer can ask a game for. */
char* g_queries[] = {"", "basic", "info", "rules", "players", "status", "packets", "echo", "secure"};

/* The state of a game that answers such questions, before it does: both sockets are invalid. */
struct t_query_state
{
	int sockets[2];
	int rest[58];
};

struct t_query_state g_query_state = {{-1, -1}};
struct t_query_state* g_current_query_state = &g_query_state;

char g_master_server[64] = "master.gamespy.com";

static char g_query_buffers[792];

void name_query_imports(void)
{
	ntohs(0);
	bind(0, 0, 0);
	htonl(0);
	recvfrom(0, g_query_buffers, 0, 0, 0, 0);
	select(0, 0, 0, 0, 0);
	sendto(0, 0, 0, 0, 0, 0);
}
