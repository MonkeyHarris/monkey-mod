#include "g_local.h"

char maplist[1024][32];
int mapsize[1024];

char admincode[16];		 // the admincode
char default_map[32];    // default settings
char default_teamplay[16];
char default_dmflags[16];
char default_password[16];
char default_timelimit[16];
char default_cashlimit[16];
char default_fraglimit[16];
char default_anti_spawncamp[16];
char default_dm_realmode[16];
char default_bonus[16];
char map_list_filename[32];
int allow_map_voting;
int map_voting_size;
int disable_admin_voting;
int pregametime;
int num_maps;

int fixed_gametype;
int enable_password;
int keep_admin_status;
int default_random_map;
int disable_curse;
int unlimited_curse;
int pickup_sounds;
int enable_killerhealth;

char MOTD[20][80];
int num_MOTD_lines;

player_t playerlist[64];

char ban_name_filename[32];
ban_t ban_name[100];
int num_ban_names;
char ban_ip_filename[32];
ban_t ban_ip[100];
int num_ban_ips;

char rconx_file[32];
ban_t rconx_pass[100];
int num_rconx_pass;

int vote_set[9];
int num_vote_set;
qboolean vote_nopic[9];
int vote_winner;

int next_random_mode = -1;

int manual_tagset = 0;
int team_startcash[2] = {0, 0};

edict_t *GetAdmin()
{
	int		i;
	edict_t	*doot;

	for_each_player(doot, i)
	{
		if (doot->client->pers.admin > NOT_ADMIN)
			return doot;
	}
	return NULL;
}

int CountPlayers(qboolean ingame)
{
	int		count = 0;
	int		i;
	edict_t	*doot;

	for (i = 1; i <= maxclients->value; i++)
	{
		doot = &g_edicts[i];
		if (doot->client->pers.connected && (!ingame || doot->inuse))
			count++;
	}
	return count;
}

//==============================================================
//
// Papa - This file contains all the functions that control the 
//        modes a server may be in.
//
//===============================================================

// Places the server in prematch mode
void MatchSetup ()
{
	edict_t		*self;
	int			i;

	if (level.modeset == MATCHSETUP && !level.intermissiontime)
		return;

	level.intermissiontime = 0;
	level.modeset = MATCHSETUP;
	level.modeframe = 0;

	for_each_player (self,i)
	{
		self->client->showscores = SCOREBOARD;
		self->client->resp.scoreboard_time = 0;
		ClientBeginDeathmatch( self );
	}

	gi.bprintf(PRINT_HIGH, "The server is now ready to setup a match.\n");
	gi.bprintf(PRINT_HIGH, "Players need to join the correct teams.\n");
	
}

// completely resets the server including map
qboolean ResetServer (qboolean ifneeded)
{
	char command[64];

	// refresh config
	LoadConfig();

	// these things don't need a restart
	if (default_dmflags[0])
		gi.cvar_set("dmflags", default_dmflags);
	if (default_timelimit[0])
		gi.cvar_set("timelimit", default_timelimit);
	if (default_fraglimit[0])
		gi.cvar_set("fraglimit", default_fraglimit);
	if (default_cashlimit[0])
		gi.cvar_set("cashlimit", default_cashlimit);
	if (default_anti_spawncamp[0])
		gi.cvar_set("anti_spawncamp", default_anti_spawncamp);
	if (default_bonus[0])
		gi.cvar_set("bonus", default_bonus);
	gi.cvar_set("password", default_password);
	gi.cvar_set("no_spec", "0");
	if (manual_tagset)
	{
		manual_tagset = 0;
		setTeamName(1, "Dragons");
		setTeamName(2, "Nikki's Boyz");
	}

	// these are latched so do need a restart
	if (ifneeded
		&& !(default_teamplay[0] && strcmp(teamplay->string, default_teamplay))
		&& !(default_dm_realmode[0] && strcmp(dm_realmode->string, default_dm_realmode)))
		return false;

	gi.dprintf("Resetting\n");

	if (default_teamplay[0])
		gi.cvar_set("teamplay", default_teamplay);
	if (default_dm_realmode[0])
		gi.cvar_set("dm_realmode", default_dm_realmode);
	gi.cvar_set("cheats", "0");

	Com_sprintf(command, sizeof(command), kpded2 ? "gamemap \"%s\"\n" : "map \"%s\"\n",
		default_random_map && num_maps ? maplist[rand() % num_maps] : default_map[0] ? default_map : level.mapname);
	gi.AddCommandString (command);
	return true;
}

