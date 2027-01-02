#include "g_local.h"

static const char *gameheader[] =
{
	GAMEVERSION,
	"by Monkey Harris, Tical, Snap.",
	NULL
};

static const char *weapnames[9] = { "Pipe", "Pist", "Shot", "Tomm", "HMG", "GL", "RL", "Flam", "Lasr" };

int GetGameModeMessage(char *entry, int yofs)
{
	const char *weapons, *teams, *p;

	if (dm_realmode->value == 3)
		weapons = "Instagib";
	else if (dm_realmode->value == 2)
		weapons = "Rocket";
	else if (dm_realmode->value)
		weapons = "Realmode";
	else
		weapons = "";
	if ((int)teamplay->value == 1)
		teams = "Bagman";
	else if ((int)teamplay->value == TM_GANGBANG)
		teams = "Team Deathmatch";
	else
	{
		teams = "Deathmatch";
		if (!weapons[0])
			weapons = "Standard";
	}
	if (weapons[0])
		p = va("This server is running %s %s", weapons, teams);
	else
		p = va("This server is running %s", teams);
	sprintf (entry, "xm %i yv %i dmstr 874 \"%s\" ",
		-5*strlen(p), yofs + -60-49, p);
	yofs += 20;

	if (level.modeset == MATCH)
		p = "in match mode. Please don't join in.";
	else if (level.modeset == MATCHSETUP)
		p = "in match setup mode.";
	else if (level.modeset == MATCHCOUNT)
		p = "and a match is about to start.";
	else
		p = "in public mode, so please join in.";
	sprintf (entry+strlen(entry), "xm %i yv %i dmstr 874 \"%s\" ",
		-5*strlen(p), yofs + -60-49, p);
	yofs += 20;

	if (level.modeset == PREGAME)
	{
		sprintf (entry+strlen(entry), "xm %i yv %i dmstr 874 \"The game will start shortly.\" ",
			-5*28, yofs + -60-49);
		yofs += 20;
	}

	{
		edict_t	*admin = GetAdmin();
		if (admin || level.modeset == MATCHSETUP)
		{
			char temp[128];
			if (admin)
				sprintf (temp, "Your admin is %s", admin->client->pers.netname);
			else
				strcpy (temp, "No one currently has admin");
			sprintf (entry+strlen(entry), "xm %i yv %i dmstr 874 \"%s\" ",
				-5*strlen(temp), yofs + -60-49, temp );
			yofs += 20;
		}
	}

	yofs += 10;
	return yofs;
}

void GetChaseMessage(edict_t *ent, char *entry)
{
	entry[0] = 0;
	if (ent->client->pers.spectator != SPECTATING)
	{
		if (ent->deadflag && ent->client->respawn_time < level.time)
			strcpy(entry, "xm -105 yb -50 dmstr 773 \"press FIRE to respawn\" ");
	}
	else if (!ent->client->chase_target)
	{
		if (level.modeset == MATCH && no_spec->value && !ent->client->pers.admin && !ent->client->pers.rconx[0])
			strcpy(entry, "xm -110 yb -50 dmstr 773 \"spectating is disabled\" ");
		else if (!teamplay->value)
			strcpy(entry, "xm -165 yb -64 dmstr 773 \"hit a weapon key to join the game\" xm -105 yb -40 dmstr 773 \"hit ACTIVATE to chase\" ");
		else
			strcpy(entry, "xm -105 yb -50 dmstr 773 \"hit ACTIVATE to chase\" ");
	}
	else
	{
		if (ent->client->chase_mode == EYECAM_CHASE)
		{
			cvar_t *sv_antilagspec;
			sprintf(entry, sv_antilag && sv_antilag->value && (sv_antilagspec = gi.cvar("sv_antilagspec", NULL, 0)) && sv_antilagspec->value ?
				"xm -190 yb -64 dmstr 773 \"chasing %s in antilag eyecam mode\" xm -225 yb -40 dmstr 552 \"[ and ] cycles, JUMP changes mode, ACTIVATE quits\" " :
				"xm -150 yb -64 dmstr 773 \"chasing %s in eyecam mode\" xm -225 yb -40 dmstr 552 \"[ and ] cycles, JUMP changes mode, ACTIVATE quits\" ",
				ent->client->chase_target->client->pers.netname);
		}
		else if (ent->client->chase_mode == LOCKED_CHASE)
			sprintf(entry, "xm -150 yb -64 dmstr 773 \"chasing %s in locked mode\" xm -225 yb -40 dmstr 552 \"[ and ] cycles, JUMP changes mode, ACTIVATE quits\" ",
				ent->client->chase_target->client->pers.netname);
		else //if (ent->client->chase_mode == FREE_CHASE)
			sprintf(entry, "xm -160 yb -64 dmstr 773 \"chasing %s in freelook mode\" xm -225 yb -40 dmstr 552 \"[ and ] cycles, JUMP changes mode, ACTIVATE quits\" ",
				ent->client->chase_target->client->pers.netname);
	}
}

/*
======================================================================

INTERMISSION

======================================================================
*/

void MoveClientToIntermission (edict_t *ent)
{
	if (ent->client->showscores == SCORE_REJOIN)
		ClientRejoin(ent, true); // auto-rejoin
	if (level.modeset != ENDGAMEVOTE || ent->client->resp.enterframe != level.framenum || ent->client->resp.time)
		ent->client->showscores = SCOREBOARD;
	else
		ent->client->showscores = SCORE_MAP_VOTE;
	ent->client->resp.scoreboard_time = 0;

	VectorCopy (level.intermission_origin, ent->s.origin);
	ent->client->ps.pmove.origin[0] = level.intermission_origin[0]*8;
	ent->client->ps.pmove.origin[1] = level.intermission_origin[1]*8;
	ent->client->ps.pmove.origin[2] = level.intermission_origin[2]*8;
	VectorCopy (level.intermission_angle, ent->client->ps.viewangles);
	ent->client->ps.pmove.pm_type = PM_FREEZE;
	ent->client->ps.pmove.pm_flags = 0;
	ent->client->ps.gunindex = 0;
	ent->client->ps.blend[3] = 0;
	ent->client->ps.rdflags &= ~RDF_UNDERWATER;
	VectorClear(ent->client->ps.viewoffset);
	ent->client->camera_switch = true;

	// clean up powerup info
	ent->client->quad_framenum = 0;
	ent->client->invincible_framenum = 0;
	ent->client->breather_framenum = 0;
	ent->client->enviro_framenum = 0;
	ent->client->grenade_blew_up = false;
	ent->client->grenade_time = 0;

	// RAFAEL
	ent->client->quadfire_framenum = 0;
	
	ent->viewheight = 0;
	ent->solid = SOLID_NOT;
	ent->svflags = SVF_NOCLIENT;

	ent->client->chase_target = NULL;
	ent->client->newweapon = ent->client->pers.weapon = NULL;
	ChangeWeapon (ent);
	Think_FlashLight(ent);
}

