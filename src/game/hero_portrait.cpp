#include "precompiled.h"

#include "hero_portrait.h"

#include <bitset>
#include <string.h>

#include "bitmap_group_cache.h"
#include "bitmap_pool.h"
#include "elements_of.h"
#include "expansion_version.h"
#include "installed_expansion.h"
#include "portrait_size.h"
#include "string_pair.h"

static int const k_hero_portrait_count = 312;

// The number of the file, which is the alignment, and the name of the image in it.
DATA_AT(0x00989ad8)
static t_char_ptr_pair const k_portraits[k_hero_portrait_count] =
{
	{ 3, "aidan" },
	{ 3, "ajit" },
	{ 3, "ajwar" },
	{ 3, "althea" },
	{ 3, "andria" },
	{ 3, "atella" },
	{ 3, "calistar" },
	{ 3, "charzir" },
	{ 3, "dace" },
	{ 3, "darkstorm" },
	{ 3, "devin" },
	{ 3, "Flaren" },
	{ 3, "flaym" },
	{ 3, "Gretchin" },
	{ 3, "gruezak" },
	{ 3, "gundross" },
	{ 3, "hafir" },
	{ 3, "helice" },
	{ 3, "Hoogula" },
	{ 3, "iboz" },
	{ 3, "isa" },
	{ 3, "jael" },
	{ 3, "jeddite" },
	{ 3, "kardd" },
	{ 3, "kaspar" },
	{ 3, "kineta" },
	{ 3, "lorelei" },
	{ 3, "maddox" },
	{ 3, "madmarik" },
	{ 3, "mastero" },
	{ 3, "mayweda" },
	{ 3, "mered" },
	{ 3, "nazibar" },
	{ 3, "nefafareen" },
	{ 3, "norzok" },
	{ 3, "octavia" },
	{ 3, "pythia" },
	{ 3, "rana" },
	{ 3, "ritzil" },
	{ 3, "rufus" },
	{ 3, "sephinroth" },
	{ 3, "sizz" },
	{ 3, "tacitia" },
	{ 3, "ungoliant" },
	{ 3, "valynne" },
	{ 3, "xyron" },
	{ 3, "yorpix" },
	{ 3, "yoru" },
	{ 2, "aglion" },
	{ 2, "aislinn" },
	{ 2, "archilus" },
	{ 2, "arkenvoss" },
	{ 2, "ash" },
	{ 2, "ayden" },
	{ 2, "calh" },
	{ 2, "castrata" },
	{ 2, "charna" },
	{ 2, "damala" },
	{ 2, "docata" },
	{ 2, "draezerak" },
	{ 2, "endan" },
	{ 2, "felina" },
	{ 2, "fiona" },
	{ 2, "gargareen" },
	{ 2, "grok" },
	{ 2, "harkenraz" },
	{ 2, "hastner" },
	{ 2, "hexx" },
	{ 2, "hsine" },
	{ 2, "jarvis" },
	{ 2, "jessika" },
	{ 2, "kurtos" },
	{ 2, "lamentia" },
	{ 2, "luna" },
	{ 2, "malafar" },
	{ 2, "malustar" },
	{ 2, "masqua" },
	{ 2, "mezizto" },
	{ 2, "moander" },
	{ 2, "oddrema" },
	{ 2, "panur" },
	{ 2, "paskovich" },
	{ 2, "rab" },
	{ 2, "reeva" },
	{ 2, "sandro" },
	{ 2, "sark" },
	{ 2, "shriek" },
	{ 2, "straker" },
	{ 2, "tamika" },
	{ 2, "thessa" },
	{ 2, "vidomina" },
	{ 2, "vilexica" },
	{ 2, "winsela" },
	{ 2, "xerxon" },
	{ 2, "yxia" },
	{ 2, "zaajuu" },
	{ 2, "sleeping" },
	{ 2, "dead" },
	{ 0, "adelaide" },
	{ 0, "araja" },
	{ 0, "archimemnon" },
	{ 0, "bakrus" },
	{ 0, "bloomberg" },
	{ 0, "caitlin" },
	{ 0, "christian" },
	{ 0, "corita" },
	{ 0, "dallas" },
	{ 0, "dalt" },
	{ 0, "dorine" },
	{ 0, "frini" },
	{ 0, "gail" },
	{ 0, "ingham" },
	{ 0, "jerwall" },
	{ 0, "julia" },
	{ 0, "karth" },
	{ 0, "kathleen" },
	{ 0, "lemmar" },
	{ 0, "leslie" },
	{ 0, "marcius" },
	{ 0, "maureen" },
	{ 0, "michael" },
	{ 0, "mierna" },
	{ 0, "mirlanda" },
	{ 0, "nanette" },
	{ 0, "nevon" },
	{ 0, "olwa" },
	{ 0, "orlain" },
	{ 0, "orrin" },
	{ 0, "oyssin" },
	{ 0, "pirvian" },
	{ 0, "proetho" },
	{ 0, "rex mundi" },
	{ 0, "rion" },
	{ 0, "sanya" },
	{ 0, "sigrid" },
	{ 0, "sir mullich" },
	{ 0, "sorsha" },
	{ 0, "tamara" },
	{ 0, "thera" },
	{ 0, "tyris" },
	{ 0, "valli" },
	{ 0, "valoryn" },
	{ 0, "verdish" },
	{ 0, "virgil" },
	{ 0, "winifred" },
	{ 0, "zambu" },
	{ 5, "abegga" },
	{ 5, "bofmog" },
	{ 5, "bron" },
	{ 5, "colwa" },
	{ 5, "crag hack" },
	{ 5, "dogwoggle" },
	{ 5, "drenka" },
	{ 5, "hagnar" },
	{ 5, "jadne" },
	{ 5, "khorrun" },
	{ 5, "krellion" },
	{ 5, "lanya" },
	{ 5, "mick" },
	{ 5, "nef" },
	{ 5, "oroon" },
	{ 5, "ranella" },
	{ 5, "shiva" },
	{ 5, "tazar" },
	{ 5, "toadeater" },
	{ 5, "trome" },
	{ 5, "vix" },
	{ 5, "wegg" },
	{ 5, "yog" },
	{ 5, "yutena" },
	{ 4, "aeris" },
	{ 4, "aleta" },
	{ 4, "anium" },
	{ 4, "arebell" },
	{ 4, "avanine" },
	{ 4, "blackdog" },
	{ 4, "braebar" },
	{ 4, "brook" },
	{ 4, "callis" },
	{ 4, "coronius" },
	{ 4, "derden" },
	{ 4, "eleece" },
	{ 4, "Elleshar" },
	{ 4, "enathrae" },
	{ 4, "erensar" },
	{ 4, "farnivon" },
	{ 4, "fatrim" },
	{ 4, "gem" },
	{ 4, "gill" },
	{ 4, "gue" },
	{ 4, "gwedmyr" },
	{ 4, "ignatius" },
	{ 4, "ilia" },
	{ 4, "iscandel" },
	{ 4, "ivor" },
	{ 4, "jenova" },
	{ 4, "kaliki" },
	{ 4, "kamiana" },
	{ 4, "kyrre" },
	{ 4, "labetha" },
	{ 4, "lindette" },
	{ 4, "lowell" },
	{ 4, "melodia" },
	{ 4, "mephala" },
	{ 4, "merlith" },
	{ 4, "neska" },
	{ 4, "oris" },
	{ 4, "pyral" },
	{ 4, "regina" },
	{ 4, "ryland" },
	{ 4, "saleena" },
	{ 4, "sannah" },
	{ 4, "shyn" },
	{ 4, "theritos" },
	{ 4, "tonwen" },
	{ 4, "trinni" },
	{ 4, "vialle" },
	{ 4, "yesterfox" },
	{ 1, "abagael" },
	{ 1, "aenain" },
	{ 1, "aine" },
	{ 1, "alem" },
	{ 1, "astral" },
	{ 1, "aycora" },
	{ 1, "brendemar" },
	{ 1, "brissa" },
	{ 1, "calyphona" },
	{ 1, "cyra" },
	{ 1, "danika" },
	{ 1, "daremyth" },
	{ 1, "davius" },
	{ 1, "fafner" },
	{ 1, "fynelda" },
	{ 1, "grindan" },
	{ 1, "grum" },
	{ 1, "grunkie" },
	{ 1, "gurvilin" },
	{ 1, "hally" },
	{ 1, "hedegraus" },
	{ 1, "iona" },
	{ 1, "jubal" },
	{ 1, "malcom" },
	{ 1, "melody" },
	{ 1, "merrox" },
	{ 1, "minasli" },
	{ 1, "mudgeon" },
	{ 1, "neela" },
	{ 1, "nobblenot" },
	{ 1, "oaryn" },
	{ 1, "olivaster" },
	{ 1, "petula" },
	{ 1, "piquedram" },
	{ 1, "qubar" },
	{ 1, "raven" },
	{ 1, "redwar" },
	{ 1, "rissa" },
	{ 1, "segwen" },
	{ 1, "sharah" },
	{ 1, "solymr" },
	{ 1, "suzieque" },
	{ 1, "teddor" },
	{ 1, "theodorus" },
	{ 1, "tina" },
	{ 1, "ufretin" },
	{ 1, "urnaka" },
	{ 1, "verno" },
	{ 3, "tawni_balfour" },
	{ 3, "cyrca" },
	{ 3, "pete_girly" },
	{ 4, "elwin" },
	{ 4, "gramin" },
	{ 4, "lord_harke" },
	{ 1, "emilia_nighthaven" },
	{ 1, "gavin_magnus" },
	{ 1, "tharj" },
	{ 1, "genevieve" },
	{ 1, "pherlon" },
	{ 0, "lord_lysander" },
	{ 0, "desette" },
	{ 0, "kentaine" },
	{ 0, "worton" },
	{ 5, "waerjak" },
	{ 2, "suraze" },
	{ 2, "gauldoth" },
	{ 2, "kalibarr" },
	{ 3, "swift" },
	{ 4, "snowjay" },
	{ 5, "kel" },
	{ 5, "ferret" },
	{ 0, "mardigo" },
	{ 0, "nathaniel" },
	{ 0, "equila" },
	{ 0, "isabeau" },
	{ 4, "gathran" },
	{ 1, "sylas zanj" },
	{ 1, "paulus" },
	{ 2, "baenefa" },
	{ 2, "norticus" },
	{ 2, "varduum" },
	{ 3, "scorage" },
	{ 3, "erica fade" },
	{ 4, "shaera" },
	{ 1, "bohb" },
	{ 4, "agraynel" },
	{ 3, "kozuss" },
	{ 0, "alita eventide" },
	{ 5, "dogwoggle_campaign" },
	{ 3, "spazz_maticus" },
	{ 2, "baron_tarkin" },
	{ 5, "mongo" },
	{ 4, "erutan_revol" },
	{ 1, "mysterio_the_magnificent" },
};