// start the match
void MatchStart()
{
	int			i;
	edict_t		*ent;
		
	level.intermissiontime = 0;
	level.player_num = 0;
	level.modeset = MATCHCOUNT;
	level.modeframe = 0;
	gi.bprintf (PRINT_HIGH,"COUNTDOWN STARTED. 15 SECONDS TO MATCH.\n");
	team_cash[1] = team_startcash[0];
	team_cash[2] = team_startcash[1];
	team_startcash[1] = team_startcash[0] = 0;
	UpdateScore();

	G_ClearUp ();

	for_each_player (ent, i)
	{
		ent->client->resp.time = 0;
		ent->client->resp.scoreboard_time = 0;
		ent->client->pers.bagcash = 0;
		ent->client->resp.deposited = 0;
		ent->client->resp.stole = 0;
		ent->client->resp.score = 0;
		ent->client->pers.currentcash = 0;
		ent->client->resp.acchit = ent->client->resp.accshot = 0;
		memset(ent->client->resp.fav, 0, sizeof(ent->client->resp.fav));
		if (ent->client->pers.spectator == PLAYING)
			ent->client->showscores = NO_SCOREBOARD;
		ClientBeginDeathmatch( ent );
	}

	gi.WriteByte(svc_stufftext);
	gi.WriteString("play world/cypress3\n");
	gi.multicast(vec3_origin, MULTICAST_ALL);

	// turn back on any sounds that were turned off during intermission
	for (i=0; i<globals.num_edicts; i++)
	{
		ent = g_edicts + i;
		if (ent->inuse && (ent->spawnflags&1) && ent->classname && !strcmp(ent->classname, "target_speaker"))
			ent->s.sound = ent->noise_index;
	}
}

// Starts the match
void Start_Match ()
{
	edict_t		*self;
	int			i;

	level.modeset = MATCHSPAWN;
	level.modeframe = 0;
	for_each_player(self, i)
	{
		gi.centerprintf(self, "The match has begun!");
		self->client->resp.is_spawn = false;
	}
	gi.dprintf("The match has begun!\n");

	gi.WriteByte(svc_stufftext);
	gi.WriteString("play world/pawnbuzz_out\n");
	gi.multicast(vec3_origin, MULTICAST_ALL);
}

// Starts a public game
void Start_Pub ()
{
	edict_t		*self;
	int			i;

	level.modeset = PUBLICSPAWN;
	level.modeframe = 0;
	for_each_player(self,i)
	{
		gi.centerprintf(self, "Let the fun begin!");
		self->client->resp.is_spawn = false;
	}
	gi.dprintf("Let the fun begin!\n");

	gi.WriteByte(svc_stufftext);
	gi.WriteString("play world/pawnbuzz_out\n");
	gi.multicast(vec3_origin, MULTICAST_ALL);
}

// end of the match
void MatchEnd ()
{
	level.modeset = MATCHSETUP;
	level.modeframe = 0;

	BeginIntermission(NULL);
}