void BeginIntermission (edict_t *targ)
{
	int		i, n;
	edict_t	*ent, *client;

	if (level.intermissiontime)
		return;		// already activated

/*
	// respawn any dead clients
	for (i=0 ; i<maxclients->value ; i++)
	{
		client = g_edicts + 1 + i;
		if (!client->inuse)
			continue;
		if (client->health <= 0)
			respawn(client);
	}
*/
	level.intermissiontime = level.time;

	level.changemap = (targ ? targ->map : "");

	if (strstr(level.changemap, "*"))
	{
		{
			for (i=0 ; i<maxclients->value ; i++)
			{
				client = g_edicts + 1 + i;
				if (!client->inuse)
					continue;
				// strip players of all keys between units
				for (n = 0; n < MAX_ITEMS; n++)
				{
					if (itemlist[n].flags & IT_FLASHLIGHT)
						continue;

					if (itemlist[n].flags & IT_KEY)
						client->client->pers.inventory[n] = 0;
				}

				client->episode_flags = client->client->pers.episode_flags = 0;
			}
		}
	}

	// find an intermission spot
	ent = G_Find (NULL, FOFS(classname), "info_player_intermission");
	if (!ent)
	{	// the map creator forgot to put in an intermission point...
		ent = G_Find (NULL, FOFS(classname), "info_player_start");
		if (!ent)
			ent = G_Find (NULL, FOFS(classname), "info_player_deathmatch");
	}
	else
	{	// chose one of four spots
		i = rand() & 3;
		while (i--)
		{
			ent = G_Find (ent, FOFS(classname), "info_player_intermission");
			if (!ent)	// wrap around the list
				ent = G_Find (ent, FOFS(classname), "info_player_intermission");
		}
	}

	VectorCopy (ent->s.origin, level.intermission_origin);
	VectorCopy (ent->s.angles, level.intermission_angle);

	// move all clients to the intermission point
	for (i=0 ; i<maxclients->value ; i++)
	{
		client = g_edicts + 1 + i;
		if (!client->inuse)
			continue;
		MoveClientToIntermission (client);
	}

	// stop any looping sounds
	for (i=0 ; i<globals.num_edicts ; i++)
	{
		ent = g_edicts + i;
		ent->s.sound = 0;
	}

	// play a music clip
	gi.WriteByte(svc_stufftext);
//	gi.WriteString(va("play world/cypress%i.wav\n", 2+(rand()%4)));
	gi.WriteString("play world/cypress2\n");
	gi.multicast(vec3_origin, MULTICAST_ALL);
}

//===================================================================
//
// Papa - The following are the various scoreboards that I use 
//
//		phear id's confusing format - check qdevels on planetquake if
//		you don't understand this crap
//
//		one hint - dmstr xxx is the rgb color of the text :)
//
//===================================================================
//===================================================================

void SpectatorScoreboardMessage (edict_t *ent)
{
	char	entry[1024];
	char	string[1400];
	int		stringlength;
	int		i, j, k;
	edict_t	*player;
	char	*tag;

	string[0] = 0;
	stringlength = 0;

	Com_sprintf (entry, sizeof(entry),
		"xm %i yv %i dmstr 999 \"Spectators\" ",
		-5*10, -60-49);
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	Com_sprintf (entry, sizeof(entry),
		"xm %i yv %i dmstr 663 \"NAME          ping\" ",
		-5*18, -60-21);
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	for (k=i=0 ; i<maxclients->value ; i++)
	{
		player = g_edicts + 1 + i;
		if (!player->inuse || player->client->pers.spectator != SPECTATING)
			continue;

		if (player->client->pers.nocontact >= 5)
			tag = "666";
		else if (player->client->pers.rconx[0])
			tag = "096";
		else if (player->client->pers.admin > NOT_ADMIN)
			tag = "779";
		else if (player == ent)
			tag = "990";
		else
			tag = "999";	// fullbright

		Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"%-13s %4i\" ",
			-60+k*17, tag, player->client->pers.netname, player->client->ping);
		j = strlen(entry);
		if (stringlength + j >= 1024)
			break;
		strcpy (string + stringlength, entry);
		stringlength += j;
		k++;
	}

	if (k)
		k++;

	for (i=0 ; i<maxclients->value ; i++)
	{
		player = g_edicts + 1 + i;
		if (player->inuse || !player->client || player->client->pers.team || !player->client->pers.connected || !((g_features & GMF_WANT_ALL_DISCONNECTS) || player->client->pers.nocontact < 120))
			continue;

		tag = "666";

		Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"%-13s CNCT\" ",
			-60+k*17, tag, player->client->pers.netname);
		j = strlen(entry);
		if (stringlength + j >= 1024)
			break;
		strcpy (string + stringlength, entry);
		stringlength += j;
		k++;
	}

	if (level.modeset == ENDGAMEVOTE)
	{
		static const char *votenote = "xm -230 yb -40 dmstr 552 \"hit your scoreboard key (f1) for the vote menu\" ";
		j = strlen(votenote);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, votenote);
			stringlength += j;
		}
	}

	if (level.modeset == PUBLIC || level.modeset == MATCH)
	{
		GetChaseMessage(ent, entry);
		j = strlen(entry);
		if (j && stringlength + j < 1024)
		{
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
	}

	gi.WriteByte (svc_layout);
	gi.WriteString (string);
}

