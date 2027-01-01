#include "hyr/hyr_navgrid.h"

#include <limits.h>
#include <string.h>

#define HYR_NAV_HEAP_NONE UINT16_MAX
#define HYR_NAV_ORTHOGONAL_COST 10u
#define HYR_NAV_DIAGONAL_COST 14u

static int grid_valid(const HyrNavGrid *grid) {
    return grid != NULL && grid->initialized == 1u &&
        grid->width != 0u && grid->width <= HYR_NAV_MAX_WIDTH &&
        grid->height != 0u && grid->height <= HYR_NAV_MAX_HEIGHT &&
        grid->revision != 0u;
}

static uint32_t cell_count(const HyrNavGrid *grid) {
    return (uint32_t)grid->width * (uint32_t)grid->height;
}

static int bit_get(const uint8_t *bits, uint32_t index) {
    return (bits[index >> 3u] & (uint8_t)(1u << (index & 7u))) != 0u;
}

static void bit_set(uint8_t *bits, uint32_t index, int value) {
    const uint8_t mask = (uint8_t)(1u << (index & 7u));
    if (value != 0) bits[index >> 3u] |= mask;
    else bits[index >> 3u] &= (uint8_t)~mask;
}

static int in_bounds(const HyrNavGrid *grid, uint16_t x, uint16_t y) {
    return x < grid->width && y < grid->height;
}

HyrNavStatus hyr_nav_grid_init(
    HyrNavGrid *grid, uint16_t width, uint16_t height,
    uint16_t default_traversal_cost) {
    if (grid == NULL || width == 0u || height == 0u ||
        width > HYR_NAV_MAX_WIDTH || height > HYR_NAV_MAX_HEIGHT ||
        default_traversal_cost == 0u) return HYR_NAV_INVALID;
    memset(grid, 0, sizeof(*grid));
    grid->width = width;
    grid->height = height;
    grid->revision = 1u;
    grid->initialized = 1u;
    const uint32_t count = (uint32_t)width * height;
    for (uint32_t i = 0u; i < count; ++i) {
        grid->traversal_cost[i] = default_traversal_cost;
        bit_set(grid->walkable, i, 1);
    }
    return HYR_NAV_OK;
}

HyrNavStatus hyr_nav_grid_set_cell(
    HyrNavGrid *grid, uint16_t x, uint16_t y,
    int walkable, uint16_t traversal_cost) {
    if (!grid_valid(grid) || !in_bounds(grid, x, y) ||
        (walkable != 0 && walkable != 1) ||
        (walkable != 0 && traversal_cost == 0u)) return HYR_NAV_INVALID;
    if (grid->revision == UINT32_MAX) return HYR_NAV_OVERFLOW;
    const uint32_t index = (uint32_t)y * grid->width + x;
    bit_set(grid->walkable, index, walkable);
    grid->traversal_cost[index] = walkable != 0 ? traversal_cost : 0u;
    ++grid->revision;
    return HYR_NAV_OK;
}

HyrNavStatus hyr_nav_grid_get_cell(
    const HyrNavGrid *grid, uint16_t x, uint16_t y,
    int *out_walkable, uint16_t *out_traversal_cost) {
    if (!grid_valid(grid) || !in_bounds(grid, x, y) ||
        out_walkable == NULL || out_traversal_cost == NULL) return HYR_NAV_INVALID;
    const uint32_t index = (uint32_t)y * grid->width + x;
    *out_walkable = bit_get(grid->walkable, index);
    *out_traversal_cost = grid->traversal_cost[index];
    return HYR_NAV_OK;
}

HyrNavStatus hyr_nav_cell_id(
    const HyrNavGrid *grid, uint16_t x, uint16_t y, uint32_t *out_cell_id) {
    if (!grid_valid(grid) || !in_bounds(grid, x, y) || out_cell_id == NULL) {
        return HYR_NAV_INVALID;
    }
    *out_cell_id = (uint32_t)y * grid->width + x;
    return HYR_NAV_OK;
}

static uint32_t heuristic(
    const HyrNavGrid *grid, uint32_t cell, uint32_t goal, int diagonal) {
    const uint32_t x1 = cell % grid->width;
    const uint32_t y1 = cell / grid->width;
    const uint32_t x2 = goal % grid->width;
    const uint32_t y2 = goal / grid->width;
    const uint32_t dx = x1 > x2 ? x1 - x2 : x2 - x1;
    const uint32_t dy = y1 > y2 ? y1 - y2 : y2 - y1;
    if (diagonal != 0) {
        const uint32_t minimum = dx < dy ? dx : dy;
        const uint32_t maximum = dx > dy ? dx : dy;
        return minimum * HYR_NAV_DIAGONAL_COST +
            (maximum - minimum) * HYR_NAV_ORTHOGONAL_COST;
    }
    return (dx + dy) * HYR_NAV_ORTHOGONAL_COST;
}

