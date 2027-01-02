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

void NAV_CreateCellNode(node_t *node, cell_node_t **list)
{
    cell_node_t *cell;

    cell = gi.TagMalloc(sizeof(cell_node_t), TAG_GAME);

    cell->node = node;
    cell->next = *list;

    *list = cell;
}

int NAV_GetCellIndexForAxis(float pos)
{
    float tmp;
    float half = (float)CELL_AXIS_SUBDIVISION * 0.5f;
    float scale = half / MAX_MAP_AXIS;

    if (pos < -MAX_MAP_AXIS)
        pos = 1 - MAX_MAP_AXIS;
    else if (pos > MAX_MAP_AXIS)
        pos = MAX_MAP_AXIS - 1;

    tmp = pos * scale + half;

    /* Rounding puts anything above ~4844 in cell CELL_AXIS_SUBDIVISION, one past the grid. */
    if (tmp + 0.5f >= CELL_AXIS_SUBDIVISION)
        return CELL_AXIS_SUBDIVISION - 1;

    return (int)floor(tmp + 0.5f);
}

void NAV_AddNodeToCells(active_node_data_t *active_node_data, node_t *node)
{
    int cell_x, cell_y;
    float node_x, node_y;
	int row;
	int column;
	float half = (float)CELL_AXIS_SUBDIVISION * 0.5f;
	float scale = half / MAX_MAP_AXIS;

    cell_x = NAV_GetCellIndexForAxis(node->origin[0]);
    cell_y = NAV_GetCellIndexForAxis(node->origin[1]);

    NAV_CreateCellNode(node, &active_node_data->cells[cell_x][cell_y]);

	node_x = node->origin[0] * scale + half;
	node_y = node->origin[1] * scale + half;

	if (cell_x >= node_x)
    {
        if (cell_x > 0)
            row = -1;
        else
            row = 0;
    }
    else
    {
        if (cell_x < CELL_AXIS_SUBDIVISION - 1)
            row = 1;
        else
            row = 0;
    }

    /*
    ** Determine Y direction
    */
    if (cell_y >= node_y)
    {
        if (cell_y > 0)
            column = -1;
        else
            column = 0;
    }
    else
    {
        if (cell_y < CELL_AXIS_SUBDIVISION - 1)
            column = 1;
        else
            column = 0;
    }

    /*
    ** Insert into neighbouring cells (max 4 total)
    */
    if (row)
        NAV_CreateCellNode(node, &active_node_data->cells[cell_x + row][cell_y]);

    if (column)
        NAV_CreateCellNode(node, &active_node_data->cells[cell_x][cell_y + column]);

    if (row && column)
        NAV_CreateCellNode(node, &active_node_data->cells[cell_x + row][cell_y + column]);
}