void VoteMapScoreboardMessage (edict_t *ent)
{
	char	entry[1024];
	char	temp[64];
	char	string[1400];
	int		stringlength;
	int		i, j, w;
	int		yofs;
	int		count[9];
	edict_t *player;
	const char	*selectheader[] =
		{
			"Please vote your choice for the next map.",
			"Hit the corresponding number (weapon key)",
			"or use [ and ] to place your vote.",
			NULL
		};
	const char	*basechoice[] =
		{
			"1 (Pipe)     ",
			"2 (Pistol)   ",
			"3 (Shotgun)  ",
			"4 (Tommygun) ",
			"5 (HMG)      ",
			"6 (GL)       ",
			"7 (Bazooka)  ",
			"8 (FlameThr) ",
			NULL
		};

	string[0] = 0;
	stringlength = 0;
	yofs = -60-49;
	if (ent->client->pers.screenwidth >= 1152)
		yofs -= 40;

	Com_sprintf (entry, sizeof(entry),"pica 100 xm %i ", -5*41); // set alpha to 100% for map pics
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	for (i=0; selectheader[i]; i++)
	{
		Com_sprintf (entry, sizeof(entry),"yv %i dmstr 863 \"%s\" ",
			yofs, selectheader[i] );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
		yofs += 20;
	}

	memset (&count, 0, sizeof(count));
	for_each_player(player,i)
	{
		count[player->client->mapvote]++;
	}

	// if the screen is wide enough, show all map pics
	if (ent->client->pers.screenwidth >= 1152)
	{
		yofs += 30;

		w = (ent->client->pers.screenwidth - 200) / 4;
		if (w > 270)
			w = 270;

		for (i=0; i < 8; i++)
		{
			int n = (i & 1 ? 5 : 1) + i / 2;
			if (n > num_vote_set)
				continue;
			if (!(i & 1))
			{
				Com_sprintf (entry, sizeof(entry), "xm %i ", ((i / 2) - 2) * w + (w - 192) / 2);
				j = strlen(entry);
				strcpy (string + stringlength, entry);
				stringlength += j;
			}
			if (map_voting_size)
			{
				if (mapsize[vote_set[n]] > 2)
					strcpy(temp, "L");
				else if (mapsize[vote_set[n]] > 1)
					strcpy(temp, "M");
				else if (mapsize[vote_set[n]] > 0)
					strcpy(temp, "S");
				else
					strcpy(temp, " ");
				if (count[n])
					sprintf(temp + 1, "  %d %s", count[n], count[n] == 1 ? "vote" : "votes");
			}
			else if (count[n])
				sprintf(temp, "%d %s", count[n], count[n] == 1 ? "vote" : "votes");
			else
				temp[0] = 0;
			if (vote_winner && n != vote_winner)
			{
				char *col = (ent->client->mapvote == n ? "770" : "777");
				Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"%d. %s\" yv %i dmstr %s \"%s\" ",
					yofs + (i & 1 ? 190 : 0), col, n, maplist[vote_set[n]],
					yofs + (i & 1 ? 190 : 0) + 19, col, temp);
			}
			else
			{
				char *col = (ent->client->mapvote == n ? "990" : "999");
				Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"%d. %s\" yv %i dmstr %s \"%s\" yv %i picn %s ",
					yofs + (i & 1 ? 190 : 0), col, n, maplist[vote_set[n]],
					yofs + (i & 1 ? 190 : 0) + 19, col, temp,
					yofs + (i & 1 ? 190 : 0) + 39, vote_nopic[n] ? "mm/nopic" : maplist[vote_set[n]]);
			}
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
		}

		if (count[0])
		{
			if (ent->client->mapvote == 0)
				Com_sprintf(entry, sizeof(entry), "xm %i yv %i dmstr 990 \"You have not voted\" ",
					-5 * 18, yofs + 380);
			else
				Com_sprintf(entry, sizeof(entry), "xm %i yv %i dmstr 777 \"%d players have not voted\" ",
					-5 * 24, yofs + 380, count[0]);
			j = strlen(entry);
			if (stringlength + j < 1024)
			{
				strcpy (string + stringlength, entry);
				stringlength += j;
			}
		}
	}
	else
	{
		yofs += 10;

		if (count[0])
		{
			if (ent->client->mapvote == 0)
				Com_sprintf(entry, sizeof(entry), "yv %i dmstr %s \"-->      %d players have not voted\" ",
					yofs, vote_winner ? "770" : "990", count[0]);
			else
				Com_sprintf(entry, sizeof(entry), "yv %i dmstr 777 \"         %d players have not voted\" ",
					yofs, count[0]);
			j = strlen(entry);
			strcpy(string + stringlength, entry);
			stringlength += j;
		}

		yofs += 30;

		for (i=1; i <= num_vote_set; i++)
		{
			strcpy(temp, maplist[vote_set[i]]);
			if (map_voting_size)
			{
				if (mapsize[vote_set[i]] > 2)
					strcat(temp, " (L)");
				else if (mapsize[vote_set[i]] > 1)
					strcat(temp, " (M)");
				else if (mapsize[vote_set[i]] > 0)
					strcat(temp, " (S)");
			}
			if (ent->client->mapvote == i)
				Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"--> %s %d %s - %s\" ",
					yofs, vote_winner && i != vote_winner ? "770" : "990", basechoice[i-1], count[i], count[i] == 1 ? "vote " : "votes", temp);
			else
				Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"    %s %d %s - %s\" ",
					yofs, vote_winner && i != vote_winner ? "777" : "999", basechoice[i-1], count[i], count[i] == 1 ? "vote " : "votes", temp);
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
			yofs += 20;
		}

		if (ent->client->mapvote > 0 && !vote_nopic[ent->client->mapvote])
		{
			yofs += 15;
			Com_sprintf (entry, sizeof(entry),
				"xm %i yv %i picn %s ",
				-5*20, yofs, maplist[vote_set[ent->client->mapvote]]);
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
	}

	if (atof(dm_realmode->string) < 0)
	{
		static const char *modes[] = { "STANDARD", "REALMODE", "ROCKETS", "INSTAGIB" };
		Com_sprintf(entry, sizeof(entry),
			"xm -185 yb -60 dmstr 959 \"The weapons next map will be: %s\" ",
			modes[next_random_mode]);
		j = strlen(entry);
		if (stringlength + j < 1024)
		{
			strcpy(string + stringlength, entry);
			stringlength += j;
		}
	}

	{
		static const char *votenote = "xm -230 yb -40 dmstr 552 \"hit your scoreboard key (f1) for the scoreboard\" ";
		j = strlen(votenote);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, votenote);
			stringlength += j;
		}
	}
	gi.WriteByte (svc_layout);
	gi.WriteString (string);
}

void MOTDScoreboardMessage (edict_t *ent)
{
	char	entry[1024];
	char	string[1400];
	int		stringlength;
	int		i, j;
	int		yofs;
	const char	*seperator = "==================================";

	string[0] = 0;
	stringlength = 0;

	yofs = 110 - num_MOTD_lines * 10;
	if (yofs < 0 )
		yofs = 0;

	Com_sprintf (entry, sizeof(entry), "xm 65 yv %i picn /pics/mm/mascot.tga ", yofs - 75 + -60-49);
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	for (i=0; gameheader[i]; i++)
	{
		Com_sprintf (entry, sizeof(entry),
			"xm %i yv %i dmstr 863 \"%s\" ",
			-5*strlen(gameheader[i]), yofs + -60-49, gameheader[i] );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
		yofs += 20;
	}
	yofs += 10;

	Com_sprintf (entry, sizeof(entry),
		"xm %i yv %i dmstr 772 \"%s\" ",
		-5*strlen(seperator), yofs + -60-49, seperator );
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;
	yofs += 30;

	if (num_MOTD_lines)
	{
		for (i=0; i<num_MOTD_lines; i++)
		{
			Com_sprintf (entry, sizeof(entry),
				"xm %i yv %i dmstr 953 \"%s\" ",
				-5*strlen(MOTD[i]), yofs + -60-49, MOTD[i] );
			j = strlen(entry);
			if (stringlength + j < 1024)
			{
				strcpy (string + stringlength, entry);
				stringlength += j;
			}
			yofs += 20;
		}
		yofs += 10;
		Com_sprintf (entry, sizeof(entry),
			"xm %i yv %i dmstr 772 \"%s\" ",
			-5*strlen(seperator), yofs + -60-49, seperator );
		j = strlen(entry);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
		yofs += 30;
	}

	i = GetGameModeMessage(entry, yofs);
	j = strlen(entry);
	if (stringlength + j < 1024)
	{
		strcpy (string + stringlength, entry);
		stringlength += j;
		yofs = i;
	}

	if (ent->client->pers.version < 121)
	{
		yofs += 30;
		Com_sprintf (entry, sizeof(entry), "xm %i yv %i dmstr 990 \"Warning: You are using an old version of Kingpin.\" "
			"xm %i yv %i dmstr 990 \"You should download and install the v1.21 patch.\" ",
			-5*49, yofs + -60-49, -5*49, yofs + -60-49+20);
		j = strlen(entry);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
	}
	else
	{
		int rate = atoi(Info_ValueForKey(ent->client->pers.userinfo, "rate"));
		if (rate < 15000)
		{
			yofs += 30;
			Com_sprintf (entry, sizeof(entry), "xm %i yv %i dmstr 990 \"Warning: You currently have 'rate' set to only %d.\" "
				"xm %i yv %i dmstr 990 \"If you have broadband, at least 15000 is recommended.\" ",
				-5*52, yofs + -60-49, rate, -5*52, yofs + -60-49+20);
			j = strlen(entry);
			if (stringlength + j < 1024)
			{
				strcpy (string + stringlength, entry);
				stringlength += j;
			}
		}
	}

	gi.WriteByte (svc_layout);
	gi.WriteString (string);
}