// The portraits that came with the first addition.
DATA_AT(0x00a6e730)
static char const* k_gathering_storm_portraits[] =
{
	"bohb",
	"agraynel",
	"kozuss",
	"alita eventide",
	"dogwoggle_campaign",
};

// The portraits that came with the second addition.
DATA_AT(0x00a6e744)
static char const* k_winds_of_war_portraits[] =
{
	"spazz_maticus",
	"baron_tarkin",
	"mongo",
	"erutan_revol",
	"mysterio_the_magnificent",
};

namespace
{
	DATA_AT(0x00abd698)
	t_bitmap_group_cache g_bitmap_cache[] =
	{
		t_bitmap_group_cache("portraits.life.52"),
		t_bitmap_group_cache("portraits.order.52"),
		t_bitmap_group_cache("portraits.death.52"),
		t_bitmap_group_cache("portraits.chaos.52"),
		t_bitmap_group_cache("portraits.nature.52"),
		t_bitmap_group_cache("portraits.might.52")
	};

	DATA_AT(0x00abd668)
	t_bitmap_group_cache g_bitmap_82_cache[] =
	{
		t_bitmap_group_cache("portraits.life.82"),
		t_bitmap_group_cache("portraits.order.82"),
		t_bitmap_group_cache("portraits.death.82"),
		t_bitmap_group_cache("portraits.chaos.82"),
		t_bitmap_group_cache("portraits.nature.82"),
		t_bitmap_group_cache("portraits.might.82")
	};

