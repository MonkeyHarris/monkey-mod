/*
MIT License

Copyright (c) 2026 FREDZ

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include "g_local.h"

#ifdef _WIN32
#include <direct.h>

#if defined(_MSC_VER) && _MSC_VER < 1800
#include <float.h>
#define isfinite(x) _finite(x)
#endif
#endif

static int version;
int recursion_count;

void NAV_WriteActiveNodes(active_node_data_t *active_node_data, char *unitname)
{
	cvar_t	*game_dir, *base_dir;
    FILE *f;
    char path[MAX_QPATH];
    char filename[MAX_QPATH];
    int i;
    int version = ROUTE_VERSION;

    game_dir    = gi.cvar("game", "", 0);
    base_dir = gi.cvar("basedir", "", 0);

    /* Build path */
    Com_sprintf(path, sizeof(path), "%s%s%s%s%s",
                base_dir->string, DIR_SLASH,
                strlen(game_dir->string) == 0 ? "main" : game_dir->string,
                DIR_SLASH, ROUTE_SUBDIR);

#ifdef _WIN32
    _mkdir(path);   // Only exists in Windows version
#endif

    /* Build filename */
    Com_sprintf(filename, sizeof(filename), "%s%s%s.%s",
                path, DIR_SLASH, unitname, ROUTE_EXT);

    f = fopen(filename, "wb");
    if (!f)
        gi.error("Couldn't open %s for writing.", filename);

    fwrite(&version, sizeof(version), 1, f);
    fwrite(&active_node_data->node_count, sizeof(active_node_data->node_count), 1, f);

    for (i = 0; i < active_node_data->node_count; i++)
        NAV_WriteNode(f, active_node_data, active_node_data->nodes[i]);

    fclose(f);

    active_node_data->modified = false;

    if (nav_debug->value != 0.0f)
        gi.dprintf("Saved nodes.\n\n");
}

void NAV_WriteNode(FILE *f, active_node_data_t *active_node_data, node_t *node)
{
    int i, j;
    short path;
    byte packed;
    byte route_index;
    qboolean low_nibble;

    packed = 0;
    low_nibble = false;

    fwrite(&node->timestamp, sizeof(node->timestamp), 1, f);
    fwrite(node->origin, sizeof(node->origin), 1, f);
    fwrite(node->jump_vel, sizeof(node->jump_vel), 1, f);
    fwrite(&node->node_type, sizeof(node->node_type), 1, f);
    fwrite(&node->goal_index, sizeof(node->goal_index), 1, f);
    fwrite(&node->waterlevel, sizeof(node->waterlevel), 1, f);
    fwrite(&node->yaw, sizeof(node->yaw), 1, f);
    fwrite(&node->cast_group, sizeof(node->cast_group), 1, f);
    fwrite(node->visible_nodes, sizeof(node->visible_nodes), 1, f);
    fwrite(&node->num_visible, sizeof(node->num_visible), 1, f);

    for (i = 0; i < active_node_data->node_count; i++)
    {
        route_index = 0;

        if (node->index != i)
        {
            path = node->routes[i].path;

            if (path >= 0)
            {
                for (j = 0; j < node->num_visible; j++)
                {
                    if (node->visible_nodes[j] == path)
                    {
                        route_index = j + 1;
                        break;
                    }
                }

                if (!route_index)
                {
                    gi.dprintf("NAV_WriteNode: unreachable path index in route (%i - %i)\n", node->index, i);
                }
            }
        }

        if (low_nibble)
        {
            packed += route_index;
            fwrite(&packed, sizeof(packed), 1, f);
            packed = 0;
        }
        else
        {
            packed += (route_index << 4);
        }

        low_nibble = !low_nibble;
    }

    if (low_nibble)
        fwrite(&packed, sizeof(packed), 1, f);
}

