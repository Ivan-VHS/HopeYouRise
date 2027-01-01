#ifndef HYR_NAVGRID_H
#define HYR_NAVGRID_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_NAV_MAX_WIDTH 64u
#define HYR_NAV_MAX_HEIGHT 64u
#define HYR_NAV_MAX_CELLS (HYR_NAV_MAX_WIDTH * HYR_NAV_MAX_HEIGHT)

typedef enum HyrNavStatus {
    HYR_NAV_OK = 0,
    HYR_NAV_INVALID,
    HYR_NAV_CAPACITY,
    HYR_NAV_NO_PATH,
    HYR_NAV_BUFFER_SMALL,
    HYR_NAV_OVERFLOW
} HyrNavStatus;

typedef struct HyrNavGrid {
    uint16_t width;
    uint16_t height;
    uint16_t traversal_cost[HYR_NAV_MAX_CELLS];
    uint8_t walkable[(HYR_NAV_MAX_CELLS + 7u) / 8u];
    uint32_t revision;
    uint8_t initialized;
    uint8_t reserved[3];
} HyrNavGrid;

/* The workspace is caller-owned. A* performs no heap allocation. */
typedef struct HyrNavWorkspace {
    uint32_t g_cost[HYR_NAV_MAX_CELLS];
    uint32_t f_cost[HYR_NAV_MAX_CELLS];
    uint32_t parent[HYR_NAV_MAX_CELLS];
    uint32_t heap[HYR_NAV_MAX_CELLS];
    uint32_t reverse_path[HYR_NAV_MAX_CELLS];
    uint16_t heap_position[HYR_NAV_MAX_CELLS];
    uint8_t closed[(HYR_NAV_MAX_CELLS + 7u) / 8u];
    uint32_t heap_count;
    uint32_t path_scratch_count;
} HyrNavWorkspace;

HyrNavStatus hyr_nav_grid_init(
    HyrNavGrid *grid, uint16_t width, uint16_t height,
    uint16_t default_traversal_cost);
HyrNavStatus hyr_nav_grid_set_cell(
    HyrNavGrid *grid, uint16_t x, uint16_t y,
    int walkable, uint16_t traversal_cost);
HyrNavStatus hyr_nav_grid_get_cell(
    const HyrNavGrid *grid, uint16_t x, uint16_t y,
    int *out_walkable, uint16_t *out_traversal_cost);
HyrNavStatus hyr_nav_cell_id(
    const HyrNavGrid *grid, uint16_t x, uint16_t y, uint32_t *out_cell_id);
HyrNavStatus hyr_nav_find_path(
    const HyrNavGrid *grid, HyrNavWorkspace *workspace,
    uint32_t start_cell, uint32_t goal_cell, int allow_diagonal,
    uint32_t *out_cell_ids, size_t capacity, size_t *required_cells,
    uint32_t *out_total_cost, uint32_t *out_grid_revision);

#ifdef __cplusplus
}
#endif
#endif