// when starting a match this function is called until all the players are in the game
// spawn players 4 per server frame (2 per team) in hopes of reducing overflows
void CheckAllPlayersSpawned ()
{
	edict_t		*self;
	int			i, c;
	int			team1, team2;

	level.modeframe = 0; // delay clock until all players have spawned

	if (!IsKeyFrame())
		return;

	for (team2 = team1 = c = i = 0; i < maxclients->value; i++)
	{
		self = g_edicts + 1 + i;
		if (!self->inuse || self->client->resp.is_spawn)
			continue;
		if (self->client->pers.spectator == SPECTATING)
			continue;
		if (teamplay->value)
		{
			if (self->client->pers.team == 1 && team1 < 2)
			{
				team1++;
				ClientBeginDeathmatch(self);
				self->client->resp.is_spawn = true;
				if (++c == 4) break;
			}
			if (self->client->pers.team == 2 && team2 < 2)
			{
				team2++;
				ClientBeginDeathmatch(self);
				self->client->resp.is_spawn = true;
				if (++c == 4) break;
			}
		}
		else
		{
			ClientBeginDeathmatch(self);
			self->client->resp.is_spawn = true;
			if (++c == 4) break;
		}
	}

	if (!c)
	{
		if (level.modeset == MATCHSPAWN)
			level.modeset = MATCH;
		else
			level.modeset = PUBLIC;
	}
}

// reset the server if it's empty in matchsetup mode
void CheckIdleMatchSetup ()
{
	if (CountPlayers(true) == 0)
		ResetServer (false);
}

// 15s countdown before matches
void CheckStartMatch ()
{
	if (level.modeframe >= 15 * framerate)
	{
		Start_Match ();
		return;
	}

	if (level.modeframe / framerate > 10 && !(level.modeframe % framerate))
	{
		gi.WriteByte(svc_stufftext);
		gi.WriteString("play world/pawnomatic/menubuzz\n");
		gi.multicast(vec3_origin, MULTICAST_ALL);
	}
}

// countdown before public game starts
void CheckStartPub ()
{
	level.pregameframes--;
	if (level.pregameframes <= 0)
	{
		// wait idle until players arrive
		if (CountPlayers(true) == 0)
		{
			if (level.time < 5 || CountPlayers(false) > 0)
				return;
			if (num_vote_set)
			{
				level.modeset = ENDGAMEVOTE;
				level.modeframe = 0;
			}
			else
				level.pregameframes = framerate;
			level.lastactive = -1;
			gi.dprintf("Waiting for players\n");
			// enable kpded2's idle mode for minimal CPU usage while waiting (automatically disabled when players arrive)
			if (kpded2)
				gi.cvar_forceset("g_idle", "1");
		}
		else
			Start_Pub ();
		return;
	}

	// start sooner if all players are ready
	if (level.pregameframes > 4 * framerate)
	{
		int i, ready = 0;
		for (i=1; i<=maxclients->value; i++)
		{
			edict_t	*ent = g_edicts + i;
			if (ent->client->pers.connected && !ent->client->pers.spectator)
			{
				if (!ent->inuse || !ent->client->resp.ready)
					return;
				ready++;
			}
		}
		if (ready)
			level.pregameframes = 4 * framerate;
	}

	if (level.pregameframes <= 4 * framerate && !(level.pregameframes % framerate))
	{
		gi.WriteByte(svc_stufftext);
		gi.WriteString("play world/pawnomatic/menubuzz\n");
		gi.multicast(vec3_origin, MULTICAST_ALL);
	}
}

void getTeamTags();

