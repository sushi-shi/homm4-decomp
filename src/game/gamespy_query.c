/*
 * The data of GameSpy's query and reporting code. The game never calls the functions of that library, so the linker kept only
 * this. Written from the bytes of the program; the names of the variables are ours.
 *
 * PLACEHOLDER (docs/cleanup/levers.md): the size of the buffers. It was measured on the published files of GameSpy's kit; for this game
 * only the size of all buffers of the library together is proven. The functions, which the linker dropped, are in
 * config/retail/gamespy.tsv: `homm4 link` puts sections of their length into this object.
 */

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

char g_query_buffers[792] = {0};
