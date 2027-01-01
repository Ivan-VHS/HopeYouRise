#include "hyr/hyr_navmesh.h"

#include <Recast.h>
#include <DetourNavMesh.h>
#include <DetourNavMeshBuilder.h>
#include <DetourNavMeshQuery.h>
#include <DetourStatus.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <new>

namespace {

constexpr uint32_t kMaxVertices = 1'000'000u;
constexpr uint32_t kMaxTriangles = 1'000'000u;
constexpr int kMaxPathPolygons = 8192;
constexpr int kMaxStraightPoints = 2048;
constexpr int kDefaultQueryNodes = 4096;

bool finite3(const float *v) {
    return v != nullptr && std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}
bool positive(float value) { return std::isfinite(value) && value > 0.0f; }

void destroy_detour(dtNavMesh *nav, dtNavMeshQuery *query) {
    if (query != nullptr) dtFreeNavMeshQuery(query);
    if (nav != nullptr) dtFreeNavMesh(nav);
}

} // namespace

struct HyrNavMesh {
    dtNavMesh *nav = nullptr;
    dtNavMeshQuery *query = nullptr;
    uint32_t polygon_count = 0;
};

extern "C" {

HyrNavMesh *hyr_navmesh_create(void) {
    return new (std::nothrow) HyrNavMesh();
}

void hyr_navmesh_destroy(HyrNavMesh *navmesh) {
    if (navmesh == nullptr) return;
    destroy_detour(navmesh->nav, navmesh->query);
    delete navmesh;
}

HyrNavStatus hyr_navmesh_build(
    HyrNavMesh *navmesh,
    const float *vertices_xyz, uint32_t vertex_count,
    const uint32_t *triangle_indices, uint32_t triangle_count,
    const HyrNavMeshConfig *config) {
    if (navmesh == nullptr || vertices_xyz == nullptr || triangle_indices == nullptr ||
        config == nullptr || vertex_count < 3u || vertex_count > kMaxVertices ||
        triangle_count == 0u || triangle_count > kMaxTriangles ||
        !positive(config->cell_size) || !positive(config->cell_height) ||
        !positive(config->agent_height) || !std::isfinite(config->agent_radius) ||
        config->agent_radius < 0.0f || !std::isfinite(config->agent_max_climb) ||
        config->agent_max_climb < 0.0f || !std::isfinite(config->agent_max_slope_degrees) ||
        config->agent_max_slope_degrees < 0.0f || config->agent_max_slope_degrees >= 90.0f ||
        !positive(config->edge_max_error) || !std::isfinite(config->edge_max_length) ||
        !std::isfinite(config->detail_sample_distance) ||
        !std::isfinite(config->detail_sample_max_error) ||
        config->max_query_nodes > 65535u || config->max_vertices_per_polygon < 3u ||
        config->max_vertices_per_polygon > DT_VERTS_PER_POLYGON ||
        (config->region_min_size != 0u && config->region_min_size > 46340u) ||
        (config->region_merge_size != 0u && config->region_merge_size > 46340u)) {
        return HYR_NAV_INVALID;
    }
    if (triangle_count > static_cast<uint32_t>(INT32_MAX / 3) ||
        vertex_count > static_cast<uint32_t>(INT32_MAX)) return HYR_NAV_INVALID;

    for (uint32_t i = 0u; i < vertex_count; ++i) {
        if (!finite3(vertices_xyz + static_cast<size_t>(i) * 3u)) return HYR_NAV_INVALID;
    }

    int *triangles = new (std::nothrow) int[static_cast<size_t>(triangle_count) * 3u];
    unsigned char *triangle_areas = new (std::nothrow) unsigned char[triangle_count];
    if (triangles == nullptr || triangle_areas == nullptr) {
        delete[] triangles;
        delete[] triangle_areas;
        return HYR_NAV_OUT_OF_MEMORY;
    }
    for (uint32_t i = 0u; i < triangle_count * 3u; ++i) {
        if (triangle_indices[i] >= vertex_count) {
            delete[] triangles;
            delete[] triangle_areas;
            return HYR_NAV_INVALID;
        }
        triangles[i] = static_cast<int>(triangle_indices[i]);
    }

    rcContext context;
    rcConfig cfg{};
    cfg.cs = config->cell_size;
    cfg.ch = config->cell_height;
    cfg.walkableSlopeAngle = config->agent_max_slope_degrees;
    const float height_voxels = std::ceil(config->agent_height / config->cell_height);
    const float climb_voxels = std::floor(config->agent_max_climb / config->cell_height);
    const float radius_voxels = std::ceil(config->agent_radius / config->cell_size);
    if (!std::isfinite(height_voxels) || !std::isfinite(climb_voxels) ||
        !std::isfinite(radius_voxels) || height_voxels > 32767.0f ||
        climb_voxels > 32767.0f || radius_voxels > 255.0f) {
        delete[] triangles;
        delete[] triangle_areas;
        return HYR_NAV_INVALID;
    }
    cfg.walkableHeight = std::max(3, static_cast<int>(height_voxels));
    cfg.walkableClimb = static_cast<int>(climb_voxels);
    cfg.walkableRadius = static_cast<int>(radius_voxels);
    cfg.maxEdgeLen = config->edge_max_length > 0.0f
        ? std::max(1, static_cast<int>(config->edge_max_length / config->cell_size)) : 12;
    cfg.maxSimplificationError = config->edge_max_error;
    cfg.minRegionArea = static_cast<int>(config->region_min_size * config->region_min_size);
    cfg.mergeRegionArea = static_cast<int>(config->region_merge_size * config->region_merge_size);
    cfg.maxVertsPerPoly = static_cast<int>(config->max_vertices_per_polygon);
    cfg.detailSampleDist = config->detail_sample_distance > 0.0f
        ? config->detail_sample_distance : 6.0f * config->cell_size;
    cfg.detailSampleMaxError = config->detail_sample_max_error > 0.0f
        ? config->detail_sample_max_error : 1.0f * config->cell_height;
    cfg.borderSize = 0;
    cfg.tileSize = 0;

    rcCalcBounds(vertices_xyz, static_cast<int>(vertex_count), cfg.bmin, cfg.bmax);
    /* Flat floors have zero vertical extent. Expand the build bounds so the
       voxel field has room for the agent-height clearance above the surface. */
    cfg.bmin[1] -= config->agent_height + config->agent_max_climb + 1.0f;
    cfg.bmax[1] += config->agent_height + config->agent_max_climb + 1.0f;
    rcCalcGridSize(cfg.bmin, cfg.bmax, cfg.cs, &cfg.width, &cfg.height);
    if (cfg.width <= 0 || cfg.height <= 0 || cfg.width > 32768 || cfg.height > 32768 ||
        static_cast<int64_t>(cfg.width) * static_cast<int64_t>(cfg.height) > INT64_C(67108864)) {
        delete[] triangles;
        delete[] triangle_areas;
        return HYR_NAV_BUILD_FAILED;
    }

    rcHeightfield *heightfield = rcAllocHeightfield();
    rcCompactHeightfield *compact = rcAllocCompactHeightfield();
    rcContourSet *contours = rcAllocContourSet();
    rcPolyMesh *poly_mesh = rcAllocPolyMesh();
    rcPolyMeshDetail *detail_mesh = rcAllocPolyMeshDetail();
    if (heightfield == nullptr || compact == nullptr || contours == nullptr ||
        poly_mesh == nullptr || detail_mesh == nullptr) {
        rcFreeHeightField(heightfield);
        rcFreeCompactHeightfield(compact);
        rcFreeContourSet(contours);
        rcFreePolyMesh(poly_mesh);
        rcFreePolyMeshDetail(detail_mesh);
        delete[] triangles;
        delete[] triangle_areas;
        return HYR_NAV_OUT_OF_MEMORY;
    }

    bool built = rcCreateHeightfield(&context, *heightfield, cfg.width, cfg.height,
        cfg.bmin, cfg.bmax, cfg.cs, cfg.ch);
    if (built) {
        rcMarkWalkableTriangles(&context, cfg.walkableSlopeAngle, vertices_xyz,
            static_cast<int>(vertex_count), triangles, static_cast<int>(triangle_count), triangle_areas);
        built = rcRasterizeTriangles(&context, vertices_xyz, static_cast<int>(vertex_count),
            triangles, triangle_areas, static_cast<int>(triangle_count), *heightfield, cfg.walkableClimb);
    }
    if (built) {
        rcFilterLowHangingWalkableObstacles(&context, cfg.walkableClimb, *heightfield);
        rcFilterLedgeSpans(&context, cfg.walkableHeight, cfg.walkableClimb, *heightfield);
        rcFilterWalkableLowHeightSpans(&context, cfg.walkableHeight, *heightfield);
        built = rcBuildCompactHeightfield(&context, cfg.walkableHeight, cfg.walkableClimb,
            *heightfield, *compact);
    }
    if (built && cfg.walkableRadius > 0) built = rcErodeWalkableArea(&context, cfg.walkableRadius, *compact);
    if (built) built = rcBuildDistanceField(&context, *compact);
    if (built) built = rcBuildRegions(&context, *compact, cfg.borderSize,
        cfg.minRegionArea, cfg.mergeRegionArea);
    if (built) built = rcBuildContours(&context, *compact, cfg.maxSimplificationError,
        cfg.maxEdgeLen, *contours, RC_CONTOUR_TESS_WALL_EDGES);
    if (built) built = rcBuildPolyMesh(&context, *contours, cfg.maxVertsPerPoly, *poly_mesh);
    if (built) built = rcBuildPolyMeshDetail(&context, *poly_mesh, *compact,
        cfg.detailSampleDist, cfg.detailSampleMaxError, *detail_mesh);

    delete[] triangles;
    delete[] triangle_areas;

    if (!built || poly_mesh->npolys <= 0 || poly_mesh->nverts <= 0) {
        rcFreeHeightField(heightfield);
        rcFreeCompactHeightfield(compact);
        rcFreeContourSet(contours);
        rcFreePolyMesh(poly_mesh);
        rcFreePolyMeshDetail(detail_mesh);
        return HYR_NAV_BUILD_FAILED;
    }
    for (int i = 0; i < poly_mesh->npolys; ++i) poly_mesh->flags[i] = 1u;

    dtNavMeshCreateParams params{};
    params.verts = poly_mesh->verts;
    params.vertCount = poly_mesh->nverts;
    params.polys = poly_mesh->polys;
    params.polyFlags = poly_mesh->flags;
    params.polyAreas = poly_mesh->areas;
    params.polyCount = poly_mesh->npolys;
    params.nvp = poly_mesh->nvp;
    params.detailMeshes = detail_mesh->meshes;
    params.detailVerts = detail_mesh->verts;
    params.detailVertsCount = detail_mesh->nverts;
    params.detailTris = detail_mesh->tris;
    params.detailTriCount = detail_mesh->ntris;
    params.walkableHeight = config->agent_height;
    params.walkableRadius = config->agent_radius;
    params.walkableClimb = config->agent_max_climb;
    params.bmin[0] = poly_mesh->bmin[0];
    params.bmin[1] = poly_mesh->bmin[1];
    params.bmin[2] = poly_mesh->bmin[2];
    params.bmax[0] = poly_mesh->bmax[0];
    params.bmax[1] = poly_mesh->bmax[1];
    params.bmax[2] = poly_mesh->bmax[2];
    params.cs = cfg.cs;
    params.ch = cfg.ch;
    params.buildBvTree = true;

    const uint32_t built_polygon_count = static_cast<uint32_t>(poly_mesh->npolys);
    unsigned char *nav_data = nullptr;
    int nav_data_size = 0;
    const bool data_created = dtCreateNavMeshData(&params, &nav_data, &nav_data_size);
    rcFreeHeightField(heightfield);
    rcFreeCompactHeightfield(compact);
    rcFreeContourSet(contours);
    rcFreePolyMesh(poly_mesh);
    rcFreePolyMeshDetail(detail_mesh);
    if (!data_created || nav_data == nullptr || nav_data_size <= 0) {
        if (nav_data != nullptr) dtFree(nav_data);
        return HYR_NAV_BUILD_FAILED;
    }

    dtNavMesh *new_nav = dtAllocNavMesh();
    dtNavMeshQuery *new_query = dtAllocNavMeshQuery();
    if (new_nav == nullptr || new_query == nullptr) {
        if (new_query != nullptr) dtFreeNavMeshQuery(new_query);
        if (new_nav != nullptr) dtFreeNavMesh(new_nav);
        dtFree(nav_data);
        return HYR_NAV_OUT_OF_MEMORY;
    }
    const dtStatus nav_status = new_nav->init(nav_data, nav_data_size, DT_TILE_FREE_DATA);
    if (dtStatusFailed(nav_status)) {
        dtFree(nav_data);
        dtFreeNavMeshQuery(new_query);
        dtFreeNavMesh(new_nav);
        return HYR_NAV_BUILD_FAILED;
    }
    const uint32_t max_nodes = config->max_query_nodes == 0u
        ? static_cast<uint32_t>(kDefaultQueryNodes) : config->max_query_nodes;
    if (max_nodes > 65535u || max_nodes == 0u ||
        dtStatusFailed(new_query->init(new_nav, static_cast<int>(max_nodes)))) {
        dtFreeNavMeshQuery(new_query);
        dtFreeNavMesh(new_nav);
        return HYR_NAV_BUILD_FAILED;
    }

    destroy_detour(navmesh->nav, navmesh->query);
    navmesh->nav = new_nav;
    navmesh->query = new_query;
    navmesh->polygon_count = built_polygon_count;
    return HYR_NAV_OK;
}

HyrNavStatus hyr_navmesh_find_path(
    HyrNavMesh *navmesh,
    const float start[3], const float end[3], const float extents[3],
    float *out_points, uint32_t capacity, uint32_t *out_count) {
    if (navmesh == nullptr || !finite3(start) || !finite3(end) || !finite3(extents) ||
        out_count == nullptr || (capacity != 0u && out_points == nullptr) ||
        extents[0] <= 0.0f || extents[1] <= 0.0f || extents[2] <= 0.0f) return HYR_NAV_INVALID;
    if (navmesh->nav == nullptr || navmesh->query == nullptr) return HYR_NAV_NOT_BUILT;

    dtQueryFilter filter;
    filter.setIncludeFlags(1u);
    filter.setExcludeFlags(0u);
    dtPolyRef start_ref = 0;
    dtPolyRef end_ref = 0;
    float nearest_start[3]{};
    float nearest_end[3]{};
    if (dtStatusFailed(navmesh->query->findNearestPoly(start, extents, &filter, &start_ref, nearest_start)) ||
        dtStatusFailed(navmesh->query->findNearestPoly(end, extents, &filter, &end_ref, nearest_end)) ||
        start_ref == 0 || end_ref == 0) return HYR_NAV_PATH_NOT_FOUND;

    dtPolyRef corridor[kMaxPathPolygons];
    int corridor_count = 0;
    const dtStatus path_status = navmesh->query->findPath(start_ref, end_ref,
        nearest_start, nearest_end, &filter, corridor, &corridor_count, kMaxPathPolygons);
    if (dtStatusFailed(path_status) || corridor_count <= 0 ||
        dtStatusDetail(path_status, DT_PARTIAL_RESULT)) return HYR_NAV_PATH_NOT_FOUND;

    float straight_path[static_cast<size_t>(kMaxStraightPoints) * 3u];
    int straight_count = 0;
    const dtStatus straight_status = navmesh->query->findStraightPath(
        nearest_start, nearest_end, corridor, corridor_count,
        straight_path, nullptr, nullptr, &straight_count, kMaxStraightPoints, 0);
    if (dtStatusFailed(straight_status) || straight_count <= 0) return HYR_NAV_PATH_NOT_FOUND;
    *out_count = static_cast<uint32_t>(straight_count);
    if (capacity < static_cast<uint32_t>(straight_count)) return HYR_NAV_BUFFER_SMALL;
    std::memcpy(out_points, straight_path, static_cast<size_t>(straight_count) * 3u * sizeof(float));
    return HYR_NAV_OK;
}

HyrNavStatus hyr_navmesh_closest_point(
    HyrNavMesh *navmesh, const float position[3],
    const float extents[3], float out_point[3]) {
    if (navmesh == nullptr || !finite3(position) || !finite3(extents) ||
        out_point == nullptr || extents[0] <= 0.0f ||
        extents[1] <= 0.0f || extents[2] <= 0.0f) return HYR_NAV_INVALID;
    if (navmesh->nav == nullptr || navmesh->query == nullptr) return HYR_NAV_NOT_BUILT;
    dtQueryFilter filter;
    filter.setIncludeFlags(1u);
    filter.setExcludeFlags(0u);
    dtPolyRef ref = 0;
    return dtStatusSucceed(navmesh->query->findNearestPoly(position, extents, &filter, &ref, out_point)) && ref != 0
        ? HYR_NAV_OK : HYR_NAV_PATH_NOT_FOUND;
}

} // extern "C"