// check if time,frag,cash limits have been reached in a match
void CheckEndMatch ()
{
    // snap - team tags
	if (!manual_tagset && (level.framenum % (10 * framerate)) == 0)
		getTeamTags();

	// reset the server if it's empty
	if (CountPlayers(true) == 0)
	{
		ResetServer (false);
		return;
	}

	if (teamplay->value == 1)
	{
		if ((int)cashlimit->value)
		{
			if ((team_cash[1] >= (int)cashlimit->value) || (team_cash[2] >= (int)cashlimit->value))
			{
				gi.bprintf (PRINT_HIGH, "Cashlimit hit.\n");
				MatchEnd ();
				return;
			}
		}
	}
	else if ((int)fraglimit->value)
	{
		if (team_cash[1] >= (int)fraglimit->value || team_cash[2] >= (int)fraglimit->value)
		{
			gi.bprintf (PRINT_HIGH, "Fraglimit hit.\n");
			MatchEnd ();
			return;
		}
	}

	if ((int)timelimit->value && level.modeframe)
	{
		if (level.modeframe >= (int)timelimit->value * 60 * framerate)
		{
			gi.bprintf (PRINT_HIGH, "Timelimit hit.\n");
			MatchEnd();
		}
		else if ((level.modeframe % framerate) == 0)
		{
			if (level.modeframe / framerate >= (int)timelimit->value * 60 - 15)
				gi.bprintf(PRINT_HIGH, "The match will end in %d seconds\n", (int)timelimit->value * 60 - level.modeframe / framerate);
			else if ((level.modeframe % (60 * framerate)) == 0 && level.modeframe / (60 * framerate) >= (int)timelimit->value - 5)
				gi.bprintf(PRINT_HIGH, "The match will end in %d minutes\n", (int)timelimit->value - level.modeframe / (60 * framerate));
		}
	}
}

// check if it's time for the next map
qboolean CheckExitLevel()
{
	int		i, count, votes[9];

	if (level.modeset == ENDGAME)
		return (level.modeframe >= 20 * framerate);

	if (vote_winner)
		return (level.modeframe >= 31 * framerate);

	memset(&votes, 0, sizeof(votes));
	count = 0;
	for (i = 1; i <= maxclients->value; i++)
	{
		edict_t	*ent = g_edicts + i;
		if (ent->client->pers.connected)
		{
			count++;
			if (ent->inuse)
				votes[ent->client->mapvote]++;
		}
	}
	if (!count)
	{
		if (ResetServer(true))
			return false;
		level.modeframe = 0;
		level.player_num = 0;
		if (team_cash[1] || team_cash[2])
		{
			team_cash[2] = team_cash[1] = 0;
			UpdateScore();
		}
		level.lastactive = -1;
		UpdateTime();
		gi.dprintf("Waiting for players\n");
		// enable kpded2's idle mode for minimal CPU usage while waiting (automatically disabled when players arrive)
		if (kpded2)
			gi.cvar_forceset("g_idle", "1");
	}

	if (level.modeframe == 30 * framerate)
	{
		vote_winner = 1;
		for (i = 2; i <= num_vote_set; i++)
		{
			if (votes[i] > votes[vote_winner])
				vote_winner = i;
		}
		level.changemap = maplist[vote_set[vote_winner]];
	}

	return false;
}

// check the timelimit for an admin or map vote
void CheckVote()
{
	level.voteframe++;
	if (level.voteframe == 50 * framerate)
		gi.bprintf(PRINT_HIGH, "10 seconds left for voting\n");
	else if (level.voteframe >= 60 * framerate)
	{
		gi.bprintf(PRINT_HIGH, "The vote failed\n");
		level.voteset = NO_VOTES;
	}
}

int	CheckNameBan (char *name)
{
	char n[64];
	int i;

	strncpy(n, name, sizeof(n)-1);
	kp_strlwr(n);
	for (i=0; i<num_ban_names; i++)
	{
		if (strstr(n, ban_name[i].value))
			return true;
	}
	return false;
}

int	CheckPlayerBan (char *userinfo)
{
	char	*value;
	int		i;

	if (num_ban_names)
	{
		value = Info_ValueForKey (userinfo, "name");
		if (CheckNameBan(value))
			return true;
	}

	if (num_ban_ips)
	{
		value = Info_ValueForKey (userinfo, "ip");
		for (i=0; i<num_ban_ips; i++)
			if (!strncmp(value, ban_ip[i].value, strlen(ban_ip[i].value)))
				return true;
	}

	return false;
}

