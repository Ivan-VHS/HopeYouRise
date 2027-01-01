#ifndef HYR_NAVMESH_H
#define HYR_NAVMESH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HyrNavMesh HyrNavMesh;

typedef enum HyrNavStatus {
    HYR_NAV_OK = 0,
    HYR_NAV_INVALID,
    HYR_NAV_BUILD_FAILED,
    HYR_NAV_NOT_BUILT,
    HYR_NAV_PATH_NOT_FOUND,
    HYR_NAV_BUFFER_SMALL,
    HYR_NAV_OUT_OF_MEMORY
} HyrNavStatus;

typedef struct HyrNavMeshConfig {
    float cell_size;
    float cell_height;
    float agent_height;
    float agent_radius;
    float agent_max_climb;
    float agent_max_slope_degrees;
    float edge_max_length;
    float edge_max_error;
    float detail_sample_distance;
    float detail_sample_max_error;
    uint32_t region_min_size;
    uint32_t region_merge_size;
    uint32_t max_vertices_per_polygon;
    uint32_t max_query_nodes;
} HyrNavMeshConfig;

/* One build creates one single-tile Recast/Detour mesh from an indexed static
 * triangle soup. Build/query calls on one instance must be serialized. */
HyrNavMesh *hyr_navmesh_create(void);
void hyr_navmesh_destroy(HyrNavMesh *navmesh);

HyrNavStatus hyr_navmesh_build(
    HyrNavMesh *navmesh,
    const float *vertices_xyz, uint32_t vertex_count,
    const uint32_t *triangle_indices, uint32_t triangle_count,
    const HyrNavMeshConfig *config);

HyrNavStatus hyr_navmesh_find_path(
    HyrNavMesh *navmesh,
    const float start_xyz[3], const float end_xyz[3],
    const float nearest_poly_extents_xyz[3],
    float *out_points_xyz, uint32_t point_capacity,
    uint32_t *out_point_count);

HyrNavStatus hyr_navmesh_closest_point(
    HyrNavMesh *navmesh, const float position_xyz[3],
    const float search_extents_xyz[3], float out_point_xyz[3]);

#ifdef __cplusplus
}
#endif
#endif