void RejoinScoreboardMessage (edict_t *ent)
{
	char	entry[1024];
	char	string[1400];
	int		stringlength;
	int		i, j;
	int		yofs;
	const char	*seperator = "==================================";
	const char	*rejoinheader[] =
		{
			"You were just playing on this server.",
			"Would you like to continue where you left off?",
			NULL
		};
	const char	*choices[] =
		{
			"1 - Yes",
			"2 - No",
			NULL
		};

	string[0] = 0;
	stringlength = 0;
	yofs = 100;

	Com_sprintf (entry, sizeof(entry), "xm 65 yv %i picn /pics/mm/mascot.tga ", yofs - 75 + -60-49);
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	for (i=0; gameheader[i]; i++)
	{
		Com_sprintf (entry, sizeof(entry),
			"xm %i yv %i dmstr 863 \"%s\" ",
			-5*strlen(gameheader[i]), yofs + -60-49, gameheader[i] );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
		yofs += 20;
	}
	yofs += 10;

	Com_sprintf (entry, sizeof(entry),
		"xm %i yv %i dmstr 772 \"%s\" ",
		-5*strlen(seperator), yofs + -60-49, seperator );
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;
	yofs += 30;

	for (i=0; rejoinheader[i]; i++)
	{
		Com_sprintf (entry, sizeof(entry),
			"xm %i yv %i dmstr 999 \"%s\" ",
			-5*strlen(rejoinheader[i]), yofs + -60-49, rejoinheader[i] );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
		yofs += 20;
	}
	yofs += 30;

	for (i=0; choices[i]; i++)
	{
		Com_sprintf (entry, sizeof(entry), "xm %i yv %i dmstr 999 \"%s\" ",
			-5*7, yofs + -60-49, choices[i]);
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
		yofs += 20;
	}

	gi.WriteByte (svc_layout);
	gi.WriteString (string);
}

/*
==================
GrabDaLootScoreboardMessage

==================
*/
void GrabDaLootScoreboardMessage (edict_t *ent)
{
	char	entry[1024];
	char	string[1400];
	int		stringlength;
	int		i, j, k;
	int		sorted[MAX_CLIENTS];
	int		sortedscores[MAX_CLIENTS];
	int		score, total, realtotal;
	int		x;
	gclient_t	*cl;
	edict_t		*cl_ent;
	char	*tag;
	int		team;
	const char *header;
	const char	*headerb = "NAME         ping hits depst ";
	const char	*headerd = "NAME         ping hits deaths";
	const char	*headera = "NAME         ping  acc   fav ";
	const char	*headers = "NAME          acc  fav stole ";
	int		yofs = 0, tp;
	int		tmax;
	int		setup = (level.modeset == PREGAME || (level.modeset == MATCHSETUP && (!level.intermissiontime || level.modeframe >= 15 * framerate)));

	if (ent->client->showscores == SCOREBOARD)
		header = (int)teamplay->value == TM_GANGBANG ? headerd : headerb;
	else
		header = (int)teamplay->value == TM_GANGBANG ? headera : headers;

	string[0] = 0;
	stringlength = 0;

	if (!ent->client->showscores)
	{
		if (ent->client->message_time > level.time)
		{
			if ((int)teamplay->value == 1)
				Com_sprintf (entry, sizeof(entry), "You %s $%d", ent->client->message_count < 0 ? "stole" : "deposited", abs(ent->client->message_count));
			else if (ent->client->message_count > 1)
				Com_sprintf (entry, sizeof(entry), "%s FRAG!", ent->client->message_count == 2 ? "DOUBLE" : ent->client->message_count == 3 ? "TRIPLE" : "MULTI");
			else
				Com_sprintf (entry, sizeof(entry), "You fragged %s", ent->client->message_name);
			Com_sprintf (string, sizeof(string), "hud xm %i yv -29 dmstr 999 \"%s\" ", -5*strlen(entry), entry);
			stringlength = strlen(string);
		}
		goto skipscores;
	}

	Com_sprintf (entry, sizeof(entry), "xm %i yt 5 dmstr 752 \"%s\" ", -5*strlen(level.mapname), level.mapname);
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	if (ent->client->showscores == SCOREBOARD)
	{
		if (setup || level.modeset == MATCHCOUNT || (ent->client->pers.spectator == SPECTATING && level.modeset == MATCH))
		{
			yofs = GetGameModeMessage(entry, yofs);
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
		
		if (setup || (ent->client->pers.spectator == SPECTATING && level.modeset != MATCHCOUNT && level.modeset != MATCH && !level.intermissiontime))
		{
			// print the team selection header
			Com_sprintf (entry, sizeof(entry),
				"xm %i yv %i dmstr 999 \"Press the corresponding number to join a team:\" ",
				-5*46, yofs + -60-49);
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
			yofs += 30;

			for (team=1; team<=2; team++)
			{
				Com_sprintf (entry, sizeof(entry),
					"xm %i yv %i dmstr 999 \"%i - %s\" ",
					-9*10, yofs + -60-49, team, team_names[team]);
				j = strlen(entry);
				strcpy (string + stringlength, entry);
				stringlength += j;
				yofs += 20;
			}
			yofs += 10;
		}
		else if (level.modeset == MATCHSETUP && level.intermissiontime)
		{
			Com_sprintf (entry, sizeof(entry), "xm %i yv %i dmstr 999 \"Match Result\" ",
				-5*12, yofs + -60-49);
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
			yofs += 30;
		}
	}

	if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
	{
		// set Y auto-increment (for all dmstr/ds/dt)
		Com_sprintf (entry, sizeof(entry), "yi 17 ");
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
	}

	total = 0;
	for (i=0 ; i<game.maxclients ; i++)
	{
		cl = &game.clients[i];
		if (!cl->pers.team || !cl->pers.connected || !((g_features & GMF_WANT_ALL_DISCONNECTS) || cl->pers.nocontact < 120))
			continue;
		total++;
	}

	j = (ent->client->showscores == SCOREBOARD ? (setup && !level.intermissiontime ? 23 : 26) : ent->client->pers.pfeatures & PF_LAYOUT_DT_YI ? 34 : 48);
	if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
		j -= 6;
	tmax = (1024 - 310 - stringlength) / j;
	if (tmax < total)
		tmax /= 2;

	x = -(strlen(header) + 2) * 10;	// 10 pixels per char

	for (team=1; team<=2; team++)
	{
		// Team header
		Com_sprintf (entry, sizeof(entry),
			"xm %i yv %i tscore %i xm %i teampic %i dmstr 677 \"%s\" ",
			x+14*10, yofs + -60-49, team, x, team, team_names[team]);
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;

		// sort the clients by score
		tp = total = 0;
		for (i=0 ; i<game.maxclients ; i++)
		{
			cl = &game.clients[i];
			cl_ent = g_edicts + 1 + i;
			if (cl->pers.team != team || !cl->pers.connected || !((g_features & GMF_WANT_ALL_DISCONNECTS) || cl->pers.nocontact < 120))
				continue;

			if (!cl_ent->inuse)
				score = -999;
			else if ((int)teamplay->value == TM_GANGBANG)
				score = (cl->resp.score<<8) - cl->resp.deposited;
			else
				score = (cl->resp.deposited<<4) + cl->resp.score;

			for (j=0 ; j<total ; j++)
			{
				if (score > sortedscores[j] || (score == sortedscores[j] && cl_ent == ent))
					break;
			}
			for (k=total ; k>j ; k--)
			{
				sorted[k] = sorted[k-1];
				sortedscores[k] = sortedscores[k-1];
			}
			sorted[j] = i;
			sortedscores[j] = score;
			total++;

			tp += cl->ping;
		}

		realtotal = total;
		if (total > tmax)
			total = tmax;

		Com_sprintf (entry, sizeof(entry),
			"yv %i dmstr 663 \"%s\" ",
			yofs + -60-21, header );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;

		if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
		{
			// set Y start position for players list
			Com_sprintf (entry, sizeof(entry), "yv %i ", yofs + -60);
			j = strlen(entry);
			strcpy (string + stringlength, entry);
			stringlength += j;
		}

		for (i=0 ; i<total ; i++)
		{
			cl = &game.clients[sorted[i]];
			cl_ent = g_edicts + 1 + sorted[i];

			if (level.modeset == PREGAME && cl->resp.ready)
				tag = "797";
			else if (cl_ent == ent)
				tag = "990";
			else if (cl->pers.rconx[0])
				tag = "096";
			else if (cl->pers.admin > NOT_ADMIN)
				tag = "779";
			else
				tag = "999";	// fullbright

			if (!cl_ent->inuse)
			{
				tag = "666";
				if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
					Com_sprintf (entry, sizeof(entry), "dmstr %s \"%-13s  connecting\" ",
						tag, cl->pers.netname);
				else
					Com_sprintf (entry, sizeof(entry), "yv %i dmstr %s \"%-13s  connecting\" ",
						yofs + -60+i*17, tag, cl->pers.netname);
			}
			else if (ent->client->showscores == SCOREBOARD)
			{
				if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
					Com_sprintf (entry, sizeof(entry),
						"ds %s %i %i %i %i ",
						tag, sorted[i], cl->ping, cl->resp.score, cl->resp.deposited);
				else
					Com_sprintf (entry, sizeof(entry),
						"yv %i ds %s %i %i %i %i ",
						yofs + -60+i*17, tag, sorted[i], cl->ping, cl->resp.score, cl->resp.deposited);
			}
			else
			{
				int fc = 0;
				const char *fn = "-";
				for (j=0; j<8; j++)
				{
					if (cl->resp.fav[j] > fc)
					{
						fc = cl->resp.fav[j];
						if (j == 1 && dm_realmode->value == 3)
							fn = weapnames[8];
						else
							fn = weapnames[j];
					}
				}
				if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
				{
					if ((int)teamplay->value == TM_GANGBANG)
						Com_sprintf (entry, sizeof(entry),
							"dt %s %i \"%4i %4i  %4s\" ",
							tag, sorted[i], cl->ping,
							cl->resp.accshot ? cl->resp.acchit * 1000 / cl->resp.accshot : 0, fn);
					else
						Com_sprintf (entry, sizeof(entry),
							"dt %s %i \"%4i %4s %5i\" ",
							tag, sorted[i],
							cl->resp.accshot ? cl->resp.acchit * 1000 / cl->resp.accshot : 0, fn, cl->resp.stole);
				}
				else
				{
					if ((int)teamplay->value == TM_GANGBANG)
						Com_sprintf (entry, sizeof(entry),
							"yv %i dmstr %s \"%-13s%4i %4i  %4s\" ",
							yofs + -60+i*17, tag, cl->pers.netname, cl->ping,
							cl->resp.accshot ? cl->resp.acchit * 1000 / cl->resp.accshot : 0, fn);
					else
						Com_sprintf (entry, sizeof(entry),
							"yv %i dmstr %s \"%-13s%4i %4s %5i\" ",
							yofs + -60+i*17, tag, cl->pers.netname,
							cl->resp.accshot ? cl->resp.acchit * 1000 / cl->resp.accshot : 0, fn, cl->resp.stole);
				}
			}
			j = strlen(entry);
			if (stringlength + j >= 1024)
				break;
			strcpy (string + stringlength, entry);
			stringlength += j;
		}

		if (realtotal > i || (ent->client->showscores == SCOREBOARD && realtotal > 1))
		{
			Com_sprintf (entry, sizeof(entry),
				ent->client->showscores == SCOREBOARD ? "yv %i dmstr 777 \"(%i players, %i avg)\" " : "yv %i dmstr 777 \"(%i players)\" ",
				yofs + -60+i*17 + 6, realtotal, tp / realtotal );
			j = strlen(entry);
			if (stringlength + j >= 1024)
				break;
			strcpy (string + stringlength, entry);
			stringlength += j;
		}

		x = -8;
	}

	if (level.modeset == ENDGAMEVOTE)
	{
		static const char *votenote = "xm -230 yb -40 dmstr 552 \"hit your scoreboard key (f1) for the vote menu\" ";
		j = strlen(votenote);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, votenote);
			stringlength += j;
		}
	}
	else if (level.modeset == PREGAME && level.pregameframes > 4 * framerate && !ent->client->pers.spectator)
	{
		static const char *readynote[2] = {
			"xm -105 yb -40 dmstr 797 \"press FIRE when ready\" ",
			"xm -25 yb -40 dmstr 797 \"ready\" "
		};
		j = strlen(readynote[!!ent->client->resp.ready]);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, readynote[!!ent->client->resp.ready]);
			stringlength += j;
		}
	}

