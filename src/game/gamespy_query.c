/*
 * The data of GameSpy's query and reporting code: what the program keeps of a library whose functions LINK dropped, because the game
 * never calls them. Written from the bytes of the program; the names of the variables are ours.
 *
 * PLACEHOLDER (docs/cleanup/levers.md): the buffers and the function at the end. The function only names what the functions of the
 * library asked Windows for, since LINK's order of the imports and the Rich header count names that nobody uses in the end. That
 * GameSpy's kit of about that time names these, and has buffers of this size, was measured on its published files; for this game
 * only the number of the names and the size of all buffers together are proven.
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