	// Evidence: in the editor the first one stands between the two arrays of this namespace.
	DATA_AT(0x00abd648)
	t_bitmap_pool k_small_icons(g_bitmap_cache, k_portraits, k_portraits + k_hero_portrait_count);
	DATA_AT(0x00abd628)
	t_bitmap_pool k_large_icons(g_bitmap_82_cache, k_portraits, k_portraits + k_hero_portrait_count);
}

DATA_AT(0x00abd600)
static std::bitset<k_hero_portrait_count> g_available_portraits;
// Evidence: it lies in .bss in front of the variables of get_dead_portrait.
DATA_AT(0x00abd6c8)
static bool g_available_portraits_are_known = false;

VA(0x0073bac0, 0x10)
int find_hero_portrait(std::string const& keyword)
{
	return k_small_icons.find(keyword);
}

VA(0x0073bad0, 0x45)
t_cached_ptr<t_bitmap_layer> get_hero_portrait(int portrait_id, int size)
{
	if (size < k_large_portrait_size)
		return k_small_icons.get(portrait_id);
	return k_large_icons.get(portrait_id);
}

VA(0x0073bb20, 0x6)
int get_hero_portrait_count()
{
	return k_hero_portrait_count;
}

VA(0x0073bb30, 0x10d)
t_cached_ptr<t_bitmap_layer> get_dead_portrait(int size)
{
	DATA_AT(0x00abd6cc)
	static int portrait_id = 0;
	DATA_AT(0x00abd6d0)
	static bool is_found = false;

	if (!is_found)
	{
		portrait_id = find_hero_portrait("dead");
		is_found = true;
	}
	return get_hero_portrait(portrait_id, size);
}