skipscores:

	if (level.modeset == PUBLIC || level.modeset == MATCH)
	{
		GetChaseMessage(ent, entry);
		j = strlen(entry);
		if (j && stringlength + j < 1024)
		{
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
	}

	gi.WriteByte (svc_layout);
	gi.WriteString (string);
}


/*
==================
DeathmatchScoreboardMessage

==================
*/
void DeathmatchScoreboardMessage (edict_t *ent)
{
	char	entry[1024];
	char	string[1400];
	int		stringlength;
	int		i, j, k;
	int		sorted[MAX_CLIENTS];
	int		sortedscores[MAX_CLIENTS];
	int		score, total, realtotal;
	gclient_t	*cl;
	edict_t		*cl_ent;
	char	*tag;
	int		tmax;

	string[0] = 0;
	stringlength = 0;

	if (!ent->client->showscores)
	{
		if (ent->client->message_time > level.time)
		{
			int rank = 1;
			int entscore = (ent->client->resp.score<<8) - ent->client->resp.deposited;
			for (i=0 ; i<game.maxclients ; i++)
			{
				cl = &game.clients[i];
				cl_ent = g_edicts + 1 + i;
				if (!cl_ent->inuse || cl->pers.spectator == SPECTATING)
					continue;
				score = (cl->resp.score<<8) - cl->resp.deposited;
				if (score > entscore)
					rank++;
			}
			if (ent->client->message_count > 1)
				Com_sprintf (entry, sizeof(entry), "%s FRAG!", ent->client->message_count == 2 ? "DOUBLE" : ent->client->message_count == 3 ? "TRIPLE" : "MULTI");
			else
				Com_sprintf (entry, sizeof(entry), "You fragged %s%s", ent->client->message_name, ent->client->message_bonus ? " and got a bonus hit!" : "");
			Com_sprintf (string, sizeof(string), "hud xm %i yv -50 dmstr 999 \"%s\" ", -5*strlen(entry), entry);
			stringlength = strlen(string);
			if (rank <= 20)
			{
				Com_sprintf (entry, sizeof(entry), "%d%s place", rank, rank == 1 ? "st" : rank == 2 ? "nd" : rank == 3 ? "rd" : "th");
				Com_sprintf (string + stringlength, sizeof(string) - stringlength, "xm %i yv -29 dmstr 888 \"%s\" ", -5*strlen(entry), entry);
				stringlength = strlen(string);
			}
		}
		goto skipscores;
	}

	// sort the clients by score
	total = 0;
	for (i=0 ; i<game.maxclients ; i++)
	{
		cl = &game.clients[i];
		cl_ent = g_edicts + 1 + i;
		if (!cl_ent->inuse || (cl->pers.spectator == SPECTATING && !level.intermissiontime))
			continue;

		score = (cl->resp.score<<8) - cl->resp.deposited;

		for (j=0 ; j<total ; j++)
		{
			if (score > sortedscores[j] || (score == sortedscores[j] && cl_ent == ent))
				break;
		}
		for (k=total ; k>j ; k--)
		{
			sorted[k] = sorted[k-1];
			sortedscores[k] = sortedscores[k-1];
		}
		sorted[j] = i;
		sortedscores[j] = score;
		total++;
	}

	realtotal = total;

	Com_sprintf (entry, sizeof(entry), "xm %i yt 5 dmstr 752 \"%s\" ", -5*strlen(level.mapname), level.mapname);
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	// Send the current leader
	if (total)
	{
		Com_sprintf (entry, sizeof(entry),
			"leader %i ",
			sorted[0] );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
	}

	// header
	if (ent->client->showscores == SCOREBOARD)
		Com_sprintf (entry, sizeof(entry),
			"xr %i yv %i dmstr 663 \"NAME         ping time  hits\" ",
			-36*10 - 10, -60+-21 );
	else
		Com_sprintf (entry, sizeof(entry),
			"xr %i yv %i dmstr 663 \"NAME        deaths  acc  fav\" ",
			-36*10 - 10, -60+-21 );
	j = strlen(entry);
	strcpy (string + stringlength, entry);
	stringlength += j;

	tmax = (1024 - stringlength) / (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI ? 28 : 48);
	if (tmax > 21)
		tmax = 21;
	if (total > tmax)
		total = tmax - 1;

	if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
	{
		// set Y start position and auto-increment for players list
		Com_sprintf (entry, sizeof(entry), "yv -60 yi 17 ");
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
	}

	for (i=0 ; i<total ; i++)
	{
		cl = &game.clients[sorted[i]];
		cl_ent = g_edicts + 1 + sorted[i];

		if (level.modeset == PREGAME && cl->resp.ready)
			tag = "797";
		else if (cl_ent == ent)
			tag = "990";
		else if (cl->pers.rconx[0])
			tag = "096";
		else if (cl->pers.admin > NOT_ADMIN)
			tag = "779";
		else
			tag = "999";	// fullbright

		if (ent->client->showscores == SCOREBOARD)
		{
			if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
				Com_sprintf (entry, sizeof(entry),
					"ds %s %i %i %i %i ",
					tag, sorted[i], cl->ping, cl->resp.time / (60 * framerate), cl->resp.score);
			else
				Com_sprintf (entry, sizeof(entry),
					"yv %i ds %s %i %i %i %i ",
					-60 + i * 17, tag, sorted[i], cl->ping, cl->resp.time / (60 * framerate), cl->resp.score);
		}
		else
		{
			int fc = 0;
			const char *fn = "-";
			for (j=0; j<8; j++)
			{
				if (cl->resp.fav[j] > fc)
				{
					fc = cl->resp.fav[j];
					if (j == 1 && dm_realmode->value == 3)
						fn = weapnames[8];
					else
						fn = weapnames[j];
				}
			}
			if (ent->client->pers.pfeatures & PF_LAYOUT_DT_YI)
				Com_sprintf (entry, sizeof(entry),
					"dt %s %i \"%5i %4i %4s\" ",
					tag, sorted[i], cl->resp.deposited, cl->resp.accshot ? cl->resp.acchit * 1000 / cl->resp.accshot : 0, fn);
			else
				Com_sprintf (entry, sizeof(entry),
					"yv %i dmstr %s \"%-13s%5i %4i %4s\" ",
					-60+i*17, tag, cl->pers.netname, cl->resp.deposited, cl->resp.accshot ? cl->resp.acchit * 1000 / cl->resp.accshot : 0, fn);
		}
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
	}

	if (realtotal > i)
	{
		Com_sprintf (entry, sizeof(entry),
			"yv %i dmstr 777 \"(%i players)\" ",
			-60+i*17+6, realtotal );
		j = strlen(entry);
		strcpy (string + stringlength, entry);
		stringlength += j;
	}

	if (level.modeset == ENDGAMEVOTE)
	{
		static const char *votenote = "xm -230 yb -40 dmstr 552 \"hit your scoreboard key (f1) for the vote menu\" ";
		j = strlen(votenote);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, votenote);
			stringlength += j;
		}
	}
	else if (level.modeset == PREGAME && level.pregameframes > 4 * framerate && !ent->client->pers.spectator)
	{
		static const char *readynote[2] = {
			"xm -105 yb -40 dmstr 797 \"press FIRE when ready\" ",
			"xm -25 yb -40 dmstr 797 \"ready\" "
		};
		j = strlen(readynote[!!ent->client->resp.ready]);
		if (stringlength + j < 1024)
		{
			strcpy (string + stringlength, readynote[!!ent->client->resp.ready]);
			stringlength += j;
		}
	}

