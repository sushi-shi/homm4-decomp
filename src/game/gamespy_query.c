/*
 * The data of GameSpy's query and reporting code: what the program keeps of a library whose functions LINK dropped, because the game
 * never calls them. Written from the bytes of the program; the names of the variables are ours.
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