void initialize_available_portraits();

VA(0x0073bc40, 0x46)
bool is_hero_portrait_available(int portrait_id)
{
	initialize_available_portraits();
	return g_available_portraits.at(portrait_id);
}

// Evidence: in initialize_available_portraits the registers behind the comparison show that it is
// an expanded function of the two names and not a direct call. Its name, its result (a bool that is
// true for equal names gives the same code) and its place are ours: it may be an overload of
// string_insensitive_compare for two char pointers. The Mac version (0x549740) calls stricmp there.
inline int compare_names(char const* left, char const* right)
{
	return _strcmpi(left, right);
}

VA(0x0073bc90, 0x12a)
void initialize_available_portraits()
{
	unsigned int i;
	unsigned int j;

	if (g_available_portraits_are_known)
		return;
	g_available_portraits_are_known = true;
	g_available_portraits.set();
	if (get_installed_expansion() < k_gathering_storm)
	{
		for (i = 0; i < ELEMENTS_OF(k_gathering_storm_portraits); i++)
		{
			for (j = 0; j < k_hero_portrait_count; j++)
			{
				if (compare_names(k_gathering_storm_portraits[i], k_portraits[j].name) == 0)
				{
					g_available_portraits.reset(j);
					break;
				}
			}
		}
	}
	if (get_installed_expansion() < k_winds_of_war)
	{
		for (i = 0; i < ELEMENTS_OF(k_winds_of_war_portraits); i++)
		{
			for (j = 0; j < k_hero_portrait_count; j++)
			{
				if (compare_names(k_winds_of_war_portraits[i], k_portraits[j].name) == 0)
				{
					g_available_portraits.reset(j);
					break;
				}
			}
		}
	}
}