void UpdateTeams()
{
	char buf[48];
	sprintf(buf,"%s : %s", team_names[1], team_names[2]);
	gi.cvar_set(TEAMNAME, buf);
}

void UpdateScore()
{
	char buf[20];
	sprintf(buf,"%d : %d", team_cash[1], team_cash[2]);
	gi.cvar_set(SCORENAME, buf);
}

void UpdateTime()
{
	char buf[32] = "";
	if ((level.modeset == MATCH || level.modeset == PUBLIC) && (int)timelimit->value)
	{
		int t = (int)timelimit->value * 60 - (int)(level.modeframe * FRAMETIME);
		if (t > 0)
			sprintf(buf, "%d:%02d", t / 60, t % 60);
	}
	gi.cvar_set(TIMENAME, buf);
}

// snap - team tags
void setTeamName (int team, char *name) // tical's original code :D
{ 
	static int team_alloc[3] = {0, 0, 0};

	if (!name || !*name)
		return;

	if (strcmp(name, team_names[team])) 
	{
		if (team_alloc[team])
			gi.TagFree(team_names[team]);

		team_names[team] = strcpy(gi.TagMalloc(strlen(name) + 1, TAG_GAME), name);
		team_alloc[team] = 1;
	}
}

// snap - new function.
void getTeamTags()
{

	int			i;
	edict_t		*doot;
	char		names[2][64][16];
	int			namesLen[2] = { 0, 0 };
	char		teamTag[2][12];
	int			teamTagsFound[2]= { FALSE, FALSE };

	for_each_player (doot, i)
	{
		int team = doot->client->pers.team;
		if (team && namesLen[team-1] < 64)
		{
			strcpy(names[team-1][namesLen[team-1]++], doot->client->pers.netname);
		}
	}


	for(i=0; i<2; i++)
	{
		int	j;
		for (j=0; j<namesLen[i] && teamTagsFound[i] == FALSE; j++)
		{
			int	k;
			for (k=0; k<namesLen[i] && j != k && teamTagsFound[i] == FALSE; k++)
			{
				char theTag[12];
				int	theTagNum = 0;
				int	y = 0;
				char s = names[i][j][y];
					
				while (s != '\0' && theTagNum == 0)
				{
					int	z = 0;
					char t = names[i][k][z];
					while (t != '\0')
					{
						if (s == t && s != ' ')
						{ // we have a matched char
							int	posY = y+1;
							int	posZ = z+1;
							char ss = names[i][j][posY];
							char tt = names[i][k][posZ];

							while (ss != '\0' && tt != '\0' && ss == tt && theTagNum < 11)
							{
								if (theTagNum == 0)
								{ // we have two consecutive matches, this is a tag
									theTag[theTagNum++] = s;
									theTag[theTagNum++] = ss;
								}
								else
								{
									theTag[theTagNum++] = ss;
								}
								ss = names[i][j][++posY];
								tt = names[i][k][++posZ];
							}
						}
						t = names[i][k][++z];
					}
					s = names[i][j][++y];
				}
				if (theTagNum > 0)
				{
					int	e;
					float howmany = 0.0;
					float percentage; 
					theTag[theTagNum] = '\0';
					
					for (e=0; e<namesLen[i]; e++)
					{
						if (strstr(names[i][e], theTag) != NULL)
						{
							howmany += 1.0;
						}
					}
					percentage = howmany/(float)namesLen[i]*100.0;
					if (percentage > 75.0)
					{
						strcpy(teamTag[i], theTag);
						teamTagsFound[i] = TRUE;
					}	
				}
			}
		}
	}

	setTeamName(1, teamTagsFound[0] == TRUE ? teamTag[0] : "Dragons");
	setTeamName(2, teamTagsFound[1] == TRUE ? teamTag[1] : "Nikki's Boyz");
	UpdateTeams();
}


#define IDBSPHEADER	(('P'<<24)+('S'<<16)+('B'<<8)+'I')
#define BSPVERSION	38
#define	MAX_LUMPS	19