static int heap_before(
    const HyrNavWorkspace *workspace, uint32_t left, uint32_t right) {
    if (workspace->f_cost[left] != workspace->f_cost[right]) {
        return workspace->f_cost[left] < workspace->f_cost[right];
    }
    if (workspace->g_cost[left] != workspace->g_cost[right]) {
        return workspace->g_cost[left] > workspace->g_cost[right];
    }
    return left < right;
}

static void heap_swap(HyrNavWorkspace *workspace, uint32_t a, uint32_t b) {
    const uint32_t temporary = workspace->heap[a];
    workspace->heap[a] = workspace->heap[b];
    workspace->heap[b] = temporary;
    workspace->heap_position[workspace->heap[a]] = (uint16_t)a;
    workspace->heap_position[workspace->heap[b]] = (uint16_t)b;
}

static void heap_bubble_up(HyrNavWorkspace *workspace, uint32_t position) {
    while (position > 0u) {
        const uint32_t parent = (position - 1u) / 2u;
        if (!heap_before(workspace, workspace->heap[position],
            workspace->heap[parent])) break;
        heap_swap(workspace, position, parent);
        position = parent;
    }
}

static void heap_bubble_down(HyrNavWorkspace *workspace, uint32_t position) {
    for (;;) {
        const uint32_t left = position * 2u + 1u;
        const uint32_t right = left + 1u;
        uint32_t best = position;
        if (left < workspace->heap_count &&
            heap_before(workspace, workspace->heap[left], workspace->heap[best])) best = left;
        if (right < workspace->heap_count &&
            heap_before(workspace, workspace->heap[right], workspace->heap[best])) best = right;
        if (best == position) break;
        heap_swap(workspace, position, best);
        position = best;
    }
}

static HyrNavStatus heap_push_or_decrease(
    HyrNavWorkspace *workspace, uint32_t cell) {
    const uint16_t old_position = workspace->heap_position[cell];
    if (old_position == HYR_NAV_HEAP_NONE) {
        if (workspace->heap_count >= HYR_NAV_MAX_CELLS) return HYR_NAV_CAPACITY;
        const uint32_t position = workspace->heap_count++;
        workspace->heap[position] = cell;
        workspace->heap_position[cell] = (uint16_t)position;
        heap_bubble_up(workspace, position);
    } else {
        heap_bubble_up(workspace, old_position);
    }
    return HYR_NAV_OK;
}

static uint32_t heap_pop(HyrNavWorkspace *workspace) {
    const uint32_t result = workspace->heap[0];
    workspace->heap_position[result] = HYR_NAV_HEAP_NONE;
    --workspace->heap_count;
    if (workspace->heap_count != 0u) {
        workspace->heap[0] = workspace->heap[workspace->heap_count];
        workspace->heap_position[workspace->heap[0]] = 0u;
        heap_bubble_down(workspace, 0u);
    }
    return result;
}

static void workspace_reset(HyrNavWorkspace *workspace, uint32_t count) {
    workspace->heap_count = 0u;
    workspace->path_scratch_count = 0u;
    memset(workspace->closed, 0, sizeof(workspace->closed));
    for (uint32_t i = 0u; i < count; ++i) {
        workspace->g_cost[i] = UINT32_MAX;
        workspace->f_cost[i] = UINT32_MAX;
        workspace->parent[i] = UINT32_MAX;
        workspace->heap_position[i] = HYR_NAV_HEAP_NONE;
    }
}

static HyrNavStatus add_neighbour(
    const HyrNavGrid *grid, HyrNavWorkspace *workspace,
    uint32_t current, uint32_t goal, int32_t dx, int32_t dy,
    int diagonal, uint32_t step_cost) {
    const int32_t current_x = (int32_t)(current % grid->width);
    const int32_t current_y = (int32_t)(current / grid->width);
    const int32_t next_x = current_x + dx;
    const int32_t next_y = current_y + dy;
    if (next_x < 0 || next_y < 0 ||
        next_x >= (int32_t)grid->width || next_y >= (int32_t)grid->height) {
        return HYR_NAV_OK;
    }
    const uint32_t next = (uint32_t)next_y * grid->width + (uint32_t)next_x;
    if (!bit_get(grid->walkable, next) || bit_get(workspace->closed, next)) {
        return HYR_NAV_OK;
    }
    if (diagonal != 0) {
        const uint32_t horizontal = (uint32_t)current_y * grid->width + (uint32_t)next_x;
        const uint32_t vertical = (uint32_t)next_y * grid->width + (uint32_t)current_x;
        if (!bit_get(grid->walkable, horizontal) || !bit_get(grid->walkable, vertical)) {
            return HYR_NAV_OK;
        }
    }
    const uint64_t movement_cost =
        (uint64_t)step_cost * grid->traversal_cost[next];
    const uint64_t tentative = (uint64_t)workspace->g_cost[current] + movement_cost;
    if (tentative > UINT32_MAX) return HYR_NAV_OVERFLOW;
    if (tentative >= workspace->g_cost[next]) return HYR_NAV_OK;
    workspace->parent[next] = current;
    workspace->g_cost[next] = (uint32_t)tentative;
    const uint64_t estimate = tentative + heuristic(grid, next, goal, diagonal);
    if (estimate > UINT32_MAX) return HYR_NAV_OVERFLOW;
    workspace->f_cost[next] = (uint32_t)estimate;
    return heap_push_or_decrease(workspace, next);
}

