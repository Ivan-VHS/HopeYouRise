#include "hyr/hyr_navmesh.h"

#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    const float vertices[] = {
        -5.0f, 0.0f, -5.0f,
         5.0f, 0.0f, -5.0f,
         5.0f, 0.0f,  5.0f,
        -5.0f, 0.0f,  5.0f
    };
    const uint32_t triangles[] = {0u, 2u, 1u, 0u, 3u, 2u};

    HyrNavMeshConfig config{};
    config.cell_size = 0.2f;
    config.cell_height = 0.1f;
    config.agent_height = 1.8f;
    config.agent_radius = 0.2f;
    config.agent_max_climb = 0.3f;
    config.agent_max_slope_degrees = 45.0f;
    config.edge_max_length = 12.0f;
    config.edge_max_error = 1.3f;
    config.detail_sample_distance = 1.2f;
    config.detail_sample_max_error = 0.2f;
    config.region_min_size = 2u;
    config.region_merge_size = 20u;
    config.max_vertices_per_polygon = 6u;
    config.max_query_nodes = 2048u;

    HyrNavMesh *navmesh = hyr_navmesh_create();
    assert(navmesh != nullptr);
    assert(hyr_navmesh_build(navmesh, vertices, 4u, triangles, 2u, &config) == HYR_NAV_OK);

    const float start[] = {-3.0f, 0.0f, -3.0f};
    const float end[] = {3.0f, 0.0f, 3.0f};
    const float extents[] = {2.0f, 3.0f, 2.0f};
    float points[64u * 3u]{};
    uint32_t point_count = 0u;
    assert(hyr_navmesh_find_path(navmesh, start, end, extents,
        points, 64u, &point_count) == HYR_NAV_OK);
    assert(point_count >= 2u);
    assert(std::isfinite(points[0]) && std::isfinite(points[1]) && std::isfinite(points[2]));

    float closest[3]{};
    assert(hyr_navmesh_closest_point(navmesh, start, extents, closest) == HYR_NAV_OK);
    assert(std::fabs(closest[1]) < 0.2f);

    uint32_t required = 0u;
    const HyrNavStatus small_buffer = hyr_navmesh_find_path(
        navmesh, start, end, extents, points, 1u, &required);
    assert(small_buffer == HYR_NAV_BUFFER_SMALL);
    assert(required >= 2u);

    const float outside[] = {100.0f, 0.0f, 100.0f};
    assert(hyr_navmesh_closest_point(navmesh, outside, extents, closest) == HYR_NAV_PATH_NOT_FOUND);

    hyr_navmesh_destroy(navmesh);
    std::puts("HYR Recast/Detour navigation tests passed");
    return 0;
}