typedef struct
{
	int	fileofs;
	int	filelen;
} lump_t;

typedef struct
{
	int		ident;
	int		version;
	lump_t		lumps[MAX_LUMPS];
} dheader_t;

int GetMapSize(const char *map)
{
	FILE*	infile = NULL;
	cvar_t	*game_dir;
	dheader_t		header;
	char	*entities, *p;
	vec3_t	pt[200], v;
	int		pts, i, j;
	float	size, levels, minh, maxh;

	game_dir = gi.cvar("game", "", 0);
	if (game_dir->string[0])
		infile = fopen(va("%s/maps/%s.bsp", game_dir->string, map), "rb");
	if (!infile)
	{
		infile = fopen(va("main/maps/%s.bsp", map), "rb");
		if (!infile)
		{
			// precalculated values for maps in pak0.pak
			if (!Q_stricmp(map, "kpdm1")) return 51293;
			if (!Q_stricmp(map, "kpdm2")) return 41122;
			if (!Q_stricmp(map, "kpdm3")) return 33928;
			if (!Q_stricmp(map, "kpdm4")) return 48418;
			if (!Q_stricmp(map, "kpdm5")) return 43844;
			if (!Q_stricmp(map, "team_pv")) return 66382;
			if (!Q_stricmp(map, "team_rc")) return 71503;
			if (!Q_stricmp(map, "team_sr")) return 68413;
			return 0;
		}
	}

	fread(&header, sizeof(header), 1, infile);
	if (header.ident != IDBSPHEADER || header.version != BSPVERSION)
	{
		fclose(infile);
		return 0;
	}
	entities = gi.TagMalloc(header.lumps[0].filelen + 1, TAG_LEVEL), *p;
	if (!entities)
	{
		fclose(infile);
		return 0;
	}
	fseek(infile, header.lumps[0].fileofs, SEEK_SET);
	fread(entities, header.lumps[0].filelen, 1, infile);
	entities[header.lumps[0].filelen] = 0;
	fclose(infile);

	// get position of all spawnpoints and touchable entities
	pts = 0;
	minh = 99999;
	maxh = -99999;
	p = entities;
	while (p = strchr(p, '{'))
	{
		char *e = strchr(p, '}');
		if (!e)
			break;
		*e = 0;
		if (strstr(p, "\"info_player_deathmatch\"") || strstr(p, "\"dm_safebag\"") || strstr(p, "\"weapon_") || strstr(p, "\"ammo_") || strstr(p, "\"item_") || strstr(p, "_mod_"))
		{
			if (p = strstr(p, "\"origin\""))
			{
				p = strchr(p + 8, '\"');
				if (!p)
					break;
				if (sscanf(p + 1, "%f %f %f", &v[0], &v[1], &v[2]) == 3)
				{
					VectorCopy(v, pt[pts]);
					if (minh > v[2])
						minh = v[2];
					if (maxh < v[2])
						maxh = v[2];
					if (++pts == 200)
						break;
				}
			}
		}
		p = e + 1;
	}
	gi.TagFree(entities);

	if (pts < 3)
		return 0;

	{
		int	hlen=0, sp, p;
		float hsize;
		int c1, c2;

		size = 0;
		sp = 0;
		for (i = 1; i < pts; i++)
			if (pt[i][0] < pt[sp][0] || (pt[i][0] == pt[sp][0] && pt[i][1] < pt[sp][1]))
				sp = i;
		p = sp;
		do
		{
			int n;
			hlen++;
			if (hlen == pts)
				break;
			for (n = 0; n < pts - 1; n++)
				if (pt[n][0] != pt[p][0] || pt[n][1] != pt[p][1])
					break;
			for (i = n + 1; i < pts; i++)
			{
				float d = (pt[i][0] - pt[p][0]) * (pt[n][1] - pt[p][1]) - (pt[i][1] - pt[p][1]) * (pt[n][0] - pt[p][0]);
				if (d > 0 || (d == 0 && ((pt[i][0] - pt[p][0]) * (pt[i][0] - pt[p][0]) + (pt[i][1] - pt[p][1]) * (pt[i][1] - pt[p][1])) >
					((pt[n][0] - pt[p][0]) * (pt[n][0] - pt[p][0]) + (pt[n][1] - pt[p][1]) * (pt[n][1] - pt[p][1]))))
					n = i;
			}
			size += (pt[p][0] + pt[n][0]) * (pt[p][1] - pt[n][1]);
			p = n;
		}
		while (p != sp);
		hsize = size = fabs(size / 2);

		c1 = c2 = 0;
		levels = 1;
		if (maxh - minh >= 120)
		{
			byte done[200] = { 0 };
			c1 = c2 = 0;
			for (i = 0; i < pts - 1; i++)
			{
				for (j = i + 1; j < pts; j++)
				{
					VectorSubtract(pt[i], pt[j], v);
					if (fabs(v[2]) > 400)
						v[2] = 400;
					if (fabs(v[2]) >= 120 && v[0] * v[0] + v[1] * v[1] < v[2] * v[2])
						done[i] = done[j] = 1;
				}
			}
			for (i = 0; i < pts; i++)
			{
				if (done[i] == 2)
					continue;
				c1++;
				c2 += done[i];
				for (j = i + 1; j < pts; j++)
				{
					if (done[i] == done[j])
					{
						VectorSubtract(pt[i], pt[j], v);
						if (v[0] * v[0] + v[1] * v[1] < 400 * 400)
							done[j] = 2;
					}
				}
			}
			levels += (float)c2 / (c1 + 2);
		}
		size = pow(size * levels + (maxh - minh) * (maxh - minh), 2.f / 3);
	}

	return size;
}

