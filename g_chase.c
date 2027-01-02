#include "g_local.h"

void UpdateChaseCam(edict_t *ent)
{
	static vec3_t	mins = {-10, -10, -10}, maxs = {10, 10, 10};
	vec3_t o, ownerv;
	edict_t *targ;
	vec3_t forward;
	trace_t trace;
	int i;
	float dist, d;

	targ = ent->client->chase_target;
	VectorCopy(targ->s.origin, ownerv);

	if (ent->client->chase_mode == EYECAM_CHASE)
	{
		ent->client->chase_dist = 20;
		ent->client->chase_height = targ->viewheight;
		if (g_features & GMF_CLIENTPOV)
		{
			// can remove the target's body from view, so no need to move ahead of them
			VectorCopy(ownerv, ent->s.origin);
		}
		else
		{
			AngleVectors(targ->client->v_angle, forward, NULL, NULL);
			if (forward[2] < 0)
				forward[2] = 0;
			VectorNormalize(forward);
			VectorMA(ownerv, 45, forward, o);
			trace = gi.trace(ownerv, mins, maxs, o, targ, MASK_SOLID);
			VectorCopy(trace.endpos, ent->s.origin);
		}
		ent->client->ps = targ->client->ps;
	}
	else
	{
		dist = ent->client->chase_mode == LOCKED_CHASE ? 100 : 150;
		if (ent->client->camera_switch)
		{
			ent->client->chase_dist = dist;
			ent->client->chase_height = targ->viewheight;
		}
		else
		{
			d = dist - ent->client->chase_dist;
			if (d)
			{
				if (d <= 350.0 / ent->client->framerate)
					ent->client->chase_dist = dist;
				else
					ent->client->chase_dist += 350.0 / ent->client->framerate;
			}
			d = targ->viewheight - ent->client->chase_height;
			if (d)
			{
				if (fabs(d) <= 90.0 / ent->client->framerate)
					ent->client->chase_height = targ->viewheight;
				else if (d > 0)
					ent->client->chase_height += 90.0 / ent->client->framerate;
				else
					ent->client->chase_height -= 90.0 / ent->client->framerate;
			}
		}
		if (ent->client->chase_mode == LOCKED_CHASE)
		{
			VectorCopy(targ->client->v_angle, ent->client->ps.viewangles);
			ent->client->ps.viewangles[PITCH] = 15 + ent->client->ps.viewangles[PITCH] / 2;
			if (targ->deadflag)
				ent->client->ps.viewangles[YAW] = targ->client->ps.viewangles[YAW];
		}
		AngleVectors(ent->client->ps.viewangles, forward, NULL, NULL);
		VectorNormalize(forward);
		ownerv[2] += ent->client->chase_height;
		VectorMA(ownerv, -ent->client->chase_dist, forward, o);
		trace = gi.trace(ownerv, mins, maxs, o, targ, MASK_SOLID);
		VectorCopy(trace.endpos, ent->s.origin);
		ent->client->chase_dist *= trace.fraction;
	}

	ent->viewheight = 0;
	ent->client->ps.pmove.pm_type = PM_FREEZE;
	ent->client->ps.pmove.pm_flags = PMF_NO_PREDICTION
		| (targ->client->ps.pmove.pm_flags & ~(PMF_TIME_WATERJUMP | PMF_TIME_LAND | PMF_TIME_TELEPORT));
	if (ent->client->chase_mode != EYECAM_CHASE || !targ->deadflag)
		ent->client->ps.pmove.pm_flags &= ~PMF_CHASECAM;
	// store the chase target in pm_time (read by patch)
	ent->client->ps.pmove.pm_time = targ - g_edicts;
	gi.linkentity(ent);
}

void ChaseNext(edict_t *ent)
{
	int i;
	edict_t *e;

	i = ent->client->chase_target - g_edicts;
	do
	{
		i++;
		if (i > maxclients->value)
			i = 1;
		e = g_edicts + i;
		if (e->inuse && e->solid != SOLID_NOT)
		{
			ent->client->chase_target = e;
			ent->client->camera_switch = true;
			ent->client->resp.scoreboard_time = 0;
			return;
		}
	}
	while (e != ent->client->chase_target);

	ChaseStop(ent);
}

void ChasePrev(edict_t *ent)
{
	int i;
	edict_t *e;

	i = ent->client->chase_target - g_edicts;
	do
	{
		i--;
		if (i < 1)
			i = maxclients->value;
		e = g_edicts + i;
		if (e->inuse && e->solid != SOLID_NOT)
		{
			ent->client->chase_target = e;
			ent->client->camera_switch = true;
			ent->client->resp.scoreboard_time = 0;
			return;
		}
	}
	while (e != ent->client->chase_target);

	ChaseStop(ent);
}

void ChaseStart(edict_t *ent)
{
	int i;
	edict_t *e;
	float dist, bestdist = 99999;

	for (i=1; i<=maxclients->value; i++)
	{
		e = g_edicts + i;
		if (e->inuse && e->solid != SOLID_NOT)
		{
			dist = VectorDistance(ent->s.origin, e->s.origin);
			if (dist < bestdist)
			{
				bestdist = dist;
				ent->client->chase_target = e;
			}
		}
	}

	if (ent->client->chase_target)
	{
		ent->client->chase_mode = EYECAM_CHASE;
		ent->client->chase_savedfov = ent->client->ps.fov;
		VectorClear(ent->velocity);
		ent->client->camera_switch = true;
		ent->client->showscores = NO_SCOREBOARD;
		ent->client->resp.scoreboard_time = 0;
	}
}

void ChaseStop(edict_t *ent)
{
	int i;
	for (i=0 ; i<3 ; i++)
		ent->client->ps.pmove.delta_angles[i] = ANGLE2SHORT(ent->client->ps.viewangles[i] - ent->client->resp.cmd_angles[i]);
	ent->client->ps.pmove.pm_flags = 0;
	ent->client->ps.pmove.pm_time = 0;
	ent->client->ps.gunframe = ent->client->ps.gunindex = 0;
	ent->client->ps.fov = ent->client->chase_savedfov;
	if (ent->client->chase_mode == EYECAM_CHASE)
	{
		ent->s.origin[2] += ent->client->ps.viewoffset[2];
		ent->client->camera_switch = true; // prevent lerp
	}
	ent->client->chase_target = NULL;
	ent->client->resp.scoreboard_time = 0;
}