skipscores:
	
	if (level.modeset == PUBLIC || level.modeset == MATCH)
	{
		GetChaseMessage(ent, entry);
		j = strlen(entry);
		if (j && stringlength + j < 1024)
		{
			strcpy (string + stringlength, entry);
			stringlength += j;
		}
	}

	gi.WriteByte (svc_layout);
	gi.WriteString (string);
}

/*
==================
DeathmatchScoreboard

Draw instead of help message.
Note that it isn't that hard to overflow the 1400 byte message limit!
==================
*/

// Papa - Here is where i determine what scoreboard to display

void DeathmatchScoreboard (edict_t *ent)
{
	if (ent->client->showscores == SCORE_MAP_VOTE && level.modeset != ENDGAMEVOTE)
		ent->client->showscores = NO_SCOREBOARD;

	switch (ent->client->showscores)
	{
		case SCORE_MOTD:
			MOTDScoreboardMessage(ent);
			break;
		case SCORE_REJOIN:
			RejoinScoreboardMessage(ent);
			break;
		case SPECTATORS:
			SpectatorScoreboardMessage(ent);
			break;
		case SCORE_MAP_VOTE:
			VoteMapScoreboardMessage(ent);
			break;
		default:
			if (teamplay->value)
				GrabDaLootScoreboardMessage(ent);
			else
				DeathmatchScoreboardMessage(ent);
	}

	gi.unicast (ent, !ent->client->resp.scoreboard_time);

	// set next refresh
	if (ent->client->showscores == NO_SCOREBOARD || ent->client->showscores == SCORE_REJOIN)
		ent->client->resp.scoreboard_time = 1e10;
	else if (ent->client->showscores == SCORE_MAP_VOTE && !vote_winner)
		ent->client->resp.scoreboard_time = level.time + 1;
	else
		ent->client->resp.scoreboard_time = level.time + 3;
}


/*
==================
Cmd_Score_f

Display the scoreboard
==================
*/

// Papa - This is the start of the scoreboard command, this sets the showscores value
  