// sets up the vote options for the next map
void SetupMapVote()
{
	int		i, j, k;
	int		unique;
	int		selection;
	int		old_vote_set[9];

	vote_winner = 0;

	// find current map index
	vote_set[0] = -1;
	for (i = 0; i < num_maps; i++)
	{
		if (Q_stricmp(maplist[i], level.mapname) == 0)
		{
			vote_set[0] = i;
			break;
		}
	}

	if (num_maps < 9) // less than 9 maps found, just display them all
	{
		i = vote_set[0];
		for (j = 1; j <= num_maps; j++)
		{
			i++;
			if (i == num_maps)
				i = 0;
			vote_set[j] = i;
		}
		num_vote_set = num_maps;
	}
	else
	{
		memcpy(old_vote_set, vote_set, sizeof(old_vote_set));

		for (i = 1; i < 9; i++)
		{
			do
			{
				selection = rand() % num_maps;
				// reduce the chances of maps that were in the previous list
				for (k = 1; k <= num_vote_set; k++)
					if (selection == old_vote_set[k])
					{
						selection = rand() % num_maps;
						break;
					}
				unique = true;
				for (k = 0; k < i; k++)
					if (selection == vote_set[k])
					{
						unique = false;
						break;
					}
			}
			while (!unique);
			vote_set[i] = selection;
		}
		num_vote_set = 8;
	}

#if 0
	if (!mapsize[0])
		for (i = 0; i < num_maps; i++) {
			mapsize[i] = GetMapSize(maplist[i]);
			if (mapsize[i])
				mapsize[i] = 1 + mapsize[i] / (teamplay->value == 1 ? 29000 : 24000);
			gi.dprintf("%s = %d\n", maplist[i], mapsize[i]);
		}
#endif

	if (map_voting_size)
		for (i = 1; i <= num_vote_set; i++)
		{
			j = vote_set[i];
			if (!mapsize[j])
			{
				mapsize[j] = GetMapSize(maplist[j]);
				if (mapsize[j])
					mapsize[j] = 1 + mapsize[j] / (teamplay->value == 1 ? 29000 : 24000);
			}
		}
}