/* Every index a node carries must name a node in this file, or path-finding indexes out of bounds. */
static qboolean NAV_NodesValid(active_node_data_t *active_node_data)
{
    int i, j;
    node_t *node;

    for (i = 0; i < active_node_data->node_count; i++)
    {
        node = active_node_data->nodes[i];

        if (!isfinite(node->origin[0]) || !isfinite(node->origin[1]) || !isfinite(node->origin[2]))
            return false;

        if (node->num_visible < 0 || node->num_visible > MAX_VIS_NODES)
            return false;

        if (node->goal_index < -1 || node->goal_index >= active_node_data->node_count)
            return false;

        for (j = 0; j < MAX_VIS_NODES; j++)
        {
            if (node->visible_nodes[j] < -1 || node->visible_nodes[j] >= active_node_data->node_count)
                return false;
        }
    }

    return true;
}

void NAV_ReadActiveNodes(active_node_data_t *active_node_data, char *unitname)
{
    const char *basevars[] = { "basedir", "cddir", NULL };
    cvar_t *base_dir;
    cvar_t *game_dir;
    FILE *f;
    char gamedir[MAX_QPATH];
    char path[MAX_QPATH];
    char filename[MAX_QPATH];
    int i, base_index;
    qboolean tried_main;

    NAV_InitActiveNodes(active_node_data);

    game_dir = gi.cvar("game", "", 0);

    Com_sprintf(gamedir, sizeof(gamedir), "%s",
                strlen(game_dir->string) > 0 ? game_dir->string : "main");

    tried_main = false;

    while (1)
    {
        f = NULL;

        /* search basedir and cddir */
        for (base_index = 0; basevars[base_index]; base_index++)
        {
            base_dir = gi.cvar((char *)basevars[base_index], ".", 0);

            Com_sprintf(path, sizeof(path), "%s%s%s%s%s",
                        base_dir->string, DIR_SLASH, gamedir, DIR_SLASH, ROUTE_SUBDIR);

            Com_sprintf(filename, sizeof(filename), "%s%s%s.%s",
                        path, DIR_SLASH, unitname, ROUTE_EXT);

            f = fopen(filename, "rb");
            if (f)
                break;
        }

        /* fallback to main */
        if (!f)
        {
            if (!tried_main && strcmp(gamedir, "main") != 0)
            {
                strcpy(gamedir, "main");
                tried_main = true;
                continue;
            }

            return;
        }

        /* read header */
        fread(&version, sizeof(version), 1, f);

        /* supported versions (v3+) */
        if (version >= ROUTE_VERSION - 1)
        {
            fread(&active_node_data->node_count, sizeof(active_node_data->node_count), 1, f);

            if (active_node_data->node_count < 0 || active_node_data->node_count > MAX_NODES)
            {
                gi.dprintf("NAV: %s has %i nodes, more than %i - ignored\n", filename, active_node_data->node_count, MAX_NODES);
                fclose(f);
                NAV_InitActiveNodes(active_node_data);
                return;
            }

            for (i = 0; i < active_node_data->node_count; i++)
            {
                active_node_data->nodes[i] = gi.TagMalloc(sizeof(node_t), TAG_GAME);

                memset(active_node_data->nodes[i], 0, sizeof(node_t));
                active_node_data->nodes[i]->index = i;

                NAV_ReadNode(f, active_node_data, active_node_data->nodes[i]);
            }

            if (feof(f) || !NAV_NodesValid(active_node_data))
            {
                gi.dprintf("NAV: %s is truncated or corrupt - ignored\n", filename);
                fclose(f);
                for (i = 0; i < active_node_data->node_count; i++)
                    gi.TagFree(active_node_data->nodes[i]);
                NAV_InitActiveNodes(active_node_data);
                return;
            }

            for (i = 0; i < active_node_data->node_count; i++)
                NAV_AddNodeToCells(active_node_data, active_node_data->nodes[i]);
        }

        fclose(f);

        /* rebuild runtime-only data */
        NAV_CalculateDistances(active_node_data);
        active_node_data->modified = false;

        if (nav_debug->value)
        {
//            gi.dprintf("%i nodes loaded, %ik used\n", active_node_data->node_count, ((sizeof(node_t) + 32) * active_node_data->node_count) / 1024);
			gi.dprintf("%i nodes loaded, %ik used\n", active_node_data->node_count, (active_node_data->node_count * 2928 + 4) >> 10);
        }

        break;
    }
}

