#ifndef HYR_RENDER_GRAPH_H
#define HYR_RENDER_GRAPH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_RENDER_GRAPH_ABI_VERSION 1u
#define HYR_RG_MAX_RESOURCES 64u
#define HYR_RG_MAX_PASSES 64u
#define HYR_RG_MAX_BARRIERS (HYR_RG_MAX_RESOURCES * HYR_RG_MAX_PASSES * 2u)
#define HYR_RG_NO_PASS UINT16_MAX
#define HYR_RG_NO_ALIAS UINT16_MAX

typedef enum HyrRenderGraphStatus {
    HYR_RG_OK = 0, HYR_RG_INVALID, HYR_RG_CAPACITY, HYR_RG_UNSUPPORTED,
    HYR_RG_CYCLE, HYR_RG_READ_BEFORE_WRITE, HYR_RG_OVERFLOW
} HyrRenderGraphStatus;

typedef enum HyrRenderGraphFormat {
    HYR_RG_FORMAT_R8 = 1, HYR_RG_FORMAT_RG8, HYR_RG_FORMAT_RGBA8,
    HYR_RG_FORMAT_R16_FLOAT, HYR_RG_FORMAT_RG16_FLOAT,
    HYR_RG_FORMAT_RGBA16_FLOAT, HYR_RG_FORMAT_R32_FLOAT,
    HYR_RG_FORMAT_D24S8, HYR_RG_FORMAT_D32_FLOAT
} HyrRenderGraphFormat;

typedef enum HyrRenderGraphUsage {
    HYR_RG_USAGE_SAMPLED = 1u << 0, HYR_RG_USAGE_STORAGE = 1u << 1,
    HYR_RG_USAGE_COLOR_ATTACHMENT = 1u << 2,
    HYR_RG_USAGE_DEPTH_ATTACHMENT = 1u << 3,
    HYR_RG_USAGE_TRANSFER_SRC = 1u << 4, HYR_RG_USAGE_TRANSFER_DST = 1u << 5
} HyrRenderGraphUsage;

typedef enum HyrRenderGraphResourceFlags {
    HYR_RG_RESOURCE_TRANSIENT = 1u << 0, HYR_RG_RESOURCE_IMPORTED = 1u << 1,
    HYR_RG_RESOURCE_INITIALIZED = 1u << 2, HYR_RG_RESOURCE_EXPORTED = 1u << 3
} HyrRenderGraphResourceFlags;

typedef enum HyrRenderGraphPassKind {
    HYR_RG_PASS_GRAPHICS = 1, HYR_RG_PASS_COMPUTE = 2, HYR_RG_PASS_TRANSFER = 3
} HyrRenderGraphPassKind;

typedef enum HyrRenderGraphPassFlags {
    HYR_RG_PASS_ASYNC_COMPUTE = 1u << 0
} HyrRenderGraphPassFlags;

typedef enum HyrRenderGraphStage {
    HYR_RG_STAGE_CUSTOM = 0, HYR_RG_STAGE_DEPTH_PREPASS, HYR_RG_STAGE_SHADOWS,
    HYR_RG_STAGE_GBUFFER, HYR_RG_STAGE_AMBIENT_OCCLUSION, HYR_RG_STAGE_LIGHTING,
    HYR_RG_STAGE_VOLUMETRIC_FOG, HYR_RG_STAGE_REFLECTIONS, HYR_RG_STAGE_TRANSPARENCY,
    HYR_RG_STAGE_BLOOM_EXTRACT, HYR_RG_STAGE_BLOOM_BLUR, HYR_RG_STAGE_TEMPORAL_AA,
    HYR_RG_STAGE_TONE_MAPPING, HYR_RG_STAGE_UI, HYR_RG_STAGE_PRESENT
} HyrRenderGraphStage;

typedef enum HyrRenderGraphCapability {
    HYR_RG_CAP_GRAPHICS = UINT64_C(1) << 0,
    HYR_RG_CAP_COMPUTE = UINT64_C(1) << 1,
    HYR_RG_CAP_TRANSFER = UINT64_C(1) << 2,
    HYR_RG_CAP_ASYNC_COMPUTE = UINT64_C(1) << 3,
    HYR_RG_CAP_HDR = UINT64_C(1) << 4,
    HYR_RG_CAP_MULTIVIEW = UINT64_C(1) << 5,
    HYR_RG_CAP_RAY_TRACING = UINT64_C(1) << 6,
    HYR_RG_CAP_MESH_SHADERS = UINT64_C(1) << 7
} HyrRenderGraphCapability;

typedef enum HyrRenderGraphQueue {
    HYR_RG_QUEUE_EXTERNAL = 0, HYR_RG_QUEUE_GRAPHICS = 1,
    HYR_RG_QUEUE_COMPUTE = 2, HYR_RG_QUEUE_ASYNC_COMPUTE = 3,
    HYR_RG_QUEUE_TRANSFER = 4
} HyrRenderGraphQueue;

typedef enum HyrRenderGraphAccess {
    HYR_RG_ACCESS_READ = 1u << 0, HYR_RG_ACCESS_WRITE = 1u << 1
} HyrRenderGraphAccess;

typedef struct HyrRenderGraphResource {
    uint32_t id, width, height;
    uint16_t format, samples;
    uint32_t usage, flags;
} HyrRenderGraphResource;

typedef struct HyrRenderGraphPass {
    uint32_t id, name_hash;
    uint64_t reads, writes, depends_on, required_capabilities;
    uint8_t kind, stage;
    uint16_t flags;
} HyrRenderGraphPass;

typedef struct HyrRenderGraph {
    const HyrRenderGraphResource *resources;
    size_t resource_count;
    const HyrRenderGraphPass *passes;
    size_t pass_count;
} HyrRenderGraph;

typedef struct HyrRenderGraphBarrier {
    uint32_t resource_id;
    uint16_t source_pass, destination_pass;
    uint8_t source_access, destination_access, source_queue, destination_queue;
} HyrRenderGraphBarrier;

typedef struct HyrRenderGraphLifetime {
    uint32_t resource_id;
    uint16_t first_order, last_order, alias_slot, reserved;
    uint64_t bytes;
} HyrRenderGraphLifetime;

typedef struct HyrRenderGraphPlan {
    uint16_t pass_order[HYR_RG_MAX_PASSES];
    uint64_t dependency_masks[HYR_RG_MAX_PASSES];
    size_t pass_count;
    HyrRenderGraphLifetime resource_lifetimes[HYR_RG_MAX_RESOURCES];
    size_t resource_count;
    HyrRenderGraphBarrier barriers[HYR_RG_MAX_BARRIERS];
    size_t barrier_count;
    uint16_t transient_slot_count;
    uint64_t transient_heap_bytes;
} HyrRenderGraphPlan;

/* Compile a deterministic, backend-neutral pass plan. This does not submit GPU work. */
HyrRenderGraphStatus hyr_render_graph_compile(
    const HyrRenderGraph *graph, uint64_t backend_capabilities,
    HyrRenderGraphPlan *out_plan);
const char *hyr_render_graph_status_string(HyrRenderGraphStatus status);

#ifdef __cplusplus
}
#endif
#endif