void Cmd_Score_f (edict_t *ent)
{
	int		i;
	edict_t	*dood;

	ent->client->showinventory = false;
	ent->client->message_time = 0;

	if (ent->client->showscores == SCORE_REJOIN)
	{
		ClientRejoin(ent, false);
		return;
	}

	if (level.modeset == ENDGAMEVOTE && vote_winner)
		return;

	while (1)
	{
		ent->client->showscores++;
		if (ent->client->showscores > SCORE_MAP_VOTE)
			ent->client->showscores = 0;

		switch (ent->client->showscores)
		{
			case NO_SCOREBOARD:
				if (!level.intermissiontime && !(level.modeset == MATCH && no_spec->value && !ent->client->pers.admin && !ent->client->pers.rconx[0]))
					goto done;
				break;
			case SCOREBOARD:
				goto done;
			case SCOREBOARD2:
				for_each_player(dood, i)
				{
					if (dood->client->pers.spectator != SPECTATING && dood->client->resp.time)
						goto done;
				}
				break;
			case SPECTATORS:
				if (teamplay->value || !level.intermissiontime)
				{
					for (i=0 ; i<maxclients->value ; i++)
					{
						dood = g_edicts + 1 + i;
						if (dood->client && ((dood->inuse && dood->client->pers.spectator == SPECTATING)
							|| (!dood->inuse && !dood->client->pers.team && dood->client->pers.connected
								&& ((g_features & GMF_WANT_ALL_DISCONNECTS) || dood->client->pers.nocontact < 120))))
							goto done;
					}
				}
				break;
			case SCORE_MAP_VOTE:
				if (level.modeset == ENDGAMEVOTE)
					goto done;
				break;
		}
	}

done:
	ent->client->resp.scoreboard_time = 0;
}


/*
==================
Cmd_Help_f

Display the current help message
==================
*/
void Cmd_Help_f (edict_t *ent, int page)
{
	// this is for backwards compatability
	Cmd_Score_f (ent);
}