void NAV_FindGoalEnt(node_t *node)
{
    edict_t *ent, *best;
    float bestdist, d;
    vec3_t v;

    if (node->node_type & NODE_BUTTON)
    {
        best = NULL;
        bestdist = 99999.0f;

        for (ent = NULL; (ent = G_Find(ent, FOFS(classname), "func_button")); )
        {
            if (ent->deadflag)
                continue;

            d = VectorDistance(node->origin, ent->mins);
            if (d < bestdist)
            {
                bestdist = d;
                best = ent;
            }

            d = VectorDistance(node->origin, ent->maxs);
            if (d < bestdist)
            {
                bestdist = d;
                best = ent;
            }
        }

        if (best && bestdist < 256.0f)
        {
            node->goal_ent = best;
            best->deadflag = 1;
            best->nav_data.flags |= ND_STATIC;
            best->nav_data.cache_node = node->index;
        }
        else if (developer->value)
        {
            gi.dprintf("NAV: Unable to locate a button to match button node\n");
        }
    }
    else if (node->node_type & NODE_PLAT)
    {
        best = NULL;
        bestdist = 99999.0f;

        for (ent = NULL; (ent = G_Find(ent, FOFS(classname), "path_corner")); )
        {
            if (ent->deadflag)
                continue;

            if (ent->s.origin[2] > node->origin[2])
                continue;

            VectorSubtract(ent->s.origin, node->origin, v);

            d = VectorLength(v);
            if (d < bestdist)
            {
                bestdist = d;
                best = ent;
            }
        }

        if (best && bestdist < 512.0f)
        {
            best->deadflag = 1;
            best->nav_data.cache_node = node->index;
        }
        else
        {
            gi.dprintf("NAV: Unable to locate a path_corner to mark\n");
        }

        for (ent = NULL; (ent = G_Find(ent, FOFS(classname), "func_train")); )
        {
            if (ent->deadflag)
                continue;
            
			VectorSubtract(ent->absmax, node->origin, v);
			v[2] = 0.0f;

            d = VectorLength(v);
            if (d < bestdist)
            {
                bestdist = d;
                best = ent;
            }
        }

        for (ent = NULL; (ent = G_Find(ent, FOFS(classname), "func_lift")); )
        {
            if (ent->deadflag)
                continue;

			VectorSubtract(ent->absmax, node->origin, v);
			v[2] = 0.0f;

            d = VectorLength(v);
            if (d < bestdist)
            {
                bestdist = d;
                best = ent;
            }
        }

        if (best && bestdist < 512.0f)
        {
            node->goal_ent = best;
            best->nav_data.cache_node = node->index;
        }
        else if (developer->value)
        {
            gi.dprintf("NAV: Unable to locate a plat to attach to node\n");
        }
    }
}