static HyrNavStatus reconstruct_path(
    HyrNavWorkspace *workspace, uint32_t start, uint32_t goal,
    uint32_t total_cells) {
    uint32_t current = goal;
    uint32_t count = 0u;
    for (;;) {
        if (count >= total_cells) return HYR_NAV_INVALID;
        workspace->reverse_path[count++] = current;
        if (current == start) break;
        if (workspace->parent[current] == UINT32_MAX) return HYR_NAV_INVALID;
        current = workspace->parent[current];
    }
    workspace->path_scratch_count = count;
    return HYR_NAV_OK;
}

HyrNavStatus hyr_nav_find_path(
    const HyrNavGrid *grid, HyrNavWorkspace *workspace,
    uint32_t start_cell, uint32_t goal_cell, int allow_diagonal,
    uint32_t *out_cell_ids, size_t capacity, size_t *required_cells,
    uint32_t *out_total_cost, uint32_t *out_grid_revision) {
    static const int8_t offsets[8][2] = {
        {0, -1}, {-1, 0}, {1, 0}, {0, 1},
        {-1, -1}, {1, -1}, {-1, 1}, {1, 1}
    };
    if (!grid_valid(grid) || workspace == NULL || required_cells == NULL ||
        out_total_cost == NULL || out_grid_revision == NULL ||
        (out_cell_ids == NULL && capacity != 0u) ||
        (allow_diagonal != 0 && allow_diagonal != 1)) return HYR_NAV_INVALID;
    const uint32_t count = cell_count(grid);
    if (start_cell >= count || goal_cell >= count ||
        !bit_get(grid->walkable, start_cell) || !bit_get(grid->walkable, goal_cell)) {
        return HYR_NAV_INVALID;
    }
    workspace_reset(workspace, count);
    workspace->g_cost[start_cell] = 0u;
    workspace->f_cost[start_cell] = heuristic(grid, start_cell, goal_cell, allow_diagonal);
    HyrNavStatus status = heap_push_or_decrease(workspace, start_cell);
    if (status != HYR_NAV_OK) return status;

    int found = 0;
    while (workspace->heap_count != 0u) {
        const uint32_t current = heap_pop(workspace);
        if (current == goal_cell) {
            found = 1;
            break;
        }
        bit_set(workspace->closed, current, 1);
        const uint32_t neighbour_count = allow_diagonal != 0 ? 8u : 4u;
        for (uint32_t i = 0u; i < neighbour_count; ++i) {
            const int diagonal = i >= 4u;
            status = add_neighbour(grid, workspace, current, goal_cell,
                offsets[i][0], offsets[i][1], diagonal,
                diagonal != 0 ? HYR_NAV_DIAGONAL_COST : HYR_NAV_ORTHOGONAL_COST);
            if (status != HYR_NAV_OK) return status;
        }
    }
    if (found == 0) {
        *required_cells = 0u;
        *out_total_cost = 0u;
        *out_grid_revision = grid->revision;
        return HYR_NAV_NO_PATH;
    }
    status = reconstruct_path(workspace, start_cell, goal_cell, count);
    if (status != HYR_NAV_OK) return status;
    *required_cells = workspace->path_scratch_count;
    *out_total_cost = workspace->g_cost[goal_cell];
    *out_grid_revision = grid->revision;
    if (*required_cells > capacity ||
        (*required_cells != 0u && out_cell_ids == NULL)) return HYR_NAV_BUFFER_SMALL;
    for (uint32_t i = 0u; i < workspace->path_scratch_count; ++i) {
        out_cell_ids[i] = workspace->reverse_path[workspace->path_scratch_count - 1u - i];
    }
    return HYR_NAV_OK;
}