/*
===============
G_SetStats
===============
*/
void G_SetStats (edict_t *ent)
{
	gitem_t		*item;

	if (IsDroppedFrame(ent))
		return;

	ent->client->ps.stats[STAT_SWITCH_CAMERA] = ent->client->camera_switch;
	ent->client->camera_switch = false;

	// if chasecam, show stats of player we are following
	if (ent->client->chase_target && ent->client->chase_target->client)
	{
		memcpy(ent->client->ps.stats, ent->client->chase_target->client->ps.stats, 31 * 2); // keep own STAT_SWITCH_CAMERA
		ent->client->ps.stats[STAT_LAYOUTS] = 1;

		if (ent->client->chase_mode != EYECAM_CHASE && (int)teamplay->value == 1)
			ent->client->ps.stats[23] = 0;

		// keep own score for server browsers
		ent->client->ps.stats[STAT_FRAGS] = ent->client->resp.score;
		ent->client->ps.stats[STAT_DEPOSITED] = ent->client->resp.deposited;

		return;
	}

	//
	// health
	//
	// JOSEPH 23-MAR-99
	{	
		int     index1, index2, index3;
		
		item = FindItem ("Cash");
		index1 = ITEM_INDEX (item);
		item = FindItem ("Large Cash Bag");
		index2 = ITEM_INDEX (item);
		item = FindItem ("Small Cash Bag");
		index3 = ITEM_INDEX (item);
		
		if (!((ent->client->ps.stats[STAT_PICKUP_STRING] == CS_ITEMS+index1) ||
			  (ent->client->ps.stats[STAT_PICKUP_STRING] == CS_ITEMS+index2) ||
			  (ent->client->ps.stats[STAT_PICKUP_STRING] == CS_ITEMS+index3)))
			ent->client->ps.stats[STAT_CASH_PICKUP] = 0;

		if (ent->client->invincible_framenum > level.framenum && ent->client->pers.spectator != SPECTATING)
		{
			item = FindItem ("Helmet Armor Heavy");
			ent->client->ps.stats[STAT_ARMOR1] = 2023;
			item = FindItem ("Jacket Armor heavy");
			ent->client->ps.stats[STAT_ARMOR2] = 2023;
			item = FindItem ("Legs Armor Heavy");
			ent->client->ps.stats[STAT_ARMOR3] = 2023;
		}
		else
		{
			// JOSEPH 1-APR-99-B
			item = FindItem ("Helmet Armor");
			ent->client->ps.stats[STAT_ARMOR1] = ent->client->pers.inventory[ITEM_INDEX(item)];
			item = FindItem ("Jacket Armor");
			ent->client->ps.stats[STAT_ARMOR2] = ent->client->pers.inventory[ITEM_INDEX(item)];
			item = FindItem ("Legs Armor");
			ent->client->ps.stats[STAT_ARMOR3] = ent->client->pers.inventory[ITEM_INDEX(item)];
			item = FindItem ("Helmet Armor Heavy");
			if (ent->client->pers.inventory[ITEM_INDEX(item)])
				ent->client->ps.stats[STAT_ARMOR1] = ent->client->pers.inventory[ITEM_INDEX(item)] + 1024;
			item = FindItem ("Jacket Armor heavy");
			if (ent->client->pers.inventory[ITEM_INDEX(item)])
				ent->client->ps.stats[STAT_ARMOR2] = ent->client->pers.inventory[ITEM_INDEX(item)] + 1024;
			item = FindItem ("Legs Armor Heavy");
			if (ent->client->pers.inventory[ITEM_INDEX(item)])
				ent->client->ps.stats[STAT_ARMOR3] = ent->client->pers.inventory[ITEM_INDEX(item)] + 1024;
			// END JOSEPH		
		}
	}
	// END JOSEPH

	ent->client->ps.stats[STAT_HEALTH] = ent->health;

	//
	// ammo
	//
	
	// JOSEPH 28-APR-99
	if (!ent->client->ammo_index || dm_realmode->value == 3) // no ammo in instagib mode
	{
		ent->client->ps.stats[STAT_AMMO_ICON] = 0;
		ent->client->ps.stats[STAT_AMMO] = 0;
	}
	else
	{
		item = &itemlist[ent->client->ammo_index];
		ent->client->ps.stats[STAT_AMMO_ICON] = gi.imageindex (item->icon);
		ent->client->ps.stats[STAT_AMMO] = ent->client->pers.inventory[ent->client->ammo_index];
	}

	// RAFAEL 01-11-99
	// JOSEPH 9-MAR-99
	if (ent->client->ammo_index)
	{
		item = &itemlist[ent->client->ammo_index];
	}
	else
	{
		item = NULL;
	}

	if ((item) && (item->pickup_name) && (((!strcmp(item->pickup_name, "Gas")))))
	{
		ent->client->ps.stats[STAT_CLIP] = -1;
	}
	else
	{
		ent->client->ps.stats[STAT_CLIP] = ent->client->pers.weapon_clip[ent->client->clip_index];
	}
	// END JOSEPH
	
	//
	// money
	//

	// Ridah, 26-may-99, show frag count
	if ((int)teamplay->value != 1)
		ent->client->ps.stats[STAT_CASH] = ent->client->resp.score;
	else	// show cash
		ent->client->ps.stats[STAT_CASH] = ent->client->pers.currentcash;

	ent->client->ps.stats[STAT_FORCE_HUD] = 0;
	// END JOSEPH

	// JOSEPH 4-MAR-99
	ent->client->ps.stats[STAT_HIDE_HUD] = 0;
	// END JOSEPH    

	// JOSEPH 2-FEB-99
	if (level.time > ent->client->hud_enemy_talk_time)
	{
		ent->client->ps.stats[STAT_HUD_ENEMY_TALK] = 0;
	}
	else if ((ent->client->hud_enemy_talk_time - level.time) > 1.0)
	{
		ent->client->ps.stats[STAT_HUD_ENEMY_TALK_TIME] = 255;		
	}
	else
	{
		ent->client->ps.stats[STAT_HUD_ENEMY_TALK_TIME] =
			(short)((255.0/1.0)*(ent->client->hud_enemy_talk_time - level.time));
		if (ent->client->ps.stats[STAT_HUD_ENEMY_TALK_TIME] < 0)
			ent->client->ps.stats[STAT_HUD_ENEMY_TALK_TIME] = 0;
	}
	
	if (level.time > ent->client->hud_self_talk_time)
	{
		ent->client->ps.stats[STAT_HUD_SELF_TALK] = 0;
	}
	else if ((ent->client->hud_self_talk_time - level.time) > 1.0)
	{
		ent->client->ps.stats[STAT_HUD_SELF_TALK_TIME] = 255;		
	}
	else
	{
		ent->client->ps.stats[STAT_HUD_SELF_TALK_TIME] =
			(short)((255.0/1.0)*(ent->client->hud_self_talk_time - level.time));
		if (ent->client->ps.stats[STAT_HUD_SELF_TALK_TIME] < 0)
			ent->client->ps.stats[STAT_HUD_SELF_TALK_TIME] = 0;
	}
	// END JOSEPH	

	// JOSEPH 4-FEB-99-C
	ent->client->ps.stats[STAT_HUD_INV] = 0;

	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Battery"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 1;

	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Coil"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 2;

	// JOSEPH 17-MAR-99
	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Watch"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 4;
	// END JOSEPH

	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Safe docs"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 8;

	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Fuse"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 16;
	
	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Valve"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 32;
	// END JOSEPH

	// JOSEPH 10-JUN-99
	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Lizzy Head"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 64;
	
	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Whiskey"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 128;

	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Oil Can"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 256;	

	if (ent->client->pers.inventory[ITEM_INDEX(FindItem ("Ticket"))])
		ent->client->ps.stats[STAT_HUD_INV] |= 512;		
	// END JOSEPH

	//
	// pickup message
	//
	// JOSEPH 25-JAN-99
	if (level.time > ent->client->pickup_msg_time)
	{
		ent->client->ps.stats[STAT_PICKUP_ICON] = 0;
		ent->client->ps.stats[STAT_PICKUP_STRING] = 0;
		ent->client->ps.stats[STAT_PICKUP_COUNT] = 0;	
	}
	else if ((ent->client->pickup_msg_time - level.time) > 1.5)
	{
		ent->client->ps.stats[STAT_PICKUP_COUNT] = 255;		
	}
	else
	{
		ent->client->ps.stats[STAT_PICKUP_COUNT] =
			(short)((255.0/1.5)*(ent->client->pickup_msg_time - level.time));
		if (ent->client->ps.stats[STAT_PICKUP_COUNT] < 0)
			ent->client->ps.stats[STAT_PICKUP_COUNT] = 0;
	}
	// END JOSEPH

	{
		float time = level.modeframe * FRAMETIME;
		int stat = 0;
		switch (level.modeset)
		{
			case PREGAME:
				stat = ceil(level.pregameframes * FRAMETIME);
				break;
			case MATCHCOUNT:
				stat = 15 - (int)time;
				break;
			case ENDGAME:
				stat = 20 - (int)time;
				break;
			case ENDGAMEVOTE:
				stat = 30 - (int)time;
				break;
			case MATCH:
			case PUBLIC:
				if ((int)timelimit->value)
				{
					if (time > (int)timelimit->value * 60 - 60)
						stat = (int)timelimit->value * 60 - (int)time;
					else
						stat = (int)timelimit->value - time / 60;
				}
				break;
		}
		ent->client->ps.stats[STAT_TIMER] = (stat > 0 ? stat : 0);
	}
	
	//
	// selected item
	//
	ent->client->ps.stats[STAT_SELECTED_ITEM] = ent->client->pers.selected_item;

	//
	// layouts
	//
	ent->client->ps.stats[STAT_LAYOUTS] = (ent->client->pers.spectator == SPECTATING);
	if (ent->client->showscores || ent->deadflag)
		ent->client->ps.stats[STAT_LAYOUTS] = 1;
	else if (ent->client->showinventory && ent->solid != SOLID_NOT)
		ent->client->ps.stats[STAT_LAYOUTS] = 2;
	else if (ent->client->message_time > level.time)
		ent->client->ps.stats[STAT_LAYOUTS] = 1;

	//
	// frags
	//
	ent->client->ps.stats[STAT_FRAGS] = ent->client->resp.score;
	ent->client->ps.stats[STAT_DEPOSITED] = ent->client->resp.deposited;

	// Teamplay
	if (teamplay->value)
	{
		int i;

		// show team scores
		for (i=0; i<2; i++)
		{
			ent->client->ps.stats[STAT_TEAM1_SCORE + i] = team_cash[1+i];	// set score
			ent->client->ps.stats[STAT_TEAM1_FLASH + i] = 0;	// set normal
			if (last_safe_withdrawal[i+1] > last_safe_deposit[i+1])
			{
				if (last_safe_withdrawal[i+1] > (level.time - 3.0))
					ent->client->ps.stats[STAT_TEAM1_FLASH + i] = 2;	// flash red
			}
			else
			{
				if (last_safe_deposit[i+1] > (level.time - 3.0))
					ent->client->ps.stats[STAT_TEAM1_FLASH + i] = 1;	// flash green
			}
		}

		if ((int)teamplay->value == 1)
		{
			// show bagged cash
			ent->client->ps.stats[STAT_BAGCASH] = ent->client->pers.bagcash;
			ent->client->ps.stats[23] = 0;
			if (ent->client->pers.team)
			{
				edict_t *best = NULL;
				float dist, bestdist = 2048;
				vec3_t vieworg, forward, dir;
				edict_t	*dood;

				VectorAdd(ent->s.origin, ent->client->ps.viewoffset, vieworg);
				AngleVectors(ent->client->ps.viewangles, forward, NULL, NULL);
				for_each_player(dood, i)
				{
					if (dood == ent || dood->solid == SOLID_NOT)
						continue;
					VectorSubtract(dood->s.origin, vieworg, dir);
					dir[2] += (dood->maxs[2] + dood->mins[2]) / 2;
					dist = VectorNormalize(dir) - 20;
					if (dist > 0 && dist < bestdist && DotProduct(dir, forward) > 1 - 4 / dist && gi.inPVS(vieworg, dood->s.origin))
					{
						best = dood;
						bestdist = dist;
					}
				}
				if (best && ent->client->pers.team == best->client->pers.team)
					ent->client->ps.stats[23] = best->client->pers.bagcash + best->client->pers.currentcash;
			}
		}

		// team indicators (ifeq/bit statusbar options aren't supported by Kingpin so need to use 2 stat slots)
		ent->client->ps.stats[24] = (ent->client->pers.team == 1);
		ent->client->ps.stats[25] = (ent->client->pers.team == 2);
	}
	else
	{
		ent->client->ps.stats[24] = (ent->client->pers.spectator != SPECTATING);
		if (dm_realmode->value == 3)
			ent->client->ps.stats[25] = ent->client->resp.accshot ? ent->client->resp.acchit * 1000 / ent->client->resp.accshot : 0;
	}
}

// JOSEPH 16-DEC-98

#ifdef EXTENDED_HUD
void SetExtendedHUD(edict_t *ent, char *string, qboolean reliable)
{
	int maxlen;

	if (!reliable && !strcmp(string, ent->client->resp.exhud))
		return;

	// check it doesn't exceed the HUD size limit
	maxlen = (CS_SERVER_VERSION - level.cs_statusbarex) * MAX_QPATH - 1;
	if (strlen(string) > maxlen)
	{
		gi.dprintf("HUD size limit exceeded\n");
		string[maxlen] = 0;
	}

#define svc_configstring 15
	gi.WriteByte(svc_configstring);
	gi.WriteShort(level.cs_statusbarex);
	gi.WriteString(string);
	gi.unicast(ent, reliable);

	strcpy(ent->client->resp.exhud, string);
}
#endif