void NAV_ReadNode(FILE *f, active_node_data_t *active_node_data, node_t *node)
{
    int i;
    byte packed;
    byte hi, lo;

    fread(&node->timestamp, sizeof(node->timestamp), 1, f);
    fread(node->origin, sizeof(node->origin), 1, f);
    fread(node->jump_vel, sizeof(node->jump_vel), 1, f);
    fread(&node->node_type, sizeof(node->node_type), 1, f);
    fread(&node->goal_index, sizeof(node->goal_index), 1, f);
    fread(&node->waterlevel, sizeof(node->waterlevel), 1, f);
    fread(&node->yaw, sizeof(node->yaw), 1, f);

    if (version >= ROUTE_VERSION)
        fread(&node->cast_group, sizeof(node->cast_group), 1, f);

    if (version < 2)//ROUTE_VERSION
        fread(node->visible_nodes, sizeof(short), 16, f);
    else
        fread(node->visible_nodes, sizeof(node->visible_nodes), 1, f);

    fread(&node->num_visible, sizeof(node->num_visible), 1, f);

    if (version < 2)//ROUTE_VERSION
    {
        byte vis;

        for (i = 0; i < active_node_data->node_count; ++i)
        {
            fread(&vis, sizeof(vis), 1, f);
            node->routes[i].path = node->visible_nodes[vis];
            node->routes[i].dist = 0;
        }
    }
    else
    {
        i = 0;

        while (i < active_node_data->node_count)
        {
            fread(&packed, sizeof(packed), 1, f);

            hi = packed >> 4;
            lo = packed & 0x0F;

            if (hi)
                node->routes[i].path = node->visible_nodes[hi - 1];
            else
                node->routes[i].path = -1;

            node->routes[i].dist = 0;
            ++i;

            if (i >= active_node_data->node_count)
                break;

            if (lo)
                node->routes[i].path = node->visible_nodes[lo - 1];
            else
                node->routes[i].path = -1;

            node->routes[i].dist = 0;
            ++i;
        }
    }

    NAV_FindGoalEnt(node);
}

void NAV_CalculateDistances(active_node_data_t *active_node_data)
{
    node_t *node;
    int i, j;

    if (!active_node_data->node_count)
        return;

    /* PASS 1: direct visible links */
    for (i = 0; i < active_node_data->node_count; ++i)
    {
        node = active_node_data->nodes[i];

        if (!node->num_visible)
            continue;

        for (j = 0; j < node->num_visible; ++j)
        {
            int target = node->visible_nodes[j];

            node->routes[target].path = target;
            node->routes[target].dist = (int)VectorDistance(node->origin, active_node_data->nodes[target]->origin);

            if (node->routes[target].dist == 0)
                node->routes[target].dist = 1;
        }
    }

    /* PASS 2: indirect routes */
    for (i = 0; i < active_node_data->node_count; ++i)
    {
        node = active_node_data->nodes[i];

        if (!node->num_visible)
            continue;

        for (j = 0; j < active_node_data->node_count; ++j)
        {
            if (i == j)
                continue;

            if (node->routes[j].dist != 0)
                continue;

            if (node->routes[j].path < 0)
                continue;

            recursion_count = 0;

            if (NAV_CalculateRouteDistance(active_node_data, node, active_node_data->nodes[j]) < 0)
            {
                node->routes[j].path = -1;
                node->routes[j].dist = 0;
            }
        }
    }
}

int NAV_CalculateRouteDistance(active_node_data_t *active_node_data, node_t *src, node_t *dest)
{
    int dist;
    int idx = dest->index;

    if (src->routes[idx].dist)
        return src->routes[idx].dist;

    if (src->routes[idx].path < 0)
    {
        if (nav_debug->value)
            gi.dprintf("NAV_CalculateRouteDistance: Route has broken chain.\n");

        return -1;
    }

    if (recursion_count++ > active_node_data->node_count + 1)
    {
        if (nav_debug->value)
            gi.dprintf("NAV_CalculateRouteDistance: Recursive link, breaking.\n");

        src->routes[idx].path = -1;
        return -1;
    }

    dist = NAV_CalculateRouteDistance(active_node_data, active_node_data->nodes[src->routes[idx].path], dest);

    if (dist < 0)
    {
        src->routes[idx].path = -1;
        return -1;
    }

    if (dist >= 60000)
        dist = 60000;

    src->routes[idx].dist = src->routes[src->routes[idx].path].dist + (unsigned short)dist;

    return src->routes[idx].dist;
}